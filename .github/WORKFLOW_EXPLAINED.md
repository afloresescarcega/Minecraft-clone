# GitHub Actions Workflow Explained

## What We Changed Based on SonarCloud Recommendations

SonarCloud's official setup guide recommends using a **Build Wrapper** for C/C++ projects. Here's how we've reconciled our approach with their recommendations.

## Our Hybrid Approach

We're using **BOTH** methods for maximum coverage and analysis:

### 1. Build Wrapper (SonarCloud Recommended)
**Purpose:** Captures compilation database for code analysis

```yaml
- name: Install SonarCloud Build Wrapper
  uses: SonarSource/sonarcloud-github-c-cpp@v3

- name: Build project with Build Wrapper
  run: |
    mkdir -p build_sonar
    cd build_sonar
    cmake -DBUILD_TESTS_ONLY=ON ..
    build-wrapper-linux-x86-64 --out-dir ${{ env.BUILD_WRAPPER_OUT_DIR }} make clean all
```

**What it does:**
- Intercepts compiler calls during build
- Captures exact compilation commands
- Generates `compile_commands.json`
- Enables SonarCloud to understand code structure
- Allows deep static analysis (bugs, vulnerabilities, code smells)

### 2. gcov Coverage Reports (Our Addition)
**Purpose:** Provides actual test execution coverage

```yaml
- name: Build and test with coverage (wrapped for SonarCloud)
  run: |
    # Build with build-wrapper AND coverage flags
    # Run tests to generate .gcda files
    # Generate .gcov files for SonarCloud
    # Generate LCOV report for HTML viewing
```

**What it does:**
- Compiles tests with `--coverage` flags
- Runs all Google Test suites
- Generates `.gcda` coverage data files
- **Creates `.gcov` files** (for SonarCloud in `gcov_reports/`)
- Creates LCOV report (`coverage_filtered.info` for HTML viewing)
- Shows which lines were actually executed

## Why Both?

| Method | What It Provides | Why We Need It |
|--------|------------------|----------------|
| **Build Wrapper** | Code structure analysis | Finds bugs, vulnerabilities, code smells, complexity |
| **gcov Coverage** | Test execution data (`.gcov` files) | Shows actual code coverage percentage |

SonarCloud needs:
- **Build Wrapper**: To analyze your C++ code properly
- **`.gcov` files**: To show which code is tested (NOT LCOV `.info` files!)

## Complete Workflow Flow

```
┌─────────────────────────────────────────────────────────────┐
│ 1. Checkout code                                            │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 2. Install dependencies (cmake, lcov, OpenGL libs)         │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 3. Install SonarCloud Build Wrapper                        │
│    • Downloads build-wrapper-linux-x86-64                  │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 4. Build and test with coverage (wrapped for SonarCloud)   │
│    • Creates build_coverage/ directory                     │
│    • Compiles with --coverage flags                        │
│    • Build wrapped with build-wrapper-linux-x86-64         │
│    • Runs all tests                                        │
│    • Generates .gcov files for SonarCloud                  │
│    • Generates LCOV report for HTML viewing                │
│    • Generates compilation database                        │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 5. Display coverage summary                                │
│    Shows: Lines/Functions/Branches covered                 │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 6. Upload coverage artifacts to GitHub                     │
│    • HTML report (for developers)                          │
│    • LCOV file (for reference)                             │
│    • .gcov files (for SonarCloud)                          │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 7. SonarCloud Scan                                          │
│    Inputs:                                                  │
│      • Build wrapper output (compilation database)          │
│      • Coverage report (.gcov files in gcov_reports/)       │
│    Outputs:                                                 │
│      • Code quality metrics                                 │
│      • Coverage percentage                                  │
│      • Quality Gate status                                  │
└────────────────────┬────────────────────────────────────────┘
                     │
                     ▼
┌─────────────────────────────────────────────────────────────┐
│ 8. Post PR comment with results                            │
└─────────────────────────────────────────────────────────────┘
```

## Key Configuration Updates

