# Build DCRNativeMulti.dll

## Windows (x64)

Install LLVM with clang and lld-link (LLVM 17 recommended). Add its bin directory to PATH. No Zone Kit, Lua SDK, or proprietary Oodle SDK is required for the native DLL. The supplied kernel32.def declares the Windows imports used by the library.

Open Command Prompt in the repository directory and run:

```bat
build.bat
```

Output: `build/DCRNativeMulti.dll`. To inspect its SHA-256 hash:

```powershell
Get-FileHash .\build\DCRNativeMulti.dll -Algorithm SHA256
```

## Linux cross-build (verified)

With clang and LLD installed, run from the repository root:

```sh
lld-link /lib /def:kernel32.def /machine:x64 /out:kernel32.lib
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -c Native_source.c -o Native_source.obj
lld-link /dll /entry:DllMain /nodefaultlib /machine:x64 /subsystem:windows /out:DCRNativeMulti.dll Native_source.obj kernel32.lib
```

Cross-compiled with clang/LLD 17. Windows build wrapper has not been run here. The author verified the split installation on GOG. A repeat Linux cross-build matched the distributed DLL byte for byte except for its PE COFF timestamp (four-byte field; two bytes differed in this build). The SHA-256 will therefore differ unless the original timestamp is reproduced. These steps build our DLL only, not the upstream OOZ executable.
