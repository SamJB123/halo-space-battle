#!/bin/sh
set -eu
mkdir -p build
clang++ -O3 -std=c++20 production/envelope.cpp -o build/envelope
build/envelope "$@"
.venv/bin/python production/envelope.py "$@"