### 1. Organization Key Corrected
```properties
# Old (incorrect)
sonar.organization=afloresescarcega

# New (correct)
sonar.organization=afloresescarcega-org
```

### 2. Added Build Wrapper Step
```yaml
- name: Install SonarCloud Build Wrapper
  uses: SonarSource/sonarcloud-github-c-cpp@v3
```

This action automatically:
- Installs `build-wrapper-linux-x86-64`
- Adds it to PATH
- Handles platform-specific setup

### 3. Build Wrapper Execution with Coverage
```yaml
- name: Build and test with coverage (wrapped for SonarCloud)
  run: |
    rm -rf build_coverage
    mkdir build_coverage
    cd build_coverage
    cmake -DCMAKE_BUILD_TYPE=Coverage \
          -DCMAKE_CXX_FLAGS="--coverage -fprofile-arcs -ftest-coverage" \
          -DBUILD_TESTS_ONLY=ON ..
    build-wrapper-linux-x86-64 --out-dir ../build_wrapper_output_directory make clean all
    cd tests
    ctest --output-on-failure
    cd ..
    # Generate .gcov files for SonarCloud
    find . -name "*.gcda" -exec gcov -pb {} \;
    # Move .gcov files to dedicated directory
```

**Important:**
- We run `make clean all` to ensure a complete rebuild that the wrapper can capture
- We build with BOTH build-wrapper AND coverage flags in the SAME build
- We generate `.gcov` files (NOT just LCOV `.info` files) for SonarCloud

### 4. SonarCloud Scan
```yaml
- name: SonarQube Scan
  uses: SonarSource/sonarqube-scan-action@v6
  env:
    SONAR_TOKEN: ${{ secrets.SONAR_TOKEN }}
    SONAR_HOST_URL: https://sonarqube.us
```

**Key Configuration in sonar-project.properties:**
- `sonar.cfamily.gcov.reportsPath=build_coverage/gcov_reports`
- `sonar.cfamily.compile-commands=build_wrapper_output_directory/compile_commands.json`

## Single Build Directory Approach

We use **one build directory** (`build_coverage/`) that serves both purposes:

### `build_coverage/`
- Built with BOTH build-wrapper AND `--coverage` flags
- Generates compilation database (via build-wrapper)
- Generates `.gcov` files (via gcov + coverage instrumentation)
- Generates LCOV report for HTML viewing
- Used for both code quality analysis AND coverage reporting

This unified approach ensures:
- Build wrapper and coverage analyze the SAME binaries
- No path mismatches between compilation database and coverage data
- More efficient CI/CD (single build instead of two)
- Easier to maintain and debug

## What SonarCloud Gets

When the workflow completes, SonarCloud receives:

1. **Compilation Database** (from build wrapper)
   - Every source file compiled
   - Compiler flags used
   - Include paths
   - Preprocessor definitions

2. **Coverage Data** (from gcov - NOT LCOV!)
   - Individual `.gcov` files (one per source file)
   - Which lines were executed
   - Which branches were taken
   - Function coverage
   - Test execution metrics

3. **Source Code** (from checkout)
   - All source files
   - Git history (for blame/trends)
   - Branch information

## sonar-project.properties Settings

**CRITICAL:** Use the correct property for gcov coverage!

```properties
# For build wrapper analysis (compilation database)
sonar.cfamily.compile-commands=build_wrapper_output_directory/compile_commands.json

# For coverage reporting (gcov format - NOT LCOV!)
sonar.cfamily.gcov.reportsPath=build_coverage/gcov_reports

# Source code locations
sonar.sources=src,lib
sonar.tests=tests
```

### Common Mistakes to Avoid:
❌ `sonar.cfamily.llvm-cov.reportPath` - This is for LLVM coverage, NOT gcov
❌ `sonar.coverageReportPaths` - This expects XML format, NOT gcov
✅ `sonar.cfamily.gcov.reportsPath` - Correct for gcov/LCOV-based coverage

## Comparison with SonarCloud's Example

