@echo OFF
pushd build
REM clang -gcodeview -O0 -w -MTd -Wl,/nodefaultlib:libcmt -Wl,/defaultlib:libcmtd -o practice.exe ../../src/main.c -I../../../SDL/include -I../../../glad/include -I../../../cglm/include -I../../../freetype/include -L../../lib/win -lSDL3.lib -lfreetype.lib
REM clang -gcodeview -O0 -w -o practice.exe ../../src/main.c -I../../../SDL/include -I../../../glad/include -I../../../cglm/include -I../../../freetype/include -L../../lib/win -lSDL3.lib -lfreetype.lib
REM clang -gcodeview -O0 -w -o practice.exe ../../src/main.c -I../../../SDL/include -I../../../glad/include -I../../../cglm/include -I../../../freetype/include -L../../lib/win -lSDL3.lib -lfreetype.lib

REM cl /Felearnopengl /EHsc /Zi /DEBUG msvcrt.lib glfw3.lib user32.lib gdi32.lib shell32.lib ../src/*.cpp ../src/*.c -I../include 
REM /link /libpath:../lib/ assimp-vc143-mt.lib /NODEFAULTLIB:libcmt

REM clang-cl /Fepractice /EHsc /Zi /DEBUG msvcrt.lib user32.lib gdi32.lib shell32.lib ../../src/main.c -I../../../SDL/include -I../../../glad/include -I../../../cglm/include -I../../../freetype/include /link /libpath:../../lib/win SDL3.lib freetype.lib /NODEFAULTLIB:libcmt

clang-cl /Fed3drenderer /EHsc /Zi /DEBUG /MTd /std:c++17 /Zc:inline /fp:fast libcmtd.lib SDL3.lib user32.lib gdi32.lib shell32.lib d3d11.lib dxgi.lib d3dcompiler.lib winmm.lib dxguid.lib ../src/main.cpp -I../../SDL/include -I../../imgui-docking -I../../glm /link /libpath:../lib /NODEFAULTLIB:libcmt
popd
