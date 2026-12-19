#!/bin/bash
set -xue

gcc -O0 invader.c -o invader

./invader
