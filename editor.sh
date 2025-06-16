#!/bin/bash

set echo off
mkdir -p build
mkdir -p bin
# cp -rf assets build/
rm -rf bin/Debug/editor
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_EDITOR=True
# cp editor/src/resources bin/Debug/resources
(cd build && make editor -j)
(cd bin/Debug && ./editor)
