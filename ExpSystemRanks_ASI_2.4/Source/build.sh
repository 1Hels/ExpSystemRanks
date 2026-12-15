#!/bin/sh
# Build native x64 core and separate read-only Death Reader with embedded OOZ.
set -eu
cd "$(dirname "$0")"
out=../Stalker2/Binaries/Win64
mkdir -p "$out"
b=$(mktemp -d); trap 'rm -rf "$b"' EXIT
for name in kernel32 user32 ntdll msvcrt; do lld-link /lib /def:$name.def /machine:x64 /out:$b/$name.lib; done
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -funwind-tables -Wall -Wextra -Werror -DDCR_BUILD_DLL -c death_reader.c -o "$b/death_reader.obj"
for src in EmbeddedOozC.cpp ooz/kraken.cpp ooz/bitknit.cpp ooz/lzna.cpp; do
 clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -fno-builtin -funwind-tables -std=c++17 -fno-exceptions -DDCR_FREESTANDING -DNDEBUG -msse4.1 -c "$src" -o "$b/$(basename "$src").obj"
done
clang --target=x86_64-pc-windows-msvc -c win_support.s -o "$b/win_support.obj"
lld-link /dll /Brepro /entry:DllMain /nodefaultlib /machine:x64 /dynamicbase /nxcompat /out:"$b/DCRNativeMultiASI.dll" /implib:"$b/DCRNativeMultiASI.lib" "$b/death_reader.obj" "$b/EmbeddedOozC.cpp.obj" "$b/kraken.cpp.obj" "$b/bitknit.cpp.obj" "$b/lzna.cpp.obj" "$b/win_support.obj" "$b/kernel32.lib" "$b/msvcrt.lib"
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -funwind-tables -Wall -Wextra -Werror -c probe.c -o "$b/probe.obj"
lld-link /dll /Brepro /entry:DllMain /nodefaultlib /machine:x64 /dynamicbase /nxcompat /out:"$b/ESRNativeCore.dll" /implib:"$b/ESRNativeCore.lib" "$b/probe.obj" "$b/win_support.obj" "$b/kernel32.lib" "$b/user32.lib" "$b/ntdll.lib" "$b/msvcrt.lib" "$b/DCRNativeMultiASI.lib"
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -Wall -Wextra -Werror -c asi_loader.c -o "$b/asi_loader.obj"
lld-link /dll /Brepro /entry:DllMain /nodefaultlib /machine:x64 /dynamicbase /nxcompat /out:"$b/ExpSystemRanksASI.asi" "$b/asi_loader.obj" "$b/kernel32.lib" "$b/ESRNativeCore.lib"
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -Wall -Wextra -Werror -c ue4ss_loader.c -o "$b/ue4ss_loader.obj"
lld-link /dll /Brepro /entry:DllMain /nodefaultlib /machine:x64 /dynamicbase /nxcompat /out:"$b/ESRBootstrap.dll" "$b/ue4ss_loader.obj" "$b/kernel32.lib"
cp "$b/DCRNativeMultiASI.dll" "$b/ESRNativeCore.dll" "$b/ExpSystemRanksASI.asi" "$out/"
mkdir -p "$out/ue4ss/Mods/ExpSystemRanks/Scripts"
cp "$b/ESRBootstrap.dll" main.lua "$out/ue4ss/Mods/ExpSystemRanks/Scripts/"
touch "$out/ue4ss/Mods/ExpSystemRanks/enabled.txt"
