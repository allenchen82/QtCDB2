@echo off
setlocal enabledelayedexpansion

echo ========================================
echo QtCDB2 安装包准备脚本
echo ========================================

REM 设置路径
set PROJECT_DIR=%~dp0..
set BUILD_DIR=%PROJECT_DIR%\bin\Release-MSVC-64
set DATA_DIR=%PROJECT_DIR%\installer\packages\com.yourcompany.qtcdb2\data
set QT_DIR=C:\Qt\6.8.3\msvc2019_64
set QWT_DIR=C:\qwt-6.3.0
set ADLINK_DIR=C:\ADLINK\WD-DASK

REM 检查Release版本是否存在
if not exist "%BUILD_DIR%\QtCDB2.exe" (
    echo [错误] Release版本不存在: %BUILD_DIR%\QtCDB2.exe
    echo 请先编译Release版本
    pause
    exit /b 1
)

REM 清空data目录
if exist "%DATA_DIR%" (
    echo [清理] 清空data目录...
    rmdir /s /q "%DATA_DIR%"
)
mkdir "%DATA_DIR%"
mkdir "%DATA_DIR%\log"

REM 复制可执行文件
echo [复制] 复制可执行文件...
copy "%BUILD_DIR%\QtCDB2.exe" "%DATA_DIR%\"

REM 使用windeployqt收集Qt依赖
echo [收集] 使用windeployqt收集Qt依赖...
if exist "%QT_DIR%\bin\windeployqt.exe" (
    "%QT_DIR%\bin\windeployqt.exe" --release --compiler-runtime --no-translations --no-opengl-sw --no-system-d3d-compiler --no-virtualkeyboard "%DATA_DIR%\QtCDB2.exe"
    if errorlevel 1 (
        echo [警告] windeployqt执行可能有问题，请检查Qt路径
    )
) else (
    echo [警告] 未找到windeployqt.exe，请手动设置Qt路径
    echo 当前Qt路径: %QT_DIR%
)

REM 复制Qwt库
echo [复制] 复制Qwt库...
if exist "%QWT_DIR%\lib\qwt.dll" (
    copy "%QWT_DIR%\lib\qwt.dll" "%DATA_DIR%\"
) else (
    echo [警告] 未找到Qwt库: %QWT_DIR%\lib\qwt.dll
)

REM 复制ADLINK库
echo [复制] 复制ADLINK库...
if exist "%ADLINK_DIR%\lib\WD-Dask64.dll" (
    copy "%ADLINK_DIR%\lib\WD-Dask64.dll" "%DATA_DIR%\"
) else (
    echo [警告] 未找到ADLINK库: %ADLINK_DIR%\lib\WD-Dask64.dll
)

REM 复制Visual C++运行库（如果需要）
echo [检查] 检查Visual C++运行库...
if exist "%QT_DIR%\bin\vcredist_x64.exe" (
    copy "%QT_DIR%\bin\vcredist_x64.exe" "%DATA_DIR%\"
    echo [信息] Visual C++运行库已复制（用户需要手动安装）
)

REM 创建log目录（如果不存在）
if not exist "%DATA_DIR%\log" mkdir "%DATA_DIR%\log"

echo.
echo ========================================
echo 准备完成！
echo 文件位置: %DATA_DIR%
echo ========================================
echo.
echo 下一步：运行 build_installer.bat 创建安装包
echo.
pause

