@echo off
if exist ex.exe del ex.exe
cl /nologo /O2 /EHsc /W4 /utf-8 ex.cpp /link /out:ex.exe user32.lib shell32.lib
if exist ex.exe (
    echo Built ex.exe successfully.
) else (
    echo Build failed.
)