#!/bin/bash
set -eu

if [ "$#" -ne 3 ]; then
  echo "Uso: $0 NUMALG_PREFIX OPT_PREFIX VALIDATION_DIR" >&2
  exit 2
fi

SOURCE_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
NUMALG_PREFIX=$1
OPT_PREFIX=$2
VALIDATION_DIR=$3

test -f "$NUMALG_PREFIX/lib/cmake/vmar_numalg/vmar_numalgConfig.cmake" || {
  echo "No se encontró el paquete CMake fijado de NumAlg en $NUMALG_PREFIX" >&2
  exit 2
}
test -f "$OPT_PREFIX/lib/cmake/vmar_opt/vmar_optConfig.cmake" || {
  echo "No se encontró el paquete CMake fijado de Opt en $OPT_PREFIX" >&2
  exit 2
}
test ! -e "$VALIDATION_DIR" || {
  echo "Ya existe $VALIDATION_DIR; no se modificó." >&2
  exit 2
}

mkdir -p "$VALIDATION_DIR"
PREFIX_PATH="$OPT_PREFIX;$NUMALG_PREFIX"

set -o pipefail
cmake -S "$SOURCE_DIR" -B "$VALIDATION_DIR/identsys-build-release" \
  -DCMAKE_PREFIX_PATH="$PREFIX_PATH" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$VALIDATION_DIR/identsys-install" \
  -DIDENTSYS_BUILD_TESTS=ON 2>&1 | tee "$VALIDATION_DIR/configure-release.log"
cmake --build "$VALIDATION_DIR/identsys-build-release" --parallel 4 \
  2>&1 | tee "$VALIDATION_DIR/build-release.log"
ctest --test-dir "$VALIDATION_DIR/identsys-build-release" --output-on-failure \
  2>&1 | tee "$VALIDATION_DIR/ctest-release.log"

cmake -S "$SOURCE_DIR" -B "$VALIDATION_DIR/identsys-build-sanitize" \
  -DCMAKE_PREFIX_PATH="$PREFIX_PATH" \
  -DCMAKE_BUILD_TYPE=Debug \
  -DIDENTSYS_ENABLE_SANITIZERS=ON \
  -DIDENTSYS_BUILD_TESTS=ON 2>&1 | tee "$VALIDATION_DIR/configure-sanitize.log"
cmake --build "$VALIDATION_DIR/identsys-build-sanitize" --parallel 4 \
  2>&1 | tee "$VALIDATION_DIR/build-sanitize.log"
ctest --test-dir "$VALIDATION_DIR/identsys-build-sanitize" --output-on-failure \
  2>&1 | tee "$VALIDATION_DIR/ctest-sanitize.log"

cmake --install "$VALIDATION_DIR/identsys-build-release" \
  2>&1 | tee "$VALIDATION_DIR/install.log"
cmake -S "$SOURCE_DIR/examples/installed_consumer" \
  -B "$VALIDATION_DIR/consumer-build" \
  -DCMAKE_PREFIX_PATH="$VALIDATION_DIR/identsys-install;$PREFIX_PATH" \
  -DCMAKE_BUILD_TYPE=Release 2>&1 | tee "$VALIDATION_DIR/consumer-configure.log"
cmake --build "$VALIDATION_DIR/consumer-build" --parallel 4 \
  2>&1 | tee "$VALIDATION_DIR/consumer-build.log"
"$VALIDATION_DIR/consumer-build/identsys_external_consumer" \
  2>&1 | tee "$VALIDATION_DIR/consumer-run.log"

nm -gU "$VALIDATION_DIR/identsys-install/lib/libvmar_identsys.dylib" \
  | grep '_vmar_identsys_' | tee "$VALIDATION_DIR/public-symbols.txt"
echo "IDENTSYS-H01 native macOS gates PASS"
