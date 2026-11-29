# How the Automated Testing & Coverage Works

## The Flow

```
┌─────────────────────────────────────────────────────────────────┐
│  1. Developer creates/updates Pull Request                      │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  2. GitHub Actions automatically triggers                       │
│     • Workflow: .github/workflows/tests-and-coverage.yml        │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  3. Ubuntu VM spins up and installs dependencies                │
│     • cmake, build-essential, lcov                              │
│     • OpenGL libraries (GLEW, GLFW)                             │
│     • JPEG library                                              │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  4. Runs: ./run_coverage.sh                                     │
│     • Builds project with --coverage flags                      │
│     • Runs all Google Test suites                              │
│     • Generates .gcda/.gcno coverage files                      │
│     • Creates LCOV report (coverage_filtered.info)              │
│     • Generates HTML coverage report                            │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  5. Displays coverage summary in Actions log                    │
│     Shows: Lines, Functions, Branches covered                   │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  6. Uploads coverage artifacts to GitHub                        │
│     • HTML report (downloadable for 30 days)                    │
│     • LCOV file (for SonarCloud)                                │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  7. SonarCloud analyzes code and coverage                       │
│     • Reads: sonar-project.properties                           │
│     • Imports: build_coverage/coverage_filtered.info            │
│     • Analyzes: Code quality, bugs, vulnerabilities             │
│     • Calculates: Coverage %, coverage diff vs target branch    │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  8. SonarCloud decorates the Pull Request                       │
│     ✅ Quality Gate: Passed/Failed                              │
│     📊 Coverage: 65.3% (+2.1%)                                  │
│     🐛 Issues: 0 bugs, 2 code smells                            │
│     📈 Line-by-line coverage in "Files" tab                     │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  9. GitHub Bot comments on PR                                   │
│     "✅ All tests passed! Coverage details in SonarCloud"       │
└─────────────────────┬───────────────────────────────────────────┘
                      │
                      ▼
┌─────────────────────────────────────────────────────────────────┐
│  10. Developer reviews and merges PR                            │
│      Coverage tracked in SonarCloud dashboard over time         │
└─────────────────────────────────────────────────────────────────┘
```

## What You See on a Pull Request

### 1. GitHub Checks Section
```
Checks
  ✅ Tests and Code Coverage — Passed in 3m 24s
     • Run Tests with Coverage
     • Display coverage summary
     • Upload coverage artifacts
     • SonarCloud Scan

  ✅ SonarCloud Code Analysis — Passed
     Coverage: 65.3% (+2.1%)
     Quality Gate: Passed
```

### 2. SonarCloud Bot Comment
```
🤖 SonarCloud Analysis

Quality Gate: ✅ Passed

Coverage: 65.3% (+2.1% ↗️)
Duplications: 0.0%
Bugs: 0
Vulnerabilities: 0
Code Smells: 2

View detailed analysis on SonarCloud →
```

### 3. Files Changed Tab
On SonarCloud (if you click through), each file shows:
```
bitmap.cpp
  ████████████░░░░  85.7% coverage
  • 42 of 49 lines covered
  • 7 lines not covered (highlighted in red)
```

## Key Files

### 1. `.github/workflows/tests-and-coverage.yml`
The GitHub Actions workflow that orchestrates everything.

**Triggers on:**
- Push to `master` branch
- Pull requests to `master` branch

**What it does:**
- Sets up Ubuntu environment
- Installs dependencies
- Runs tests with coverage
- Uploads to SonarCloud
- Posts PR comment

### 2. `sonar-project.properties`
SonarCloud configuration file.

**Key settings:**
```properties
sonar.projectKey=afloresescarcega_Minecraft-clone
sonar.organization=afloresescarcega-org
sonar.region=US
sonar.sources=src,lib
sonar.tests=tests
sonar.cfamily.llvm-cov.reportPath=build_coverage/coverage_filtered.info
```

### 3. `run_coverage.sh`
Shell script that builds and runs tests with coverage.

**What it does:**
```bash
1. Create build_coverage/ directory
2. Run cmake with --coverage flags
3. Build test executables
4. Run all tests (ctest)
5. Generate LCOV report
6. Create HTML report
```

### 4. `tests/CMakeLists.txt`
CMake configuration for tests.

**What it does:**
- Downloads Google Test
- Compiles test files
- Links test executables
- Registers tests with CTest
- Adds coverage flags when needed

## Coverage Metrics Explained

### Line Coverage
**What it measures:** Percentage of code lines executed during tests

Example:
```cpp
bool readBMP(const char* fname, Image& image) {
    FILE* file;                              // ✅ Covered
    if ((file = fopen(fname, "rb")) == NULL) // ✅ Covered
        return false;                        // ✅ Covered

    // ... more code ...                     // ❌ Not covered
}
```

### Branch Coverage
**What it measures:** Percentage of decision branches tested

Example:
```cpp
if (condition) {        // Branch point
    doSomething();      // ✅ Branch A covered
} else {
    doSomethingElse();  // ❌ Branch B not covered
}
// Result: 50% branch coverage
```

### Function Coverage
**What it measures:** Percentage of functions called during tests

Example:
```cpp
void tested() { }       // ✅ Called in tests
void untested() { }     // ❌ Never called
// Result: 50% function coverage
```

## How to Improve Coverage

### 1. Identify Uncovered Code
Go to SonarCloud → Your PR → Files tab → Click any file
- Red highlights = uncovered lines
- Yellow highlights = partially covered branches

### 2. Write Tests for Uncovered Areas
```cpp
// If you see this is uncovered:
if (error_condition) {
    handle_error();  // ❌ Not covered
}

// Add a test:
TEST(MyTest, HandlesError) {
    // Create error condition
    // Call function
    // Verify handle_error() was called
}
```

### 3. Test Edge Cases
- Null pointers
- Empty inputs
- Boundary values
- Error conditions
- All branches of if/switch statements

## Secrets Required

### SONAR_TOKEN (Required)
- **Where:** GitHub Settings → Secrets → Actions
- **Value:** Generated from SonarCloud → My Account → Security
- **Used for:** Authenticating GitHub Actions to push analysis to SonarCloud

### GITHUB_TOKEN (Automatic)
- **Where:** Automatically provided by GitHub
- **Used for:** Reading repo, posting comments, updating checks

## Troubleshooting Quick Guide

| Issue | Solution |
|-------|----------|
| ❌ Workflow not running | Check `.github/workflows/` file exists and is on the branch |
| ❌ SONAR_TOKEN error | Verify secret is set in GitHub Settings → Secrets |
| ❌ No coverage in SonarCloud | Check `coverage_filtered.info` exists in artifacts |
| ❌ Tests fail on CI but pass locally | Check dependency versions match (Ubuntu vs macOS) |
| ❌ SonarCloud doesn't comment | Install SonarCloud GitHub App on your repo |

## Resources

- **GitHub Actions logs:** https://github.com/afloresescarcega/Minecraft-clone/actions
- **SonarCloud dashboard:** https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone
- **Local testing:** Run `./run_coverage.sh` to test locally before pushing

## Coverage Goals

**Recommended targets:**
- **New code:** 80% coverage
- **Overall project:** 60-70% coverage (gradual improvement)
- **Critical paths:** 90%+ coverage (e.g., error handling, resource management)

**Quality Gates can enforce:**
- PR fails if coverage on new code < 80%
- Warning if overall coverage decreases
- Block merge if critical bugs found
