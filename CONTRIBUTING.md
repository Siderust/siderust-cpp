# Contributing

Use Conventional Commits 1.0.0 (optional scopes, `!` and `BREAKING CHANGE:` for breaking changes). Preserve the PR title and relevant commit body when squash merging.

Install `uv tool install commitizen==4.20.1` and use `cz commit` locally. CI validates PR titles.

Commitizen is the sole version and changelog generator. Do not edit release version fields or generated changelog sections manually. On a clean release branch with all tags:

```sh
cz bump --dry-run --check-consistency
cz bump --yes --check-consistency
```

Review the release commit, CMake version and incremental changelog, and run existing package checks. Only publish the local tag after the release commit is integrated into main and validated. If squash merging, recreate the tag on the validated merged commit using `cz version --project --tag`. Existing CMake/CPack, ABI checks and DEB/RPM publication remain in force. Pre-1.0 breaking changes use minor increments.

Initialize the shared DevOps tooling with `git submodule update --init --recursive` before using Commitizen. Preserve the Conventional Commit PR title as the merge commit subject.
