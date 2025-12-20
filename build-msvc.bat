@echo off
REM 使用MSVC编译器构建项目
echo ========================================
echo Building with MSVC 2022 64-bit
echo ========================================

REM 设置Qt环境（根据实际路径修改）
set QTDIR=C:\work\Program\Qt6\6.8.3\msvc2022_64
set PATH=%QTDIR%\bin;%PATH%

REM 设置Visual Studio环境
call "C:\work\Program\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat"

REM 清理之前的构建
if exist Makefile del /Q Makefile
if exist Makefile.* del /Q Makefile.*
if exist debug-* rmdir /S /Q debug-*
if exist release-* rmdir /S /Q release-*
if exist GeneratedFiles rmdir /S /Q GeneratedFiles

REM 生成Makefile
echo.
echo Generating Makefile...
qmake NewQTCdb-QT.pro

REM 编译
echo.
echo Building project...
nmake

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo Build successful!
    echo Executable: bin\Release-MSVC-64\QtCDB2.exe
    echo ========================================
) else (
    echo.
    echo ========================================
    echo Build failed!
    echo ========================================
    exit /b 1
)

pause

