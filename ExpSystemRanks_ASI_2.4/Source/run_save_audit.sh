#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
b=$(mktemp -d)
trap 'rm -rf "$b"' EXIT
python3 test_ooz_scalar_bounds.py
# Upstream *data* only. Pin the source revision and check Git blob SHA1s.
ref=05038060aa68f9187ae9923b2388ca8db40e58d1
for row in \
 'xml.kraken 84216f1080de28d530c528330ae85f9662ff0fa3' \
 'xml.mermaid b21ad2857ad6491a3d16b72c57bd5ebb4e472c07' \
 'xml.selkie 60363fa5896d7f00361fb77525f2c7e1276cd04d' \
 'xml.bitknit 0698885c974223f07a47d544c4fdeacef170e270' \
 'xml.lzna 2197914171d04b614f3dcdf35b296cbf79652217' \
 'xml.leviathan 62f03849a575e47a63de8d70304ce354e3c45ebf' \
 'dickens.kraken c4767204ba69c830bceec591585603c01cfec5e1' \
 'dickens.mermaid a138b422c1d2c3cb79acec8a66f80b211f2c4abc' \
 'dickens.selkie 985977d125d02e2a506e19b9be3f1680eb491dea' \
 'dickens.bitknit f98ea2df60c5bbde78dd16434fa734ea90c622f8' \
 'dickens.lzna 0bb17c6091efd4f0df0090ad94e651bdfc83dd56' \
 'dickens.leviathan 56c1b3e0cd9a0fca5cd199ab6d1351fd2eb0b560'; do
 read -r n sha <<< "$row"
 curl --fail --location --silent --show-error --retry 3 "https://raw.githubusercontent.com/powzix/ooz/$ref/testdata/$n" -o "$b/$n"
 test "$(git hash-object "$b/$n")" = "$sha"
done
# Retain the original ASan run, then repeat the exact same corpus with
# whole-decoder UBSan. The only exception is alignment on the x86 decoder
# translation units (existing intentional unaligned loads/stores).
# Parser and bridge retain full alignment instrumentation. No recover mode.
for pass in address combined; do
 echo "DECODER_SANITIZER_PASS $pass"
 flags=(-fsanitize=address)
 if [ "$pass" = combined ]; then flags=(-fsanitize=address,undefined -fno-sanitize=alignment -fno-sanitize-recover=all); fi
for f in EmbeddedOozC.cpp ooz/kraken.cpp ooz/bitknit.cpp ooz/lzna.cpp; do
 unit_flags=("${flags[@]}")
 if [ "$pass" = combined ] && [ "$f" = EmbeddedOozC.cpp ]; then unit_flags=(-fsanitize=address,undefined -fno-sanitize-recover=all); fi
 clang++ -O1 -g -DNDEBUG -msse4.1 "${unit_flags[@]}" -fno-omit-frame-pointer -c "$f" -o "$b/$(basename "$f").o"
done
objects=("$b/EmbeddedOozC.cpp.o" "$b/kraken.cpp.o" "$b/bitknit.cpp.o" "$b/lzna.cpp.o")
for f in test_death_decode_baseline test_death_fuzz; do
 clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -c "$f.c" -o "$b/$f.o"
 clang++ -fsanitize=address,undefined "$b/$f.o" "${objects[@]}" -o "$b/$f"
 ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$b/$f"
done
clang++ -O1 -g -msse4.1 -fsanitize=address,undefined test_ooz_vectors.cpp "${objects[@]}" -o "$b/vectors"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$b/vectors" "$b/xml.kraken" "$b/xml.mermaid" "$b/xml.selkie"
clang++ -O1 -g -msse4.1 -fsanitize=address,undefined test_ooz_mutation.cpp "${objects[@]}" -o "$b/mutation"
# Capture a deterministic first failing case in CI rather than hide a
# malformed-stream crash by catching it inside the game process.
for n in xml.kraken xml.mermaid xml.selkie; do
 for mode in 0 1; do
  for i in $(seq 0 15); do
   echo "OOZ vector $n mode=$mode index=$i"
   ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 timeout 15s "$b/mutation" "$b/$n" "$mode" "$i"
  done
 done
done
echo "PASS compressed vectors and 96 bounded malformed-stream cases ($pass; not fuzz-safety certification)"
# Additional ordinary upstream vectors, independent of the existing malformed corpus.
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$b/vectors" --write-reference "$b/xml.raw" "$b/xml.kraken" "$b/xml.mermaid" "$b/xml.selkie" "$b/xml.bitknit" "$b/xml.lzna" "$b/xml.leviathan"
# Expected byte count and hash from historical UE4SS 2.4 DeathReader/TEST_RESULTS.txt.
test "$(wc -c < "$b/xml.raw")" -eq 5345280
printf '%s  %s\n' '0e82e54e695c1938e4193448022543845b33020c8be6bf3bf3ead2224903e08c' "$b/xml.raw" | sha256sum --check --strict
echo "PASS historical xml decoded byte identity ($pass)"
echo "PASS six ordinary upstream format vectors ($pass)"
# Restore the second healthy family from the historical 12-vector acceptance.
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$b/vectors" --write-reference "$b/dickens.raw" "$b/dickens.kraken" "$b/dickens.mermaid" "$b/dickens.selkie" "$b/dickens.bitknit" "$b/dickens.lzna" "$b/dickens.leviathan"
# Expected byte count and hash from historical UE4SS 2.4 DeathReader/TEST_RESULTS.txt.
test "$(wc -c < "$b/dickens.raw")" -eq 10192446
printf '%s  %s\n' 'b24c37886142e11d0ee687db6ab06f936207aa7f2ea1fd1d9a36763c7a507e6a' "$b/dickens.raw" | sha256sum --check --strict
echo "PASS historical dickens decoded byte identity ($pass)"
echo "PASS six historical Dickens format vectors ($pass)"
done

