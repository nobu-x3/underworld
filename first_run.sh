#!/bin/bash

set echo off
git submodule update --init --recursive
vendor/SDL_image/external/download.sh
