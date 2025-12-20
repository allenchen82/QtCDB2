# QtCDB2 安装包快速开始指南

## 快速构建安装包

### 方法一：一键构建（推荐）

运行 `create_installer.bat`，它会自动完成所有步骤：

```batch
cd C:\work\proj\NewQTCdb-QT\NewQTCdb-QT\installer
create_installer.bat
```

如果Release版本不存在，脚本会提示是否现在编译。

### 方法二：分步构建

#### 步骤1：准备安装文件

```batch
prepare_package.bat
```

此脚本会：
- 复制可执行文件
- 收集Qt依赖库
- 复制Qwt和ADLINK库
- 准备所有文件到 `packages/com.yourcompany.qtcdb2/data/` 目录

#### 步骤2：构建安装包

```batch
build_installer.bat
```

安装包将生成在 `output\QtCDB2_Setup.exe`

## 自定义路径

如果您的开发环境路径不同，请编辑 `prepare_package.bat` 并修改以下变量：

```batch
set QT_DIR=C:\Qt\6.8.3\msvc2019_64       # Qt安装路径
set QWT_DIR=C:\qwt-6.3.0                  # Qwt库路径
set ADLINK_DIR=C:\ADLINK\WD-DASK          # ADLINK库路径
```

## 配置文件说明

### config.xml
- `<Name>`: 应用程序名称
- `<Version>`: 版本号
- `<TargetDir>`: 默认安装目录（`@HomeDir@/QtCDB2` 表示用户主目录）
- `<StartMenuDir>`: 开始菜单目录名称

### package.xml
- `<DisplayName>`: 包显示名称
- `<Description>`: 包描述（显示在安装向导中）
- `<Version>`: 包版本号（应与config.xml中的版本号一致）

### installscript.qs
- 自定义安装过程的脚本
- 可以控制安装向导页面
- 创建快捷方式等

## 常见问题

### 1. windeployqt找不到Qt库
**解决方法**: 检查 `prepare_package.bat` 中的 `QT_DIR` 路径是否正确

### 2. 找不到Qwt或ADLINK库
**解决方法**: 
- 检查库文件是否存在
- 修改 `prepare_package.bat` 中的相应路径
- 如果库不在标准位置，手动复制到 `data` 目录

### 3. 安装包构建失败
**解决方法**:
- 检查Qt Installer Framework路径是否正确（在 `build_installer.bat` 中）
- 确保所有必需的文件都在 `data` 目录中
- 检查配置文件XML语法是否正确

### 4. 安装后程序无法运行
**解决方法**:
- 检查是否缺少Visual C++运行库（需要手动安装vcredist_x64.exe）
- 检查是否缺少ADLINK驱动程序（如果使用ADLINK硬件）
- 检查所有DLL文件是否正确复制

## 测试建议

1. **在开发机器上测试**: 安装并运行，确保所有功能正常
2. **在干净系统上测试**: 在没有安装Qt的Windows系统（或虚拟机）上测试
3. **检查依赖**: 使用Dependency Walker或类似工具检查DLL依赖关系

## 输出文件

构建成功后，安装包位于：
```
installer\output\QtCDB2_Setup.exe
```

可以分发给最终用户进行安装。

