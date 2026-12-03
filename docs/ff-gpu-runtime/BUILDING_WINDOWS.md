# Windows Baseline Build Notes

These instructions describe the inherited Trinity/QEMU build workflow. They are a starting point for reproducing the baseline, **not a claim that the current toolchain has already been tested on every Windows machine**.

## Target environment

- Windows x64 host.
- MSYS2 installed in a path without spaces.
- **MSYS2 UCRT64 terminal** (not the plain MSYS terminal).
- UCRT64 MinGW-w64 GCC toolchain and packages from the UCRT64 repository.
- WHPX available and enabled for the Windows host.
- Git with submodule support.

MSYS2's current environment guidance recommends UCRT64 for the GCC-based 64-bit Windows environment. The former workflow selected MINGW64; GitHub Actions logged a deprecation warning for that environment. See [MSYS2 environments](https://www.msys2.org/docs/environments/).

## 1. Clone and initialise submodules

From PowerShell:

```powershell
git clone --recurse-submodules https://github.com/armanpreet-singh/FF-GPU-Runtime.git
cd FF-GPU-Runtime
git submodule update --init --recursive
git submodule status --recursive
```

A leading `-` in submodule status means a submodule is not initialised. Resolve that before configuring the build.

The imported source snapshot must include the pinned `slirp` gitlink. Verify it explicitly:

```bash
test -f slirp/Makefile
git -C slirp rev-parse HEAD
```

The current source pin is `2faae0f778f818fadc873308f983289df697eb93` from the Trinity/QEMU upstream tree. Its submodule URL is a GitHub mirror at `https://github.com/qemu/libslirp.git`; the SHA is kept unchanged. Do not substitute an arbitrary newer libslirp revision into this QEMU 5.0.50 source snapshot.

## 2. Install the UCRT64 dependencies

Open **MSYS2 UCRT64** and install the dependency set used by the current Windows CI workflow:

```bash
pacman -S --needed \\
  base-devel git \\
  mingw-w64-ucrt-x86_64-toolchain \\
  mingw-w64-ucrt-x86_64-tools \\
  mingw-w64-ucrt-x86_64-make \\
  mingw-w64-ucrt-x86_64-pkgconf \\
  mingw-w64-ucrt-x86_64-winstorecompat \\
  mingw-w64-ucrt-x86_64-libmangle \\
  mingw-w64-ucrt-x86_64-pixman \\
  mingw-w64-ucrt-x86_64-SDL2 \\
  mingw-w64-ucrt-x86_64-glib2 \\
  mingw-w64-ucrt-x86_64-capstone \\
  mingw-w64-ucrt-x86_64-glfw \\
  mingw-w64-ucrt-x86_64-lzo2 \\
  mingw-w64-ucrt-x86_64-libxml2 \\
  mingw-w64-ucrt-x86_64-libjpeg-turbo \\
  mingw-w64-ucrt-x86_64-libpng
```

The previous package names ending in `-git` for the MinGW tools, winstorecompat and libmangle targets are no longer the install names. The current packages are `mingw-w64-ucrt-x86_64-tools`, `mingw-w64-ucrt-x86_64-winstorecompat` and `mingw-w64-ucrt-x86_64-libmangle`. GLFW is installed from the UCRT64 repository as `mingw-w64-ucrt-x86_64-glfw`.

For package details, see the [UCRT64 toolchain group](https://packages.msys2.org/groups/mingw-w64-ucrt-x86_64-toolchain), [UCRT64 tools package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-tools), and [UCRT64 GLFW package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-glfw).

## 3. Prepare cross-prefixed binutils

The QEMU-era configure script is invoked with `x86_64-w64-mingw32-` as its cross prefix. Create compatibility aliases for the binutils commands only when the prefixed name is absent:

```bash
for tool in ar ranlib windres objcopy nm strip; do
  source="/ucrt64/bin/$tool.exe"
  target="/ucrt64/bin/x86_64-w64-mingw32-$tool.exe"
  test -x "$source"
  if [[ ! -e "$target" ]]; then
    cp "$source" "$target"
  fi
done
```

The UCRT64 GCC package provides the `x86_64-w64-mingw32-gcc` compiler used by the configure cross prefix.

## 4. Configure

In the MSYS2 UCRT64 terminal, change to the repository root. MSYS2 uses paths such as `/c/Users/...` rather than ordinary PowerShell path syntax.

```bash
./configure --cross-prefix=x86_64-w64-mingw32- \\
  --disable-gtk --enable-sdl --enable-whpx \\
  --target-list=x86_64-softmmu --disable-werror
```

## 5. Compile

```bash
make -j"$(nproc)"
```

To install the configured build into the selected prefix, run `make install` after a successful compile.

## 6. Record the result

For a useful baseline report, record:

- Windows edition/build and power mode.
- CPU model and logical-core count.
- GPU model(s), NVIDIA driver version and laptop display topology.
- MSYS2 package/toolchain versions and the `MSYSTEM` value (expected: `UCRT64`).
- Configure output and build result.
- Guest image version and checksum.
- Whether WHPX initialised and whether the guest reached a stable boot.
- Any build logs or runtime logs with personal information removed.

## Limitations

- The repository reports QEMU version 5.0.50 and uses an older configure/Make build system.
- The CI package/environment migration is a toolchain-maintenance step. A successful package installation is not proof that configure, compilation, Android boot or renderer operation succeeded.
- Current MSYS2 package versions are newer than the inherited QEMU snapshot; compile-time API incompatibilities may be revealed after the job passes dependency installation.
- A successful compile does not establish Android application compatibility or prove which physical GPU is the active rendering adapter.
- Do not treat old runtime command lines or bundled binaries as proof of a validated FF-GPU Runtime release.

For upstream context, see the [Trinity Emulator repository](https://github.com/TrinityEmulator/TrinityEmulator).
