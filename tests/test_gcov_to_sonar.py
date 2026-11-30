import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('gcov_to_sonar', Path(__file__).resolve().parents[1] / 'scripts/gcov_to_sonar.py')
coverage_tool = importlib.util.module_from_spec(spec)
spec.loader.exec_module(coverage_tool)


class CoverageMergeTest(unittest.TestCase):
    def test_separate_executables_contribute_lines_and_branches(self):
        root = Path.cwd().resolve()
        source = f'        -:    0:Source:{root}/src/debug_log.cc\n'
        reports = [source + '        2:   10:if (enabled)\nbranch 0 taken 2\nbranch 1 taken 0\n    #####:   11:write();\n',
                   source + '        3:   10:if (enabled)\nbranch 0 taken 0\nbranch 1 taken 3\n        1:   11:write();\n']
        merged = {}
        for report in reports:
            coverage_tool.merge_report(report, root, merged)
        document = coverage_tool.coverage_xml(merged)
        line = document.find('./file/lineToCover')
        self.assertEqual(line.attrib, {'lineNumber': '10', 'covered': 'true', 'branchesToCover': '2', 'coveredBranches': '2'})
        self.assertEqual(document.find('./file/lineToCover[@lineNumber="11"]').get('covered'), 'true')

    def test_unexecuted_branches_and_lines_stay_uncovered(self):
        root = Path.cwd().resolve()
        merged = {}
        coverage_tool.merge_report(f'-:0:Source:{root}/src/main.cc\n#####:12:if (a)\nbranch 0 never executed\nbranch 1 never executed\n', root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertEqual(line.get('covered'), 'false')
        self.assertEqual(line.get('coveredBranches'), '0')

    def test_compiler_exception_edges_are_not_source_conditions(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/debug_log.cc\n'
                  '2:10:file.open(path);\n'
                  'branch 0 taken 2 (fallthrough)\n'
                  'branch 1 taken 0 (throw)\n'
                  '2:11:if (file)\n'
                  'branch 0 taken 1 (fallthrough)\n'
                  'branch 1 taken 1\n')
        coverage_tool.merge_report(report, root, merged)
        document = coverage_tool.coverage_xml(merged)
        call = document.find('./file/lineToCover[@lineNumber="10"]')
        condition = document.find('./file/lineToCover[@lineNumber="11"]')
        self.assertEqual(call.get('branchesToCover'), '1')
        self.assertEqual(call.get('coveredBranches'), '1')
        self.assertEqual(condition.get('branchesToCover'), '2')
        self.assertEqual(condition.get('coveredBranches'), '2')

    def test_external_headers_are_omitted(self):
        merged = {}
        coverage_tool.merge_report('-:0:Source:/external/header.h\n2:1:code\n', Path('/project'), merged)
        self.assertEqual(merged, {})


if __name__ == '__main__':
    unittest.main()
