#!/bin/bash

set echo off
mkdir -p build
mkdir -p bin
# cp -rf assets build/
rm -rf bin/Debug/underworld
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Debug
(cd build && ninja)
(cd bin/Debug && ./Game)
