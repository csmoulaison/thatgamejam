#!/bin/bash

mkdir -p bin
if [ ! -f "emsdk/upstream/emscripten/emcc" ]; then
	emsdk/emsdk install latest
	emsdk/emsdk activate latest
fi

xxd -i code/shaders/sdf.vert code/generated/sdf_vert_shader.c
xxd -i code/shaders/sdf.frag code/generated/sdf_frag_shader.c
xxd -i code/shaders/screen.vert code/generated/screen_vert_shader.c
xxd -i code/shaders/screen.frag code/generated/screen_frag_shader.c
source emsdk/emsdk_env.sh && \
    emcc code/main.c -o bin/main.html \
    -sUSE_SDL=3 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 \
    -Wall -Werror -Wno-unused -Wno-format \
    -g -gsource-map \
    -sASSERTIONS=2 -sSAFE_HEAP=1 -fsanitize=undefined \
    -sINITIAL_MEMORY=268435456 -sALLOW_TABLE_GROWTH=1 -sSTACK_SIZE=5MB \
    --emrun
