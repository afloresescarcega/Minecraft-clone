#!/usr/bin/env python3
"""Merge gcov results from separate test executables into Sonar generic coverage."""
import argparse
from pathlib import Path
import re
import shlex
import subprocess
import tempfile
import xml.etree.ElementTree as ET


def merge_function_branches(function, report_branches, coverage):
    for (source, number), records in report_branches.items():
        excluded = set()
        for key, (_, throws, _) in records.items():
            if throws:
                excluded.add(key)
                for partner in (key - 1, key + 1):
                    if partner in records and records[partner][2]:
                        excluded.add(partner)
                        break
        surviving = {key: flags[0] for key, flags in records.items() if key not in excluded}
        if len(surviving) < 2:
            continue
        # Demangled identity merges constructor aliases; layout separates CFGs
        # that differ across template instantiations or executable reports.
        layout = tuple((key, flags[1], flags[2]) for key, flags in sorted(records.items()))
        branches = coverage[source][number][1]
        for key, covered in surviving.items():
            identity = (function, layout, key)
            branches[identity] = branches.get(identity, False) or covered


def merge_report(text, root, coverage):
    source = None
    line_number = 0
    report_branches = {}
    function = "<global>"
    for record in text.splitlines():
        function_header = re.match(r'^function (.+) called \d+', record)
        if function_header or record.startswith('------------------') or ':Source:' in record:
            merge_function_branches(function, report_branches, coverage)
            report_branches.clear()
            function = function_header[1] if function_header else "<global>"
        if function_header or record.startswith('------------------'):
            continue
        if ':Source:' in record:
            candidate = Path(record.split(':Source:', 1)[1]).resolve()
            try:
                source = candidate.relative_to(root).as_posix()
            except ValueError:
                source = None
            continue
        fields = record.split(':', 2)
        if len(fields) == 3 and fields[1].strip().isdigit():
            line_number = int(fields[1])
            count = fields[0].strip().rstrip('*')
            if source is not None and line_number > 0 and count != '-':
                line = coverage.setdefault(source, {}).setdefault(line_number, [False, {}])
                line[0] |= count.isdigit() and int(count) > 0
            continue
        branch = re.match(r'\s*branch\s+(\d+)\s+(?:taken\s+(\d+)|never executed)', record)
        if source is not None and branch and line_number in coverage.get(source, {}):
            records = report_branches.setdefault((source, line_number), {})
            key = int(branch[1])
            previous = records.get(key, (False, False, False))
            current = (int(branch[2] or 0) > 0, '(throw)' in record, '(fallthrough)' in record)
            records[key] = tuple(old or new for old, new in zip(previous, current))

    merge_function_branches(function, report_branches, coverage)


def coverage_xml(coverage):
    document = ET.Element('coverage', version='1')
    for source, lines in sorted(coverage.items()):
        file_node = ET.SubElement(document, 'file', path=source)
        for number, (covered, branches) in sorted(lines.items()):
            attributes = {'lineNumber': str(number), 'covered': str(covered).lower()}
            if len(branches) > 1:
                attributes.update(branchesToCover=str(len(branches)), coveredBranches=str(sum(branches.values())))
            ET.SubElement(file_node, 'lineToCover', **attributes)
    return document


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build_dir', type=Path)
    parser.add_argument('--gcov', default='gcov')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root = Path.cwd().resolve()
    coverage = {}
    data_files = sorted(args.build_dir.resolve().rglob('*.gcda'))
    if not data_files:
        parser.error('No .gcda files found; run the coverage-instrumented tests first.')
    for data_file in data_files:
        with tempfile.TemporaryDirectory(prefix='minecraft-gcov-') as scratch:
            subprocess.run(shlex.split(args.gcov) + ['--demangled-names', '--preserve-paths', '--branch-probabilities',
                           '--branch-counts', str(data_file)], cwd=scratch, check=True,
                           stdout=subprocess.DEVNULL)
            for report in Path(scratch).glob('*.gcov'):
                merge_report(report.read_text(), root, coverage)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    ET.ElementTree(coverage_xml(coverage)).write(args.output, encoding='utf-8', xml_declaration=True)
    print(f'Merged {len(data_files)} coverage objects into {args.output}')


if __name__ == '__main__':
    main()
