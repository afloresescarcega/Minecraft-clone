# SonarCloud Coverage Setup - Quick Checklist

Use this checklist to quickly set up automated coverage reporting on pull requests.

## ☐ Step 1: Get SonarCloud Token (5 minutes)

1. ☐ Go to https://sonarcloud.io
2. ☐ Log in with GitHub
3. ☐ Click profile icon → **My Account** → **Security** tab
4. ☐ Generate token named: `GitHub Actions - Minecraft Clone`
5. ☐ **Copy the token** (you won't see it again!)

## ☐ Step 2: Add Token to GitHub (2 minutes)

1. ☐ Go to: https://github.com/afloresescarcega/Minecraft-clone/settings/secrets/actions
2. ☐ Click **New repository secret**
3. ☐ Name: `SONAR_TOKEN`
4. ☐ Value: Paste your SonarCloud token
5. ☐ Click **Add secret**

## ☐ Step 3: Enable SonarCloud GitHub App (3 minutes)

1. ☐ Go to: https://github.com/apps/sonarcloud
2. ☐ Click **Configure**
3. ☐ Select `afloresescarcega` organization
4. ☐ Under Repository access, select `Minecraft-clone`
5. ☐ Click **Save**

## ☐ Step 4: Configure SonarCloud Project (5 minutes)

1. ☐ Go to: https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone
2. ☐ Click **Administration** → **Pull Requests**
3. ☐ Enable **Pull Request Decoration**
4. ☐ Click **Administration** → **Analysis Method**
5. ☐ Select **GitHub Actions**

## ☐ Step 5: Push Your Code (2 minutes)

```bash
# On your current branch
git add .
git commit -m "Add test suite with SonarCloud coverage integration"
git push origin HEAD
```

## ☐ Step 6: Create Test PR (2 minutes)

1. ☐ Go to GitHub and create a PR from your branch to `master`
2. ☐ Wait for GitHub Actions to run (~3-5 minutes)
3. ☐ Check that tests pass ✅
4. ☐ Verify SonarCloud reports coverage

## ☐ Step 7: Verify Success

### GitHub Actions Tab:
- ☐ Workflow "Tests and Code Coverage" appears
- ☐ All jobs complete successfully (green checkmarks)

### Pull Request Page:
- ☐ SonarCloud check appears and passes
- ☐ Coverage metrics visible in PR checks
- ☐ Optional: SonarCloud bot comments on PR

### SonarCloud Dashboard:
- ☐ Go to: https://sonarcloud.io/project/overview?id=afloresescarcega_Minecraft-clone
- ☐ Click **Pull Requests** tab
- ☐ Your PR shows with coverage percentage
- ☐ Can drill down into covered/uncovered lines

---

## ✅ You're Done!

Every future pull request will automatically:
- Run all tests
- Generate code coverage
- Report coverage to SonarCloud
- Show coverage metrics directly in the PR

## 🎯 Next Steps

- [ ] Add coverage badge to README
- [ ] Set coverage goals (e.g., 80% for new code)
- [ ] Write more tests to increase coverage
- [ ] Monitor coverage trends over time

## 📚 Full Documentation

See `SONARCLOUD_SETUP.md` for detailed instructions and troubleshooting.
