# Windows Baseline Build Notes

These instructions describe the inherited Trinity/QEMU build workflow. They are a starting point for reproducing the baseline, **not a claim that the current toolchain has already been tested on every Windows machine**.

## Target environment

- Windows x64 host.
- MSYS2 installed in a path without spaces.
- **MSYS2 MinGW x64** terminal (not the plain MSYS terminal).
- WHPX available and enabled for the Windows host.
- Git with submodule support.

## 1. Clone and initialise submodules

From PowerShell:

```powershell
git clone --recurse-submodules https://github.com/armanpreet-singh/FF-GPU-Runtime.git
cd FF-GPU-Runtime
git submodule update --init --recursive
git submodule status --recursive
```

A leading `-` in submodule status means a submodule is not initialised. Resolve that before configuring the build.

## 2. Install the inherited MSYS2 dependencies

Open **MSYS2 MinGW x64** and install the dependency set recorded by the upstream Windows build instructions:

```bash
pacman -S base-devel git \
  mingw-w64-x86_64-binutils mingw-w64-x86_64-crt-git \
  mingw-w64-x86_64-headers-git mingw-w64-x86_64-gcc-libs \
  mingw-w64-x86_64-gcc mingw-w64-x86_64-gdb \
  mingw-w64-x86_64-make mingw-w64-x86_64-tools-git \
  mingw-w64-x86_64-pkg-config mingw-w64-x86_64-winpthreads-git \
  mingw-w64-x86_64-libwinpthread-git mingw-w64-x86_64-winstorecompat-git \
  mingw-w64-x86_64-libmangle-git mingw-w64-x86_64-pixman \
  mingw-w64-x86_64-SDL2 mingw-w64-x86_64-glib2 \
  mingw-w64-x86_64-capstone mingw-w64-x86_64-glfw \
  mingw-w64-x86_64-lzo2 mingw-w64-x86_64-libxml2 \
  mingw-w64-x86_64-libjpeg-turbo mingw-w64-x86_64-libpng
```

The upstream instructions also used compatibility aliases for several binutils executables. Run these in the same MinGW x64 environment if the configure step reports the cross-prefixed tools are missing:

```bash
cp /mingw64/bin/ar.exe /mingw64/bin/x86_64-w64-mingw32-ar.exe
cp /mingw64/bin/ranlib.exe /mingw64/bin/x86_64-w64-mingw32-ranlib.exe
cp /mingw64/bin/windres.exe /mingw64/bin/x86_64-w64-mingw32-windres.exe
cp /mingw64/bin/objcopy.exe /mingw64/bin/x86_64-w64-mingw32-objcopy.exe
cp /mingw64/bin/nm.exe /mingw64/bin/x86_64-w64-mingw32-nm.exe
cp /mingw64/bin/strip.exe /mingw64/bin/x86_64-w64-mingw32-strip.exe
```

## 3. Configure

In the MSYS2 MinGW x64 terminal, change to the repository root. MSYS2 uses paths such as `/c/Users/...` rather than ordinary PowerShell path syntax.

```bash
./configure --cross-prefix=x86_64-w64-mingw32- \
  --disable-gtk --enable-sdl --enable-whpx \
  --target-list=x86_64-softmmu --disable-werror
```

## 4. Compile

```bash
make install -j$(nproc)
```

## 5. Record the result

For a useful baseline report, record:

- Windows edition/build and power mode.
- CPU model and logical-core count.
- GPU model(s), NVIDIA driver version and laptop display topology.
- MSYS2 package/toolchain versions.
- Configure output and build result.
- Guest image version and checksum.
- Whether WHPX initialised and whether the guest reached a stable boot.
- Any build logs or runtime logs with personal information removed.

## Limitations

- The repository reports QEMU version 5.0.50 and uses an older configure/Make build system.
- These commands are inherited from the Trinity Windows build instructions; current MSYS2 package availability or host configuration may require adjustments.
- A successful compile does not establish Android application compatibility or prove that the RTX 4050 is the active rendering adapter.
- Do not treat old runtime command lines or bundled binaries as proof of a validated FF-GPU Runtime release.

For upstream context, see the [Trinity Emulator repository](https://github.com/TrinityEmulator/TrinityEmulator).
