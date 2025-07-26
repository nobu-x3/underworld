#!/bin/bash

set echo off

mkdir bin
mkdir bin/Debug
mkdir bin/Debug/assets
mkdir bin/Debug/assets/shaders
mkdir bin/Debug/assets/shaders/SPIRV
cp -r assets/textures bin/Debug/assets/textures
cp -r assets/atlases bin/Debug/assets/atlases
cp -r assets/scenes bin/Debug/assets/scenes

for filename in assets/shaders/*.hlsl; do
    if [[ -f "$filename" ]]; then
        base_name="${filename##*/}"
        name_no_ext="${base_name%.hlsl}"

        # SPIR-V output
        spirv_out="bin/Debug/assets/shaders/SPIRV/${name_no_ext}.spv"
        glslangValidator -D -e main -V "$filename" -o "$spirv_out"
        # glslangValidator "$filename" -o "bin/assets/shaders/MSL/${filename/.hlsl/.msl}"
        # glslangValidator "$filename" -o "bin/assets/shaders/DXIL/${filename/.hlsl/.dxil}"
    fi
done
