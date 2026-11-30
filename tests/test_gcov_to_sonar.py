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
                  'call 0 returned 2\nbranch 1 taken 2 (fallthrough)\n'
                  'branch 2 taken 0 (throw)\n'
                  '2:11:if (file)\n'
                  'branch 0 taken 1 (fallthrough)\n'
                  'branch 1 taken 1\n')
        coverage_tool.merge_report(report, root, merged)
        document = coverage_tool.coverage_xml(merged)
        call = document.find('./file/lineToCover[@lineNumber="10"]')
        condition = document.find('./file/lineToCover[@lineNumber="11"]')
        self.assertNotIn('branchesToCover', call.attrib)
        self.assertNotIn('coveredBranches', call.attrib)
        self.assertEqual(condition.get('branchesToCover'), '2')
        self.assertEqual(condition.get('coveredBranches'), '2')

    def test_multiple_throwing_calls_on_one_line_have_no_conditions(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/debug_log.cc\n2:10:first(); second();\n'
                  'call 0 returned 2\nbranch 1 taken 2 (fallthrough)\nbranch 2 taken 0 (throw)\n'
                  'call 3 returned 2\nbranch 4 taken 2 (fallthrough)\nbranch 5 taken 0 (throw)\n')
        coverage_tool.merge_report(report, root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertNotIn('branchesToCover', line.attrib)
        self.assertEqual(line.get('covered'), 'true')

    def test_real_condition_on_call_line_keeps_its_uncovered_outcome(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/debug_log.cc\n2:10:if (ready) write();\n'
                  'branch 0 taken 2 (fallthrough)\nbranch 1 taken 0\n'
                  'call 2 returned 2\nbranch 3 taken 2 (fallthrough)\nbranch 4 taken 0 (throw)\n')
        coverage_tool.merge_report(report, root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertEqual(line.get('branchesToCover'), '2')
        self.assertEqual(line.get('coveredBranches'), '1')

    def test_identical_function_layouts_merge_executable_reports(self):
        root = Path.cwd().resolve()
        source = f'-:0:Source:{root}/src/debug_log.cc\n'
        uncovered = source + '#####:10:write();\nbranch 0 never executed (fallthrough)\nbranch 1 never executed (throw)\n'
        executed = source + '2:10:write();\nbranch 0 taken 2 (fallthrough)\nbranch 1 taken 0 (throw)\n'
        for reports in [(uncovered, executed), (executed, uncovered)]:
            merged = {}
            for report in reports:
                coverage_tool.merge_report(report, root, merged)
            line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
            self.assertNotIn('branchesToCover', line.attrib)
            self.assertEqual(line.get('covered'), 'true')

    def test_single_return_edge_is_not_a_condition(self):
        root = Path.cwd().resolve()
        merged = {}
        coverage_tool.merge_report(f'-:0:Source:{root}/src/debug_log.cc\n2:10:write();\nbranch 0 taken 2 (fallthrough)\n', root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertNotIn('branchesToCover', line.attrib)
        self.assertEqual(line.get('covered'), 'true')

    def test_throw_edge_before_its_return_partner_is_also_removed(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/debug_log.cc\n2:10:write();\n'
                  'branch 0 taken 0 (throw)\nbranch 1 taken 2 (fallthrough)\n')
        coverage_tool.merge_report(report, root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertNotIn('branchesToCover', line.attrib)

    def test_gcc_constructor_variants_merge_before_removing_exception_pairs(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/debug_log.cc\n'
                  'function DebugLog::DebugLog() called 2 returned 100%\n2:11:if (file_) {\ncall 0 returned 2\n'
                  'branch 1 taken 2 (fallthrough)\nbranch 2 taken 0 (throw)\n'
                  'branch 3 taken 1 (fallthrough)\nbranch 4 taken 1\n'
                  '------------------\nfunction DebugLog::DebugLog() called 0 returned 0%\n#####:11:if (file_) {\ncall 0 never executed\n'
                  'branch 1 never executed (fallthrough)\nbranch 2 never executed (throw)\n'
                  'branch 3 never executed (fallthrough)\nbranch 4 never executed\n')
        coverage_tool.merge_report(report, root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertEqual(line.get('branchesToCover'), '2')
        self.assertEqual(line.get('coveredBranches'), '2')

    def test_function_on_same_line_cannot_erase_lambda_condition(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/main.cc\n'
                  'function outer() called 1 returned 100%\n1:10:auto fn = [] { return ready ? 1 : 0; }; write();\n'
                  'call 0 returned 1\nbranch 1 taken 1 (fallthrough)\nbranch 2 taken 0 (throw)\n'
                  '------------------\nfunction outer()::lambda() called 1 returned 100%\n'
                  '1:10:auto fn = [] { return ready ? 1 : 0; }; write();\n'
                  'branch 0 taken 1 (fallthrough)\nbranch 1 taken 0\n')
        coverage_tool.merge_report(report, root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertEqual(line.get('branchesToCover'), '2')
        self.assertEqual(line.get('coveredBranches'), '1')

    def test_different_functions_keep_independent_conditions_on_same_line(self):
        root = Path.cwd().resolve()
        merged = {}
        report = (f'-:0:Source:{root}/src/main.cc\n'
                  'function first() called 1 returned 100%\n1:10:two_lambdas();\n'
                  'branch 0 taken 1 (fallthrough)\nbranch 1 taken 0\n'
                  'function second() called 1 returned 100%\n1:10:two_lambdas();\n'
                  'branch 0 taken 0 (fallthrough)\nbranch 1 taken 1\n')
        coverage_tool.merge_report(report, root, merged)
        line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
        self.assertEqual(line.get('branchesToCover'), '4')
        self.assertEqual(line.get('coveredBranches'), '2')

    def test_different_function_layouts_do_not_share_exclusions_across_reports(self):
        root = Path.cwd().resolve()
        source = f'-:0:Source:{root}/src/main.cc\nfunction operation<int>() called 1 returned 100%\n1:10:operation();\n'
        reports = [source + 'branch 0 taken 1 (fallthrough)\nbranch 1 taken 0 (throw)\n',
                   source + 'branch 0 taken 1 (fallthrough)\nbranch 1 taken 0\n']
        for order in [reports, list(reversed(reports))]:
            merged = {}
            for report in order:
                coverage_tool.merge_report(report, root, merged)
            line = coverage_tool.coverage_xml(merged).find('./file/lineToCover')
            self.assertEqual(line.get('branchesToCover'), '2')
            self.assertEqual(line.get('coveredBranches'), '1')

    def test_external_headers_are_omitted(self):
        merged = {}
        coverage_tool.merge_report('-:0:Source:/external/header.h\n2:1:code\n', Path('/project'), merged)
        self.assertEqual(merged, {})


if __name__ == '__main__':
    unittest.main()
