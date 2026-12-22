#!/bin/sh
set -eu
mkdir -p build
clang++ -fobjc-arc -std=c++20 -O3 -ffast-math -framework Foundation -framework Metal production/render.mm -o build/render
