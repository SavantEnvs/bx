#!/usr/bin/env bash
#
# mayhem/build.sh — build bx's libFuzzer harnesses and its own Catch2 test suite.
#
# bx ships a single amalgamated translation unit (src/amalgamated.cpp), so the library is compiled
# directly with the compiler instead of through GENie: once with $SANITIZER_FLAGS for the
# harnesses, once with normal flags for the test runner (mayhem/build/tests/bx.test).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# Flags upstream's GENie toolchain uses on Linux that the code requires: C++20, SSE4.2 intrinsics,
# BX_CONFIG_DEBUG must be defined (0 = release, as upstream's Release config).
BX_FLAGS="-std=c++20 -msse4.2 -DBX_CONFIG_DEBUG=0 -I$SRC/include -I$SRC/3rdparty"

OUT="$SRC/mayhem/build"
mkdir -p "$OUT/fuzz" "$OUT/tests"

HARNESSES=(fuzz_settings fuzz_vsnprintf fuzz_url fuzz_fromstring fuzz_literal_parser
           fuzz_scanner fuzz_commandline fuzz_filepath fuzz_bounds)

# 1) Sanitized library + harness objects, in parallel.
{
  echo "$CXX $BX_FLAGS -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link -c $SRC/src/amalgamated.cpp -o $OUT/fuzz/bx.o"
  echo "$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c $SRC/mayhem/lsan_off.cc -o $OUT/fuzz/lsan_off.o"
  echo "$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c $STANDALONE_FUZZ_MAIN -o $OUT/fuzz/standalone_main.o"
  for h in "${HARNESSES[@]}"; do
    echo "$CXX $BX_FLAGS -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link -c $SRC/mayhem/harnesses/$h.cpp -o $OUT/fuzz/$h.o"
  done
} | xargs -P "$MAYHEM_JOBS" -I{} sh -c '{}'

for h in "${HARNESSES[@]}"; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz/$h.o" "$OUT/fuzz/bx.o" "$OUT/fuzz/lsan_off.o" \
      -o "$SRC/$h" -lpthread -ldl
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/fuzz/$h.o" "$OUT/fuzz/standalone_main.o" "$OUT/fuzz/bx.o" "$OUT/fuzz/lsan_off.o" \
      -o "$SRC/$h-standalone" -lpthread -ldl
done

# 2) Upstream test suite (tests/*-test.cpp + Catch2 amalgamation), normal flags, one object per TU.
{
  echo "$CXX $BX_FLAGS -O1 $COVERAGE_FLAGS -c $SRC/src/amalgamated.cpp -o $OUT/tests/bx.o"
  echo "$CXX $BX_FLAGS -O1 $COVERAGE_FLAGS -DCATCH_AMALGAMATED_CUSTOM_MAIN -c $SRC/3rdparty/catch/catch_amalgamated.cpp -o $OUT/tests/catch_amalgamated.o"
  for t in "$SRC"/tests/*-test.cpp; do
    echo "$CXX $BX_FLAGS -O1 $COVERAGE_FLAGS -DCATCH_AMALGAMATED_CUSTOM_MAIN -c $t -o $OUT/tests/$(basename "$t" .cpp).o"
  done
} | xargs -P "$MAYHEM_JOBS" -I{} sh -c '{}'

$CXX $COVERAGE_FLAGS "$OUT"/tests/*.o -o "$OUT/tests/bx.test" -lpthread -ldl
