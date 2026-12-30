#!/usr/bin/env bash
#
# mayhem/build.sh — builds the fuzz harness for the bridge's RFC 6455 frame codec and its
# known-answer self-test, then the Jazzer.js targets for the TypeScript text parsers (Node,
# Jazzer.js and esbuild come from /opt/toolchains). The plugin proper compiles only against Unreal Engine
# headers, so the real BridgeFrameCodec.cpp is compiled against a small shim of the
# UE core types (mayhem/shim/CoreMinimal.h). No network.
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
PLUGIN=plugin/ue_mcp_bridge/Source/UE_MCP_Bridge/Private
INC="-I$SRC/mayhem/shim -I$SRC/$PLUGIN"
CODEC="$SRC/$PLUGIN/BridgeFrameCodec.cpp"
OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT"

# Fuzz + standalone reproducer, sanitized, DWARF 3. The codec source is compiled in with the harness.
# shellcheck disable=SC2086
$CXX -std=c++17 $SANITIZER_FLAGS $DEBUG_FLAGS $INC -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
$CXX -std=c++17 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE $INC \
    "$SRC/mayhem/fuzz_frame_codec/fuzz_frame_codec.cpp" "$CODEC" "$OUT/lsan_off.o" \
    -o "$SRC/fuzz_frame_codec"
$CXX -std=c++17 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS $INC \
    "$SRC/mayhem/fuzz_frame_codec/fuzz_frame_codec.cpp" "$CODEC" "$OUT/lsan_off.o" "$OUT/standalone_main.o" \
    -o "$SRC/fuzz_frame_codec-standalone"

# Test oracle: project's normal flags, no sanitizers.
$CXX -std=c++17 -O2 $COVERAGE_FLAGS $INC "$SRC/mayhem/codec_selftest.cpp" "$CODEC" -o "$SRC/codec_selftest"

# Upstream's dependencies (zod, which fuzz_epic_input bundles; vitest, for the oracle) from the npm cache the Dockerfile filled
# from package-lock.json. node_modules is gitignored and recreated here, so a `git clean -ffdX` tree builds.
npm ci --offline --ignore-scripts --no-audit --no-fund

# TypeScript targets: bundle each harness with the src/ file it fuzzes into dist/mayhem/<target>.cjs
# (dist/ is gitignored and rebuilt here), then write the launcher Mayhem runs. Jazzer.js owns
# libFuzzer, so the launcher passes Mayhem's libFuzzer arguments through after `--`. Mayhem
# only runs an ELF, so the launcher is a tiny C program (mayhem/jazzer_launcher.c) that execs Node.
: "${JAZZER_HOME:=$(ls -d /opt/toolchains/deps/jazzer.js-* | head -n1)}"
ESBUILD="$JAZZER_HOME/node_modules/.bin/esbuild"
NODE="$(command -v node)"
JAZZER_CLI="$JAZZER_HOME/node_modules/@jazzer.js/core/dist/cli.js"
mkdir -p "$SRC/dist/mayhem"
for t in fuzz_asset_path fuzz_epic_input fuzz_ue_ini fuzz_config_lines fuzz_cpp_header; do
    "$ESBUILD" "$SRC/mayhem/$t/$t.ts" --bundle --platform=node --format=cjs --target=node22 \
        --keep-names --sourcemap=inline --log-level=warning --outfile="$SRC/dist/mayhem/$t.cjs"
    LAUNCH="-DNODE_BIN=\"$NODE\" -DJAZZER_CLI=\"$JAZZER_CLI\" -DBUNDLE=\"$SRC/dist/mayhem/$t.cjs\""
    # shellcheck disable=SC2086
    $CC -O1 $DEBUG_FLAGS $LAUNCH "$SRC/mayhem/jazzer_launcher.c" -o "$SRC/$t"
    # Reproducer: `<target>-standalone <file>` runs one input and exits, like the C++ -standalone binaries.
    # shellcheck disable=SC2086
    $CC -O1 $DEBUG_FLAGS $LAUNCH -DEXTRA_FLAG='"-runs=1"' "$SRC/mayhem/jazzer_launcher.c" -o "$SRC/$t-standalone"
done
