@echo off
setlocal enabledelayedexpansion

echo ========================================
echo QtCDB2 完整安装包构建流程
echo ========================================
echo.

REM 设置路径
set PROJECT_DIR=%~dp0..
set INSTALLER_DIR=%~dp0

REM 步骤1: 检查Release版本
echo [步骤 1/3] 检查Release版本...
set BUILD_DIR=%PROJECT_DIR%\bin\Release-MSVC-64
if not exist "%BUILD_DIR%\QtCDB2.exe" (
    echo [错误] Release版本不存在: %BUILD_DIR%\QtCDB2.exe
    echo.
    echo 是否现在编译Release版本? (Y/N)
    set /p BUILD_NOW=
    if /i "!BUILD_NOW!"=="Y" (
        echo [编译] 正在编译Release版本...
        cd /d "%PROJECT_DIR%"
        call build-msvc.bat release
        if errorlevel 1 (
            echo [错误] 编译失败！
            pause
            exit /b 1
        )
        cd /d "%INSTALLER_DIR%"
    ) else (
        echo [取消] 请先编译Release版本，然后重新运行此脚本
        pause
        exit /b 1
    )
) else (
    echo [OK] Release版本已存在
)

echo.

REM 步骤2: 准备安装文件
echo [步骤 2/3] 准备安装文件...
call "%INSTALLER_DIR%prepare_package.bat"
if errorlevel 1 (
    echo [错误] 准备文件失败！
    pause
    exit /b 1
)

echo.

REM 步骤3: 构建安装包
echo [步骤 3/3] 构建安装包...
call "%INSTALLER_DIR%build_installer.bat"
if errorlevel 1 (
    echo [错误] 构建安装包失败！
    pause
    exit /b 1
)

echo.
echo ========================================
echo 所有步骤完成！
echo ========================================
echo 安装包位置: %INSTALLER_DIR%output\QtCDB2_Setup.exe
echo.
pause

