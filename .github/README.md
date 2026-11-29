# GitHub Configuration & CI/CD

This directory contains GitHub-specific configuration files for automated testing, code coverage, and quality analysis.

## 📁 Directory Structure

```
.github/
├── workflows/
│   └── tests-and-coverage.yml    # Main CI/CD workflow
├── SETUP_CHECKLIST.md            # Quick setup guide (start here!)
├── HOW_IT_WORKS.md               # Detailed explanation of the system
└── README.md                     # This file
```

## 🚀 Quick Start

### First Time Setup

**New to this project?** Follow these steps in order:

1. **Read the checklist:** [SETUP_CHECKLIST.md](SETUP_CHECKLIST.md)
   - Simple step-by-step setup (15-20 minutes)
   - Get your SonarCloud token
   - Configure GitHub secrets
   - Enable GitHub App

2. **Understand the system:** [HOW_IT_WORKS.md](HOW_IT_WORKS.md)
   - Visual flow diagram
   - What happens on each PR
   - How coverage is calculated

3. **Detailed reference:** [../SONARCLOUD_SETUP.md](../SONARCLOUD_SETUP.md)
   - Complete documentation
   - Troubleshooting guide
   - Advanced configuration

## 🔄 Workflows

### `tests-and-coverage.yml`

Runs on every push to `master` and on all pull requests.

**What it does:**
1. ✅ Checks out code
2. 📦 Installs dependencies (cmake, lcov, OpenGL libs)
3. 🧪 Runs test suite with coverage
4. 📊 Generates coverage reports (LCOV + HTML)
5. ☁️ Uploads results to SonarCloud
6. 💬 Comments on PR with summary

**Duration:** ~3-5 minutes

**Artifacts:** Coverage reports (kept for 30 days)

## 📊 What You'll See on PRs

When you open a pull request, you'll automatically get:

### GitHub Checks
```
✅ Tests and Code Coverage
   → All 8 tests passed
   → Coverage: 65.3%
   → Artifacts: HTML coverage report

✅ SonarCloud Code Analysis
   → Quality Gate: Passed
   → Coverage change: +2.1%
```

### SonarCloud Metrics
- Coverage percentage and trend
- New bugs/vulnerabilities
- Code smells
- Technical debt
- Duplicate code

### PR Comments
Automated bot comment with:
- Test status
- Link to SonarCloud report
- Coverage summary

## 🔐 Required Secrets

These must be configured in [GitHub Settings → Secrets](https://github.com/afloresescarcega/Minecraft-clone/settings/secrets/actions):

| Secret | Description | Where to get it |
|--------|-------------|-----------------|
| `SONAR_TOKEN` | SonarCloud authentication | [SonarCloud → My Account → Security](https://sonarcloud.io/account/security) |
| `GITHUB_TOKEN` | GitHub API access | Automatically provided by GitHub |

## 🛠️ Local Testing

Before pushing, you can run the same checks locally:

```bash
# Run tests
./run_tests.sh

# Run tests with coverage
./run_coverage.sh

# View coverage report
open build_coverage/coverage_report/index.html
```

## 📈 Coverage Trends

View historical coverage trends:
- **SonarCloud:** https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone
- **Activity tab:** See coverage over time
- **Pull Requests tab:** Compare coverage across PRs

## 🎯 Quality Standards

Current quality gates:
- ✅ All tests must pass
- ✅ No new critical bugs
- ✅ No new security vulnerabilities
- ⚠️ Coverage should not decrease

Want to adjust? Configure in [SonarCloud Quality Gates](https://sonarcloud.io/organizations/afloresescarcega-org/quality_gates).

## 🐛 Troubleshooting

### Workflow doesn't trigger
- Ensure `.github/workflows/tests-and-coverage.yml` is committed
- Check you're pushing to `master` or opening a PR to `master`

### Tests fail on CI but pass locally
- Different OS (Ubuntu vs macOS)
- Different dependency versions
- Check GitHub Actions logs for details

### SonarCloud shows no coverage
- Verify `coverage_filtered.info` in artifacts
- Check `sonar-project.properties` settings
- Ensure SONAR_TOKEN is set correctly

### For more help
See the [troubleshooting section](../SONARCLOUD_SETUP.md#troubleshooting) in SONARCLOUD_SETUP.md

## 🔗 Links

- **GitHub Actions:** https://github.com/afloresescarcega/Minecraft-clone/actions
- **SonarCloud Dashboard:** https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone
- **Testing Guide:** [../TESTING.md](../TESTING.md)
- **Full Setup Guide:** [../SONARCLOUD_SETUP.md](../SONARCLOUD_SETUP.md)

## 📝 Notes

- Coverage reports are kept for 30 days as GitHub artifacts
- SonarCloud analysis history is kept indefinitely
- Workflows can be customized by editing `.yml` files
- Add more workflows by creating new `.yml` files in `workflows/`

---

**Ready to get started?** → [SETUP_CHECKLIST.md](SETUP_CHECKLIST.md)
