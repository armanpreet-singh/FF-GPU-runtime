# Contributing to FF-GPU Runtime

Thank you for helping improve FF-GPU Runtime. The repository currently contains a substantial imported Trinity/QEMU source baseline. Contributions should make the downstream project more reproducible and useful without obscuring that provenance.

## Before changing code

1. Read the project [README](README.md), [status](docs/ff-gpu-runtime/STATUS.md) and [architecture](docs/ff-gpu-runtime/ARCHITECTURE.md).
2. Identify whether a file belongs to inherited upstream code or a new FF-GPU-specific component.
3. Keep changes focused. Avoid broad formatting or renaming passes across the QEMU-derived tree.
4. Preserve existing copyright notices, license headers and third-party attributions.

## Change expectations

- Explain the problem and the intended behaviour.
- Include build/test steps and their results. Do not claim a test passed if it was not run.
- For graphics changes, record the GPU model, driver, selected OpenGL renderer, display topology, resolution, refresh rate and power mode.
- For performance results, report frame-time data and test conditions, not only peak FPS or a single utilization percentage.
- For guest/application compatibility reports, include Android version, API level, ABI, image fingerprint and installation source where available. Do not include account credentials or personal data in logs.
- Keep project-specific modules isolated where practical. The proposed extension layout is described in the architecture document; it is a design target, not a claim that those modules already exist.

## Commit and pull-request guidance

Use clear, action-oriented commit messages. Prefer one conceptual change per commit, for example:

- `docs: document baseline GPU diagnostics plan`
- `gpu: log host OpenGL renderer information`
- `monitoring: record frame-time percentiles`

A pull request should describe:

- What changed and why.
- Which files or subsystems are affected.
- How the change was built and tested.
- Known limitations or unverified behaviour.
- Whether inherited upstream code was modified.

## Security and game integrity

Do not submit APK patches, anti-cheat bypasses, game-integrity evasion, process injection or instructions intended to circumvent a publisher's restrictions. Any input-mapping work must remain within applicable game and platform rules.

## Licensing

This repository includes inherited QEMU/Trinity code and third-party components. Retain source headers and license files. Before adding or redistributing a dependency, document its origin and license and check compatibility with the affected files.