### SonarCloud's Minimal Example
```yaml
- name: Run Build Wrapper
  run: |
    build-wrapper-linux-x86-64 --out-dir ${{ env.BUILD_WRAPPER_OUT_DIR }} <insert_your_clean_build_command>
```

### Our Enhanced Version
```yaml
- name: Build and test with coverage (wrapped for SonarCloud)
  run: |
    rm -rf build_coverage
    mkdir build_coverage
    cd build_coverage
    cmake -DCMAKE_BUILD_TYPE=Coverage \
          -DCMAKE_CXX_FLAGS="--coverage -fprofile-arcs -ftest-coverage" \
          -DBUILD_TESTS_ONLY=ON ..
    build-wrapper-linux-x86-64 --out-dir ../build_wrapper_output_directory make clean all
    cd tests
    ctest --output-on-failure
    cd ..
    # Generate .gcov files for SonarCloud
    find . -name "*.gcda" -exec gcov -pb {} \;
    # Filter and organize .gcov files
    mkdir -p gcov_reports
    find . -name "*.gcov" | grep -v -E '(tests/|googletest|gtest|gmock)' | xargs -I {} mv {} gcov_reports/
```

**Differences:**
1. ✅ We specify the exact build command: `make clean all`
2. ✅ We use a single build directory with BOTH build-wrapper AND coverage
3. ✅ We configure CMake with coverage flags before building
4. ✅ We generate `.gcov` files (NOT just LCOV) for SonarCloud
5. ✅ We upload artifacts for developer review

## Expected Results on Pull Requests

After this workflow runs, you'll see:

### GitHub Checks
```
✅ Build, Test, and SonarCloud Analysis
   • All 8 tests passed
   • Coverage: 65.3%
   • Quality Gate: Passed
```

### SonarCloud Metrics
```
Coverage: 65.3% (+2.1%)
Bugs: 0
Vulnerabilities: 0
Code Smells: 3
Security Hotspots: 0
Duplications: 0.0%
```

### Downloadable Artifacts
- HTML coverage report
- LCOV coverage file

## Troubleshooting

### Build Wrapper Not Found
**Error:** `build-wrapper-linux-x86-64: command not found`

**Fix:** Ensure the install step runs before the build step:
```yaml
- name: Install SonarCloud Build Wrapper
  uses: SonarSource/sonarcloud-github-c-cpp@v3
```

### No Coverage in SonarCloud (0% despite tests passing)
**Error:** Coverage shows 0% despite tests passing

**ROOT CAUSE:** SonarCloud expects `.gcov` files, NOT LCOV `.info` files!

**Fix:**
1. ✅ Ensure `.gcov` files are generated: `find . -name "*.gcda" -exec gcov -pb {} \;`
2. ✅ Check `build_coverage/gcov_reports/*.gcov` files exist
3. ✅ Verify `sonar.cfamily.gcov.reportsPath=build_coverage/gcov_reports` in sonar-project.properties
4. ✅ Verify compilation database exists: `build_wrapper_output_directory/compile_commands.json`
5. ❌ DO NOT use `sonar.cfamily.llvm-cov.reportPath` (that's for LLVM, not gcov)
6. ❌ DO NOT use `sonar.coverageReportPaths` (that's for XML, not gcov)

Check the GitHub Actions artifacts to confirm both `.gcov` files and compilation database are present.

### Build Fails with Build Wrapper
**Error:** `make: *** No targets specified and no makefile found`

**Fix:** Make sure CMake runs before the build wrapper:
```yaml
cd build_sonar
cmake -DBUILD_TESTS_ONLY=ON ..  # This creates the Makefile
build-wrapper-linux-x86-64 ... make clean all
```

## References

- [SonarCloud C/C++ Analysis](https://docs.sonarcloud.io/advanced-setup/languages/c-c-objective-c/)
- [Build Wrapper Documentation](https://docs.sonarcloud.io/advanced-setup/languages/c-c-objective-c/running-the-build-wrapper/)
- [Coverage Import](https://docs.sonarcloud.io/enriching/test-coverage/overview/)
- [GitHub Actions for SonarCloud](https://github.com/marketplace/actions/sonarcloud-scan)
