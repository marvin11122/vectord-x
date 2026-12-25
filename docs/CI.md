# CI

GitHub Actions workflow is provided as `docs/ci-qemu-proof.yml`.

To enable (needs `workflow` scope on the pushing token):

```bash
mkdir -p .github/workflows
cp docs/ci-qemu-proof.yml .github/workflows/qemu-proof.yml
git add .github && git commit -m "ci: enable QEMU phase03 workflow" && git push
```

Or paste the file in the GitHub UI under Actions.
