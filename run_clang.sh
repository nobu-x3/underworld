#!/bin/bash

set echo off
mkdir -p build
mkdir -p bin
rm -rf bin/Debug/Game
# cp -rf assets build/
cmake -G "Ninja" -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build -j$(nproc)
# (cd build && ninja)
(cd bin/Debug && ./Game)
