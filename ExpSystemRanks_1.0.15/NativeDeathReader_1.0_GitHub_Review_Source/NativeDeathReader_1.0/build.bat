@echo off
setlocal
cd /d "%~dp0"
where clang >nul 2>&1 || (echo Install LLVM 17 and add it to PATH. & exit /b 1)
where lld-link >nul 2>&1 || exit /b 1
if not exist build mkdir build
lld-link /lib /def:kernel32.def /machine:x64 /out:build\kernel32.lib || exit /b 1
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -c Native_source.c -o build\Native_source.obj || exit /b 1
lld-link /dll /entry:DllMain /nodefaultlib /machine:x64 /subsystem:windows /out:build\DCRNativeMulti.dll build\Native_source.obj build\kernel32.lib || exit /b 1
echo Built build\DCRNativeMulti.dll
