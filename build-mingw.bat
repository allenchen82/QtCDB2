@echo off
REM 使用MinGW编译器构建项目
echo ========================================
echo Building with MinGW 64-bit
echo ========================================
echo.
echo WARNING: MinGW build may fail if Qwt or ADLINK libraries
echo are only available in MSVC version!
echo.

REM 设置Qt环境（根据实际路径修改）
set QTDIR=C:\work\Program\Qt6\6.8.3\mingw_64
set PATH=%QTDIR%\bin;%PATH%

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
mingw32-make

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo Build successful!
    echo Executable: bin\Release-MinGW-64\QtCDB2.exe
    echo ========================================
) else (
    echo.
    echo ========================================
    echo Build failed!
    echo Check if Qwt and ADLINK libraries are compatible with MinGW
    echo ========================================
    exit /b 1
)

pause

