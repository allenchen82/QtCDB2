@echo off
REM 清理构建文件
echo Cleaning build files...

if exist Makefile del /Q Makefile
if exist Makefile.* del /Q Makefile.*
if exist debug-* rmdir /S /Q debug-* 2>nul
if exist release-* rmdir /S /Q release-* 2>nul
if exist GeneratedFiles rmdir /S /Q GeneratedFiles 2>nul
if exist bin rmdir /S /Q bin 2>nul

echo Clean completed!

