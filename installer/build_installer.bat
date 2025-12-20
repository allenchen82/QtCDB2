@echo off
setlocal enabledelayedexpansion

echo ========================================
echo QtCDB2 安装包构建脚本
echo ========================================

REM 设置路径
set PROJECT_DIR=%~dp0..
set INSTALLER_DIR=%PROJECT_DIR%\installer
set INSTALLER_TOOL=C:\work\Program\Qt\Tools\QtInstallerFramework\4.10\bin\binarycreator.exe
set REPOGEN=C:\work\Program\Qt\Tools\QtInstallerFramework\4.10\bin\repogen.exe
set OUTPUT_DIR=%INSTALLER_DIR%\output
set OUTPUT_FILE=%OUTPUT_DIR%\QtCDB2_Setup.exe

REM 检查安装工具是否存在
if not exist "%INSTALLER_TOOL%" (
    echo [错误] 未找到Qt Installer Framework工具: %INSTALLER_TOOL%
    echo 请检查安装路径
    pause
    exit /b 1
)

REM 检查data目录是否有文件
set DATA_DIR=%INSTALLER_DIR%\packages\com.yourcompany.qtcdb2\data
if not exist "%DATA_DIR%\QtCDB2.exe" (
    echo [错误] 未找到可执行文件: %DATA_DIR%\QtCDB2.exe
    echo 请先运行 prepare_package.bat 准备文件
    pause
    exit /b 1
)

REM 创建输出目录
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"

REM 构建安装包
echo [构建] 正在构建安装包...
echo 配置目录: %INSTALLER_DIR%\config
echo 包目录: %INSTALLER_DIR%\packages
echo 输出文件: %OUTPUT_FILE%
echo.

"%INSTALLER_TOOL%" ^
    -c "%INSTALLER_DIR%\config\config.xml" ^
    -p "%INSTALLER_DIR%\packages" ^
    "%OUTPUT_FILE%"

if errorlevel 1 (
    echo [错误] 安装包构建失败！
    pause
    exit /b 1
)

echo.
echo ========================================
echo 安装包构建成功！
echo ========================================
echo 安装包位置: %OUTPUT_FILE%
echo.
echo 文件大小:
for %%F in ("%OUTPUT_FILE%") do echo   %%~zF 字节
echo.
pause

