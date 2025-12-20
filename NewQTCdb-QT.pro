TEMPLATE = app
TARGET = QtCDB2


QT += core5compat widgets network svg
CONFIG += debug_and_release c++17
msvc {
    message("Using MSVC compiler")
    COMPILER_TYPE = MSVC
    QMAKE_CXXFLAGS += /Zc:__cplusplus
    QMAKE_CXXFLAGS_RELEASE += /O2 /GL
    QMAKE_LFLAGS_RELEASE += /LTCG /OPT:REF /OPT:ICF
    QMAKE_CXXFLAGS += /wd4996 /wd4819
    QMAKE_CXXFLAGS += /utf-8
} else:mingw {
    message("Using MinGW compiler")
    COMPILER_TYPE = MinGW
    QMAKE_CXXFLAGS_RELEASE += -O2 -Wall -Wextra
    QMAKE_LFLAGS_RELEASE += -s -static-libgcc -static-libstdc++
    # 定义MinGW编译标识
    DEFINES += __MINGW64__
}

# ==================== 架构检测 ====================
contains(QT_ARCH, x86_64)|contains(QMAKE_TARGET.arch, x86_64) {
    message("Building for 64-bit")
    ARCH_SUFFIX = 64
    ARCH_DEFINE = WIN64
    ADLINK_LIB = WD-Dask64
    DEFINES += X64 _WIN64
} else {
    message("Building for 32-bit")
    ARCH_SUFFIX = 32
    ARCH_DEFINE = WIN32
    ADLINK_LIB = WD-Dask
    DEFINES += _WIN32
}

# ==================== 预处理器定义 ====================
DEFINES += \
    _WINDOWS \
    UNICODE \
    _UNICODE \
    _ENABLE_EXTENDED_ALIGNED_STORAGE \
    $$ARCH_DEFINE \
    QWT_DLL \
    APP_REVISION=\\\"\\\" \
    QT_DEPRECATED_WARNINGS  # 提示Qt废弃API（便于迁移Qt6）

# ==================== 包含路径 ====================
INCLUDEPATH += \
    . \
    GeneratedFiles \
    $$PWD/GeneratedFiles/Debug \
    $$PWD/GeneratedFiles/Release
# Qt头文件路径由Qt模块自动添加

# ==================== 第三方库配置（Windows） ====================
win32 {
    QWT_ROOT = C:/qwt-6.3.0
    exists($$QWT_ROOT) {
        INCLUDEPATH += $$QWT_ROOT/include
        LIBS += -L$$QWT_ROOT/lib
        msvc {
            Debug {
                LIBS += -lqwtd
            }
            Release {
                LIBS += -lqwt
            }
        } else:mingw {
            Debug {
                LIBS += -lqwtd
            }
            Release {
                LIBS += -lqwt
            }
            message("Warning: MinGW需使用Qt6编译的Qwt库，否则会链接失败")
        }
    } else {
        warning("Qwt库路径不存在: $$QWT_ROOT，请检查QWT_ROOT配置")
    }

    ADLINK_ROOT = C:/ADLINK/WD-DASK
    exists($$ADLINK_ROOT) {
        INCLUDEPATH += $$ADLINK_ROOT/Include
        LIBS += -L$$ADLINK_ROOT/lib
        # 明确库文件名（避免变量拼接错误）
        msvc {
            LIBS += -l$$ADLINK_LIB  # WD-Dask64.lib / WD-Dask.lib
        } else:mingw {
            warning("ADLINK库仅提供MSVC版本，MinGW构建可能失败")
            LIBS += -l$$ADLINK_LIB
        }
    } else {
        warning("ADLINK库路径不存在: $$ADLINK_ROOT，请检查ADLINK_ROOT配置")
    }
}

!exists($$PWD/bin) {
    QMAKE_POST_LINK += mkdir $$PWD/bin &
}

Debug {
    DESTDIR = $$PWD/bin/Debug-$$COMPILER_TYPE-$$ARCH_SUFFIX
    MOC_DIR = $$PWD/GeneratedFiles/debug-$$COMPILER_TYPE-$$ARCH_SUFFIX
    OBJECTS_DIR = $$PWD/debug-$$COMPILER_TYPE-$$ARCH_SUFFIX
    RCC_DIR = $$PWD/GeneratedFiles
    UI_DIR = $$PWD/GeneratedFiles
    # 调试模式定义
    DEFINES += DEBUG _DEBUG
}

Release {
    DESTDIR = $$PWD/bin/Release-$$COMPILER_TYPE-$$ARCH_SUFFIX
    MOC_DIR = $$PWD/GeneratedFiles/release-$$COMPILER_TYPE-$$ARCH_SUFFIX
    OBJECTS_DIR = $$PWD/release-$$COMPILER_TYPE-$$ARCH_SUFFIX
    RCC_DIR = $$PWD/GeneratedFiles
    UI_DIR = $$PWD/GeneratedFiles
    # 发布模式定义
    DEFINES += NDEBUG
}

# ==================== 源文件/头文件/UI/资源 ====================
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    adlinkadc.cpp \
    cbuffer.cpp \
    histproducer.cpp \
    histogram1d.cpp \
    histogram2d.cpp \
    cdbhistogram2d.cpp \
    chhist2d.cpp \
    hist1dplot.cpp \
    hist1dzoomdialog.cpp \
    hist2dplot.cpp \
    chhist2dplot.cpp \
    adcsetupdialog.cpp \
    calibdialog.cpp \
    temperature.cpp \
    temperaturewidget.cpp \
    roieditor.cpp

HEADERS += \
    mainwindow.h \
    adlinkadc.h \
    cbuffer.h \
    histproducer.h \
    histogram1d.h \
    histogram2d.h \
    cdbhistogram2d.h \
    chhist2d.h \
    hist1dplot.h \
    hist1dzoomdialog.h \
    hist2dplot.h \
    chhist2dplot.h \
    adcsetupdialog.h \
    calibdialog.h \
    temperature.h \
    temperaturewidget.h \
    roieditor.h \
    sotosleep.h

FORMS += \
    mainwindow.ui \
    adcsetupdialog.ui \
    calibdialog.ui

RESOURCES += resources.qrc

# ==================== Windows特有配置 ====================
win32 {
    RC_FILE = QtCDB2.rc
    # 链接Windows系统库
    LIBS += -lshell32
}

# ==================== 构建信息 ====================
message("========================================")
message("Qt Version: 6.8.3")
message("Compiler: $$COMPILER_TYPE")
message("Target Architecture: $$ARCH_SUFFIX-bit")
message("Qwt Library: $$QWT_ROOT/lib (qwt.lib/qwtd.lib)")
message("ADLINK Library: $$ADLINK_ROOT/lib/$$ADLINK_LIB.lib")
message("Output Directory: $$DESTDIR")
message("========================================")
