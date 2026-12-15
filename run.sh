#!/usr/bin/env bash
# Build (incrementally) and launch the sandbox.
#
#   ./run.sh              build release if needed, then run
#   ./run.sh -n           run the last build without building
#   ./run.sh -d           use the debug preset
#   ./run.sh -c           clean the build directory first (full rebuild)
#   ./run.sh -t           also run the unit tests before launching
#   ./run.sh -- ARGS...   pass remaining arguments to the sandbox
set -euo pipefail

cd "$(dirname "$0")"

preset=release
build=1
clean=0
tests=0

usage() {
    sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -n|--no-build) build=0 ;;
        -d|--debug)    preset=debug ;;
        -c|--clean)    clean=1 ;;
        -t|--test)     tests=1 ;;
        -h|--help)     usage; exit 0 ;;
        --)            shift; break ;;
        *)             echo "Unknown option: $1" >&2; usage >&2; exit 1 ;;
    esac
    shift
done

build_dir="build/$preset"
exe="$build_dir/sandbox/sandbox"

if [[ $clean -eq 1 ]]; then
    echo "==> Removing $build_dir"
    rm -rf "$build_dir"
fi

if [[ $build -eq 1 ]]; then
    if [[ ! -f "$build_dir/CMakeCache.txt" ]]; then
        echo "==> Configuring ($preset)"
        cmake --preset "$preset"
    fi
    echo "==> Building ($preset)"
    cmake --build --preset "$preset" --parallel
elif [[ ! -x "$exe" ]]; then
    echo "No $preset build found at $exe. Run without -n to build it." >&2
    exit 1
fi

if [[ $tests -eq 1 ]]; then
    echo "==> Testing ($preset)"
    ctest --preset "$preset"
fi

echo "==> Running $exe"
exec "$exe" "$@"
