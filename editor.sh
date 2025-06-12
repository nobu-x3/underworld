#!/bin/bash

set echo off
mkdir -p build
mkdir -p bin
# cp -rf assets build/
rm -rf bin/Debug/underworld
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_EDITOR=True
(cd build && make editor -j)
(cd bin/Debug && ./editor)
