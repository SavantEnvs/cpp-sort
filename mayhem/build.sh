#!/usr/bin/env bash
#
# mayhem/build.sh — build the cpp-sort fuzz harnesses, the known-answer self-test and upstream's test suite.
# cpp-sort is header-only (C++17, no dependencies): the "project" is compiled into each harness
# translation unit, so $SANITIZER_FLAGS and SanCov (-fsanitize=fuzzer-no-link) apply to the library
# code itself. Re-runnable and offline: nothing is fetched (the test suite's Catch2 and RapidCheck
# come from /opt/toolchains/deps, pre-fetched by mayhem/Dockerfile).
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OBJ="$SRC/build-mayhem"          # gitignored (upstream .gitignore has `build*`)
mkdir -p "$OBJ"
TARGETS="fuzz_merge_insertion fuzz_pdq fuzz_spread fuzz_sorters fuzz_counting fuzz_adapters fuzz_verge"

# Leak detection off at build time (docs/rules/c.md); ASan + UBSan stay on.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OBJ/lsan_off.o"
# The run-once driver is C: compile it as C so LLVMFuzzerTestOneInput keeps C linkage.
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OBJ/standalone_main.o"

# 1) Sanitized + SanCov-instrumented harness objects (library headers included).
# merge_insertion_sorter keeps its list sentinel as a base-class node and static_casts it to the full
# node type (detail/fixed_size_list.h, never dereferenced). Clang's object-size check reports that on
# every input with 2+ elements and would hide the rest of the sorter, so it is relaxed for that one
# harness only; ASan and every other UBSan check stay on and halting.
compile() {
  extra=""
  [ "$1" = fuzz_merge_insertion ] && extra="-fno-sanitize=object-size"
  $CXX -std=c++17 -O1 $SANITIZER_FLAGS $extra $DEBUG_FLAGS -fsanitize=fuzzer-no-link \
    -Iinclude -Imayhem -c "mayhem/$1.cpp" -o "$OBJ/$1.o"
}
export -f compile; export OBJ
printf '%s\n' $TARGETS | xargs -P "$MAYHEM_JOBS" -I{} bash -c 'compile {}'

# 2) Link each twice: libFuzzer binary + standalone reproducer.
for t in $TARGETS; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OBJ/$t.o" "$OBJ/lsan_off.o" -o "$SRC/$t"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$OBJ/$t.o" "$OBJ/standalone_main.o" "$OBJ/lsan_off.o" -o "$SRC/$t-standalone"
done

# 3) The known-answer self-test, with NORMAL flags (no sanitizers) — an independent oracle build.
$CXX -std=c++17 -O2 $COVERAGE_FLAGS -Iinclude mayhem/selftest.cpp -o "$SRC/mayhem-selftest"

# 4) Upstream's own test suite (tests/: Catch2 + RapidCheck), NORMAL flags (no sanitizers), built
# offline from the pre-fetched sources. mayhem/test.sh runs it with ctest. Out of tree, in the
# gitignored build-mayhem/.
DEPS=/opt/toolchains/deps
CATCH2_SRC=$(ls -d "$DEPS"/catch2-*/src | head -n1)
RAPIDCHECK_SRC=$(ls -d "$DEPS"/rapidcheck-*/src | head -n1)
cmake -S . -B "$OBJ/tests" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCPPSORT_BUILD_TESTING=ON \
  -DBUILD_TESTING=ON \
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON \
  -DFETCHCONTENT_SOURCE_DIR_CATCH2="$CATCH2_SRC" \
  -DFETCHCONTENT_SOURCE_DIR_RAPIDCHECK="$RAPIDCHECK_SRC" \
  -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build "$OBJ/tests" -j "$MAYHEM_JOBS"
