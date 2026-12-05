@echo off
zig cc -Iutil -o bin/%1.exe %1/main.c
pushd %1 
"..\\bin\\%1.exe"
popd