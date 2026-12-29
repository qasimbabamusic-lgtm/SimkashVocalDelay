# GitHub Cloud Build — Simkash Vocal Delay

The workflow is already included at `.github/workflows/windows-vst3-build.yml`.

1. Extract the complete package ZIP.
2. Create a new empty **Private** GitHub repository (do not initialize it with a README).
3. In the repository, use **Add file → Upload files** and drag the extracted project folder into the upload area.
4. Verify that `CMakeLists.txt` and `.github/workflows/windows-vst3-build.yml` are included in the upload tree.
5. Commit directly to `main`.
6. Open **Actions** and follow **Build Simkash Vocal Delay VST3**.
7. Download the `Simkash-Vocal-Delay-Windows-x64-VST3` artifact after a successful green run.

Do not upload only the ZIP archive into the repository. GitHub Actions discovers workflow files only when the YAML file is committed under `.github/workflows/`.

Official GitHub documentation:
- Workflow file location: https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax
- Upload files/folders in the web interface: https://docs.github.com/en/repositories/working-with-files/managing-files/adding-a-file-to-a-repository
