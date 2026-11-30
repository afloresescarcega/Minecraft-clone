#!/usr/bin/env python3
"""Merge gcov results from separate test executables into Sonar generic coverage."""
import argparse
from pathlib import Path
import re
import shlex
import subprocess
import tempfile
import xml.etree.ElementTree as ET


def merge_report(text, root, coverage):
    source = None
    line_number = 0
    report_branches = {}
    for record in text.splitlines():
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
                line = coverage.setdefault(source, {}).setdefault(line_number, [False, {}, set()])
                line[0] |= count.isdigit() and int(count) > 0
            continue
        branch = re.match(r'\s*branch\s+(\d+)\s+(?:taken\s+(\d+)|never executed)', record)
        if source is not None and branch and line_number in coverage.get(source, {}):
            records = report_branches.setdefault((source, line_number), {})
            key = int(branch[1])
            previous = records.get(key, (False, False, False))
            current = (int(branch[2] or 0) > 0, '(throw)' in record, '(fallthrough)' in record)
            records[key] = tuple(old or new for old, new in zip(previous, current))

    for (source, number), records in report_branches.items():
        _, branches, excluded = coverage[source][number]
        for key, (_, throws, _) in records.items():
            if throws:
                excluded.add(key)
                # Call records also consume gcov IDs, so paired branch IDs
                # are adjacent but do not necessarily start on an even number.
                for partner in (key - 1, key + 1):
                    if partner in records and records[partner][2]:
                        excluded.add(partner)
                        break
        # Preserve exclusions across executable reports, including reports where
        # an unexecuted call has no throw/fallthrough annotations.
        for key in excluded:
            branches.pop(key, None)
        for key, (covered, _, _) in records.items():
            if key not in excluded:
                branches[key] = branches.get(key, False) or covered


def coverage_xml(coverage):
    document = ET.Element('coverage', version='1')
    for source, lines in sorted(coverage.items()):
        file_node = ET.SubElement(document, 'file', path=source)
        for number, (covered, branches, _) in sorted(lines.items()):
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
            subprocess.run(shlex.split(args.gcov) + ['--preserve-paths', '--branch-probabilities',
                           '--branch-counts', str(data_file)], cwd=scratch, check=True,
                           stdout=subprocess.DEVNULL)
            for report in Path(scratch).glob('*.gcov'):
                merge_report(report.read_text(), root, coverage)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    ET.ElementTree(coverage_xml(coverage)).write(args.output, encoding='utf-8', xml_declaration=True)
    print(f'Merged {len(data_files)} coverage objects into {args.output}')


if __name__ == '__main__':
    main()
