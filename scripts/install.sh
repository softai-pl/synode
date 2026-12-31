#!/bin/sh
# Configure, build, and test. Needs flatc and OpenSSL already installed. Does not download CUDA, FlatBuffers, OpenSSL, or a QUIC library.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cmake -S "$root" -B "$root/build"
cmake --build "$root/build"
ctest --test-dir "$root/build" --output-on-failure
