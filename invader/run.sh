#!/bin/bash
set -xue

gcc -O0 invader.c platform_linux.c -o invader

./invader
