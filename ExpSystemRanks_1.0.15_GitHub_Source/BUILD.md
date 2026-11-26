# Build DCRNative.dll

## Windows (x64)

Install LLVM with clang and lld-link (LLVM 17 recommended). Add its bin directory to PATH. No Zone Kit, Lua SDK, or proprietary Oodle SDK is required for the native DLL. The supplied kernel32.def declares the Windows imports used by the library.

Open Command Prompt in the repository directory and run:

```bat
build.bat
```

Output: `build/DCRNative.dll`. To inspect its SHA-256 hash:

```powershell
Get-FileHash .\build\DCRNative.dll -Algorithm SHA256
```

## Linux cross-build (verified)

With clang and LLD installed, run from the repository root:

```sh
lld-link /lib /def:kernel32.def /machine:x64 /out:kernel32.lib
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -c Native_source.c -o Native_source.obj
lld-link /dll /entry:DllMain /nodefaultlib /machine:x64 /subsystem:windows /out:DCRNative.dll Native_source.obj kernel32.lib
```

Verified with clang 17.0.0 (LLVM commit 10999b6d034fe318f3d56c83bddb6572593a8bb0) and LLD 17.0.0. The rebuilt 14,336-byte DLL differed from the local candidate only in two bytes within the PE COFF timestamp field. Other toolchain versions may generate different binaries. The Windows batch wrapper has not been run on Windows in this environment.

For the separate decoder, see THIRD_PARTY_NOTICES.md. This build script does not build or download OOZ.
