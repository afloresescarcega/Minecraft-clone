# SonarCloud Setup Guide

This guide will walk you through setting up automated code coverage reporting on SonarCloud for pull requests.

## Prerequisites

- GitHub repository with admin access
- SonarCloud account (free for open source projects)
- Your project already exists on SonarCloud: `afloresescarcega_Minecraft-clone`

## Step-by-Step Setup

### Step 1: Get Your SonarCloud Token

1. Go to [SonarCloud](https://sonarcloud.io)
2. Log in with your GitHub account
3. Click your profile icon in the top-right corner
4. Go to **My Account** → **Security** tab
5. Under **Generate Tokens**:
   - Name: `GitHub Actions - Minecraft Clone`
   - Type: `User Token` (or `Project Analysis Token` if available)
   - Expires in: Choose your preference (e.g., 90 days or No expiration)
6. Click **Generate**
7. **IMPORTANT:** Copy the token immediately - you won't be able to see it again!

### Step 2: Add SonarCloud Token to GitHub Secrets

1. Go to your GitHub repository: `https://github.com/afloresescarcega/Minecraft-clone`
2. Click **Settings** (top navigation bar)
3. In the left sidebar, click **Secrets and variables** → **Actions**
4. Click **New repository secret**
5. Fill in:
   - **Name:** `SONAR_TOKEN`
   - **Secret:** Paste the token you copied from SonarCloud
6. Click **Add secret**

### Step 3: Enable SonarCloud GitHub App (Recommended)

This step enables SonarCloud to comment directly on your pull requests with coverage reports.

1. Go to [SonarCloud GitHub App](https://github.com/apps/sonarcloud)
2. Click **Configure**
3. Select your GitHub account/organization: `afloresescarcega`
4. Under **Repository access**, select:
   - **Only select repositories**
   - Choose `Minecraft-clone`
5. Click **Save**

Alternatively, through SonarCloud:
1. Go to [SonarCloud](https://sonarcloud.io)
2. Navigate to your project: `Minecraft-clone`
3. Go to **Administration** → **Analysis Method**
4. Choose **GitHub Actions**
5. Follow the prompts to install the GitHub App

### Step 4: Configure SonarCloud Project Settings

1. Go to [SonarCloud](https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone)
2. Click **Administration** → **General Settings**
3. Verify these settings:
   - **Project Key:** `afloresescarcega_Minecraft-clone`
   - **Organization:** `afloresescarcega-org`
   - **Region:** `US`

4. Go to **Administration** → **Pull Requests**
   - Enable **Pull Request Decoration**
   - Enable **Automatic Analysis** (optional, but recommended)

5. Go to **Administration** → **Analysis Method**
   - Select **GitHub Actions**
   - This will show you the configuration (which we've already set up in the workflow)

### Step 5: Verify the Workflow File

The workflow file has been created at `.github/workflows/tests-and-coverage.yml`

Verify it contains:
```yaml
- name: SonarCloud Scan
  uses: SonarSource/sonarcloud-github-action@master
  env:
    GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
    SONAR_TOKEN: ${{ secrets.SONAR_TOKEN }}
```

### Step 6: Push the Changes

Now push all the new files to trigger the workflow:

```bash
# Make sure you're on your branch
git add .github/workflows/tests-and-coverage.yml
git add sonar-project.properties
git add tests/
git add run_tests.sh run_coverage.sh
git add TESTING.md SONARCLOUD_SETUP.md
git add CMakeLists.txt
git add .gitignore

# Commit the changes
git commit -m "Add test suite with SonarCloud coverage integration

- Set up Google Test framework for C++ testing
- Add comprehensive tests for bitmap.cpp
- Configure code coverage with gcov/lcov
- Add GitHub Actions workflow for automated testing
- Integrate SonarCloud for coverage reporting on PRs

🤖 Generated with [Claude Code](https://claude.com/claude-code)

Co-Authored-By: Claude <noreply@anthropic.com>"

# Push to your branch
git push origin HEAD
```

### Step 7: Create a Test Pull Request

1. If you're on `master`, create a new branch:
   ```bash
   git checkout -b test-coverage-setup
   git push origin test-coverage-setup
   ```

2. Go to GitHub and create a pull request from your branch to `master`

3. The GitHub Actions workflow will automatically:
   - Build the project
   - Run all tests
   - Generate code coverage
   - Upload results to SonarCloud
   - Post a comment on the PR with coverage info

### Step 8: Verify Everything Works

#### Check GitHub Actions:
1. Go to your PR on GitHub
2. Scroll down to **Checks** section
3. You should see "Tests and Code Coverage" running/completed
4. Click **Details** to see the full log

#### Check SonarCloud:
1. Within a few minutes, go to [your SonarCloud project](https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone)
2. Click **Pull Requests** tab
3. You should see your PR listed with coverage metrics
4. Back on GitHub, the PR should show:
   - ✅ SonarCloud check passed/failed
   - Coverage percentage change
   - Quality Gate status

## What to Expect on Pull Requests

Once set up, every pull request will show:

### 1. GitHub Checks
- ✅ **Tests and Code Coverage** - Runs all tests
- ✅ **SonarCloud Code Analysis** - Analyzes code quality

### 2. SonarCloud PR Decoration
You'll see a comment on the PR with:
- Overall coverage percentage
- Coverage change (↗️ +2.5% or ↘️ -1.2%)
- New issues found (bugs, vulnerabilities, code smells)
- Quality Gate status (Passed ✅ / Failed ❌)

### 3. Coverage Report Artifacts
- HTML coverage report downloadable from GitHub Actions
- Detailed line-by-line coverage in SonarCloud

## Troubleshooting

### Workflow fails with "SONAR_TOKEN not found"
- Make sure you added the `SONAR_TOKEN` secret in GitHub Settings → Secrets
- The name must be exactly `SONAR_TOKEN` (case-sensitive)

### SonarCloud shows "No coverage data" or 0% coverage
**ROOT CAUSE:** SonarCloud C/C++ analyzer requires **individual `.gcov` files**, NOT the LCOV `.info` file!

**What to check:**
1. ✅ Ensure `.gcov` files are generated in `build_coverage/gcov_reports/`
2. ✅ Verify `sonar-project.properties` contains:
   ```properties
   sonar.cfamily.gcov.reportsPath=build_coverage/gcov_reports
   ```
3. ❌ DO NOT use `sonar.cfamily.llvm-cov.reportPath` (that's for LLVM coverage format)
4. ❌ DO NOT use `sonar.coverageReportPaths` (that's for XML format)
5. ✅ Run `./run_coverage.sh` locally to verify `.gcov` files are created
6. ✅ Check GitHub Actions artifacts to see if `.gcov` files are uploaded

**Why LCOV isn't enough:**
- LCOV generates an aggregated `.info` file (summary format)
- SonarCloud needs individual `.gcov` files (one per source file)
- The workflow must run `gcov -pb` on all `.gcda` files to generate these

### GitHub Actions fails on "Install dependencies"
- The workflow is set up for Ubuntu. If you need macOS, create a separate workflow
- Dependencies might need adjustment based on your system

### SonarCloud doesn't comment on PR
- Make sure you installed the SonarCloud GitHub App (Step 3)
- Check SonarCloud project settings → Pull Request decoration is enabled
- Verify the SonarCloud GitHub App has access to your repository

### Tests fail on CI but pass locally
- Dependencies might be different between local (macOS) and CI (Ubuntu)
- Check the GitHub Actions log for specific errors
- You may need to adjust test setup for cross-platform compatibility

## Advanced Configuration

### Running Only on Specific Branches
Edit `.github/workflows/tests-and-coverage.yml`:
```yaml
on:
  pull_request:
    branches: [ master, develop ]  # Add your branches here
```

### Adding Coverage Badges to README
After your first successful run, add to your README.md:

```markdown
[![Coverage](https://sonarcloud.io/api/project_badges/measure?project=afloresescarcega_Minecraft-clone&metric=coverage)](https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone)
[![Quality Gate Status](https://sonarcloud.io/api/project_badges/measure?project=afloresescarcega_Minecraft-clone&metric=alert_status)](https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone)
```

### Setting Coverage Thresholds
In SonarCloud:
1. Go to **Administration** → **Quality Gates**
2. Edit your Quality Gate
3. Add conditions like:
   - Coverage on New Code < 80% → Failed
   - Overall Coverage < 50% → Warning

## Next Steps

1. ✅ Complete the setup steps above
2. ✅ Create a test PR to verify everything works
3. 📈 Monitor coverage trends over time
4. 🎯 Set team coverage goals (e.g., 80% for new code)
5. 🔄 Add more tests to increase coverage
6. 📊 Review SonarCloud reports regularly

## Key Lessons Learned

### Coverage Format: gcov vs LCOV
**The Critical Difference:**
- **LCOV** is a tool that aggregates coverage data into a single `.info` file
- **gcov** generates individual `.gcov` files (one per source file)
- **SonarCloud C/C++** requires the individual `.gcov` files, NOT the LCOV `.info` file

### Correct Property Names
| Property | Purpose | When to Use |
|----------|---------|-------------|
| `sonar.cfamily.gcov.reportsPath` | Points to directory with `.gcov` files | ✅ Use with gcov/GCC |
| `sonar.cfamily.llvm-cov.reportPath` | Points to LLVM coverage data | Use with Clang/LLVM |
| `sonar.coverageReportPaths` | Points to generic XML coverage | Use with other languages |

**Common Mistake:** Using `sonar.cfamily.llvm-cov.reportPath` when you're actually using gcov/GCC

### Why Two Coverage Formats?
Our setup generates **both** for different purposes:

1. **`.gcov` files** (in `gcov_reports/`)
   - Purpose: SonarCloud analysis
   - Generated by: `gcov -pb *.gcda`
   - Format: One file per source file
   - Used by: SonarCloud C/C++ analyzer

2. **LCOV `.info` file** (in `build_coverage/`)
   - Purpose: HTML reports for developers
   - Generated by: `lcov --capture ...`
   - Format: Single aggregated file
   - Used by: `genhtml` to create browsable HTML reports

### Build Wrapper Integration
**Important:** Build wrapper and coverage must analyze the SAME binaries!

Our approach:
- Single build directory (`build_coverage/`)
- Build once with BOTH build-wrapper AND `--coverage` flags
- This ensures compilation database and coverage data match perfectly

## Resources

- [SonarCloud Documentation](https://docs.sonarcloud.io/)
- [SonarCloud C/C++ Coverage](https://docs.sonarcloud.io/advanced-setup/languages/c-c-objective-c/#coverage)
- [GitHub Actions Documentation](https://docs.github.com/en/actions)
- [gcov Documentation](https://gcc.gnu.org/onlinedocs/gcc/Gcov.html)
- [LCOV Documentation](http://ltp.sourceforge.net/coverage/lcov.php)
- [Google Test Documentation](https://google.github.io/googletest/)

## Support

If you encounter issues:
1. Check the GitHub Actions logs for detailed error messages
2. Review SonarCloud project analysis logs
3. Consult the troubleshooting section above (especially the 0% coverage section!)
4. Check the `TESTING.md` file for local testing guidance
5. Review `.github/WORKFLOW_EXPLAINED.md` for detailed workflow explanation
