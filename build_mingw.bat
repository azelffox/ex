@echo off
if exist ex.exe del ex.exe
set CXX=x86_64-w64-mingw32-g++
%CXX% -std=c++17 -O2 -municode -static -Wall -Wextra ex.cpp -o ex.exe -lshell32 -luser32
if exist ex.exe (
    echo Built a self-contained ex.exe successfully.
) else (
    echo Build failed.
)