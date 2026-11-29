# Testing and Code Coverage Guide

This project uses Google Test for unit testing and gcov/lcov for code coverage analysis, integrated with SonarCloud.

## Prerequisites

### macOS
```bash
# Install lcov for coverage reports
brew install lcov

# Google Test is automatically downloaded by CMake via FetchContent
```

### Linux (Ubuntu/Debian)
```bash
# Install lcov and gcov
sudo apt-get install lcov gcov

# Google Test is automatically downloaded by CMake via FetchContent
```

## Running Tests

### Quick Test Run
```bash
./run_tests.sh
```

This will:
1. Create a `build_test` directory
2. Build the project with tests enabled
3. Run all tests using CTest

### Running Tests with Coverage
```bash
./run_coverage.sh
```

This will:
1. Create a `build_coverage` directory
2. Build with coverage instrumentation (--coverage flags)
3. Run all tests
4. Generate coverage reports in both HTML and LCOV formats

**Output:**
- HTML report: `build_coverage/coverage_report/index.html`
- LCOV report (for local viewing): `build_coverage/coverage_filtered.info`
- `.gcov` files (for SonarCloud): `build_coverage/gcov_reports/*.gcov`

To view the HTML coverage report:
```bash
open build_coverage/coverage_report/index.html  # macOS
xdg-open build_coverage/coverage_report/index.html  # Linux
```

## Manual Build and Test

If you prefer to build manually:

```bash
# Create build directory
mkdir build_test
cd build_test

# Configure with tests enabled
cmake -DBUILD_TESTS=ON ..

# Build
make

# Run tests
cd tests
ctest --output-on-failure

# Or run a specific test directly
./bitmap_test
```

## Test Structure

```
tests/
├── CMakeLists.txt          # Test build configuration
└── bitmap_test.cpp         # Tests for bitmap.cpp

```

### Current Test Coverage

- **bitmap_test.cpp**: Tests for BMP file reading functionality
  - Valid BMP file reading
  - Invalid file handling (non-existent, corrupt, wrong format)
  - Color conversion (BGR to RGB)
  - Memory management and resource leak prevention
  - Edge cases (empty files, non-24-bit BMPs)

## Adding New Tests

1. Create a new test file in the `tests/` directory (e.g., `new_feature_test.cpp`)

2. Add your test executable to `tests/CMakeLists.txt`:
```cmake
add_executable(new_feature_test
  new_feature_test.cpp
  ${CMAKE_SOURCE_DIR}/path/to/source.cpp
)

target_link_libraries(new_feature_test
  GTest::gtest_main
)

gtest_discover_tests(new_feature_test)

# Add coverage flags
if(CMAKE_BUILD_TYPE STREQUAL "Coverage")
  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(new_feature_test PRIVATE --coverage)
    target_link_options(new_feature_test PRIVATE --coverage)
  endif()
endif()
```

3. Write your tests using Google Test framework:
```cpp
#include <gtest/gtest.h>
#include "your_header.h"

TEST(TestSuiteName, TestName) {
    // Your test code
    EXPECT_EQ(expected, actual);
}
```

## SonarCloud Integration

This project is configured to report coverage to SonarCloud.

**Project Details:**
- Organization: `afloresescarcega-org`
- Project Key: `afloresescarcega_Minecraft-clone`
- Project Name: `Minecraft-clone`

### Important: Coverage Format for SonarCloud

**CRITICAL:** SonarCloud's C/C++ analyzer requires **individual `.gcov` files** (one per source file), NOT the aggregated LCOV `.info` file.

The `run_coverage.sh` script generates both:
1. **`.gcov` files** → Used by SonarCloud (in `build_coverage/gcov_reports/`)
2. **LCOV `.info` file** → Used for HTML reports (for developers)

### Uploading Coverage to SonarCloud

1. Run tests with coverage:
```bash
./run_coverage.sh
```

2. Run SonarCloud scanner (requires sonar-scanner to be installed):
```bash
sonar-scanner
```

The `.gcov` files in `build_coverage/gcov_reports/` will be automatically uploaded to SonarCloud via the `sonar.cfamily.gcov.reportsPath` property.

### GitHub Actions Integration (Optional)

To automate coverage reporting in CI/CD, add this to your GitHub Actions workflow:

```yaml
- name: Run tests with coverage
  run: ./run_coverage.sh

- name: SonarCloud Scan
  uses: SonarSource/sonarcloud-github-action@master
  env:
    GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
    SONAR_TOKEN: ${{ secrets.SONAR_TOKEN }}
```

## Understanding Coverage Metrics

- **Line Coverage**: Percentage of code lines executed during tests
- **Branch Coverage**: Percentage of decision branches (if/else) tested
- **Function Coverage**: Percentage of functions called during tests

**Goal**: Aim for >80% code coverage, with focus on critical paths and error handling.

## Troubleshooting

### lcov not found
If you see "lcov not found" when running coverage:
- macOS: `brew install lcov`
- Linux: `sudo apt-get install lcov`

### Tests fail to build
- Ensure you have C++11 or later compiler
- Check that CMake version is 2.8.3 or later
- Verify all dependencies are installed (GLEW, GLFW, JPEG)

### Coverage shows 0% in SonarCloud
- **Most common issue**: SonarCloud expects `.gcov` files, not LCOV `.info` files
- Ensure `build_coverage/gcov_reports/*.gcov` files are being generated
- Check `sonar-project.properties` uses: `sonar.cfamily.gcov.reportsPath=build_coverage/gcov_reports`
- **DO NOT use**: `sonar.cfamily.llvm-cov.reportPath` (that's for LLVM coverage, not gcov)
- **DO NOT use**: `sonar.coverageReportPaths` (that's for XML format, not gcov)
- Verify gcov is installed and in your PATH
- Ensure you're using `./run_coverage.sh` not `./run_tests.sh`

## Coverage Best Practices

1. **Test edge cases**: Null pointers, empty inputs, boundary values
2. **Test error paths**: File not found, invalid input, resource exhaustion
3. **Test normal paths**: Valid inputs and expected outputs
4. **Resource cleanup**: Ensure file handles, memory are properly released
5. **Mock external dependencies**: For testing in isolation

## Current Coverage Status

View the latest coverage report on SonarCloud:
https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone
