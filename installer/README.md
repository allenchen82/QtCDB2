# QtCDB2 安装包构建说明

## 目录结构

```
installer/
├── config/
│   └── config.xml                 # 安装程序主配置
├── packages/
│   └── com.yourcompany.qtcdb2/
│       ├── meta/
│       │   ├── package.xml        # 包配置
│       │   └── installscript.qs   # 安装脚本
│       └── data/                  # 安装文件（运行prepare_package.bat后生成）
│           ├── QtCDB2.exe
│           ├── *.dll              # Qt和其他依赖库
│           └── log/               # 日志目录
├── output/                        # 输出目录（构建后生成）
│   └── QtCDB2_Setup.exe
├── prepare_package.bat            # 准备安装文件的脚本
├── build_installer.bat            # 构建安装包的脚本
└── README.md                      # 本文件
```

## 构建步骤

### 1. 编译Release版本

首先确保项目已编译为Release版本：

```batch
cd C:\work\proj\NewQTCdb-QT\NewQTCdb-QT
build-msvc.bat release
```

### 2. 准备安装文件

运行 `prepare_package.bat` 脚本，它会：
- 复制Release版本的可执行文件
- 使用windeployqt收集Qt依赖库
- 复制Qwt库（qwt.dll）
- 复制ADLINK库（WD-Dask64.dll）
- 准备所有需要的文件到data目录

```batch
cd C:\work\proj\NewQTCdb-QT\NewQTCdb-QT\installer
prepare_package.bat
```

**注意：** 如果Qt、Qwt或ADLINK的路径不同，请修改`prepare_package.bat`中的路径设置。

### 3. 构建安装包

运行 `build_installer.bat` 脚本创建安装包：

```batch
build_installer.bat
```

安装包将生成在 `output\QtCDB2_Setup.exe`

## 配置说明

### config.xml

主配置文件，定义：
- 应用程序名称和版本
- 安装目录（默认：用户主目录/QtCDB2）
- 开始菜单目录

### package.xml

包配置文件，定义：
- 包显示名称和描述
- 版本号
- 安装脚本

### installscript.qs

安装脚本，可以自定义安装过程：
- 控制安装向导页面
- 创建桌面快捷方式
- 设置环境变量等

## 路径配置

如果您的开发环境路径不同，请修改以下文件中的路径：

### prepare_package.bat
- `QT_DIR`: Qt安装路径（默认：`C:\Qt\6.8.3\msvc2019_64`）
- `QWT_DIR`: Qwt库路径（默认：`C:\qwt-6.3.0`）
- `ADLINK_DIR`: ADLINK库路径（默认：`C:\ADLINK\WD-DASK`）

### build_installer.bat
- `INSTALLER_TOOL`: Qt Installer Framework工具路径（默认：`C:\work\Program\Qt\Tools\QtInstallerFramework\4.10\bin\binarycreator.exe`）

## 测试安装包

1. 在干净的Windows系统（或虚拟机）上测试安装
2. 检查所有功能是否正常
3. 验证依赖库是否正确安装

## 注意事项

1. **Visual C++运行库**: 如果用户系统没有安装VC++运行库，需要手动安装`vcredist_x64.exe`（已包含在安装包中）
2. **ADLINK驱动**: 如果使用ADLINK硬件，用户需要单独安装ADLINK驱动程序
3. **Qt版本**: 确保使用Release模式编译，Debug模式包含调试信息，文件较大

## 更新版本

更新版本时，修改以下文件中的版本号：
- `config/config.xml` 中的 `<Version>` 标签
- `packages/com.yourcompany.qtcdb2/meta/package.xml` 中的 `<Version>` 标签

然后重新运行 `prepare_package.bat` 和 `build_installer.bat`。

