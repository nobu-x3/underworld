#!/bin/bash

set echo off
mkdir -p build
mkdir -p bin
# cp -rf assets build/
rm -rf bin/*
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=True
(cd build && make -j)
(cd bin/Debug && ./coretests)