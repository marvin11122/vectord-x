# CI — VECTORD X

## Why not GitHub Actions YAML on push?

The machine OAuth token (`gh`) has scopes `repo gist read:org` but **not** `workflow`.
GitHub refuses creating/updating `.github/workflows/*` without that scope.

## What we use instead: `vxci`

```bash
make ci              # host-tests + phase03, posts commit status
make ci-install      # pre-push hook runs vxci
./tools/vxci run
./tools/vxci status
```

`vxci` posts **Commit Status** checks (`vectord-x/phase03`) via the GitHub API
using only the `repo` scope — visible on commits/PRs as a green check.

## Optional: enable real Actions

1. Browser: GitHub → Settings → Applications → authorize `workflow` scope, **or**
2. `gh auth refresh -h github.com -s workflow,repo` (device flow)
3. Then:
```bash
mkdir -p .github/workflows
cp docs/ci-qemu-proof.yml .github/workflows/qemu-proof.yml
git add .github && git commit -m "ci: enable Actions" && git push
```

Template: [`docs/ci-qemu-proof.yml`](ci-qemu-proof.yml)
