#!/bin/bash

set echo off
mkdir -p build
mkdir -p bin
# cp -rf assets build/
rm -rf bin/*
(cd vendor/SDL_shadercross/external && ./download.sh)
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCOMPILE_ASSETS=True
(cd build && make -j)
bin/Debug/underworld