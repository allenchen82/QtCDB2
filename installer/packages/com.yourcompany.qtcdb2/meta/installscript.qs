function Component()
{
    // 默认安装所有组件
    component.addOperation("Extract", "@TargetDir@/", "@INSTALLER_OPERATION@");
    
    // 创建开始菜单快捷方式
    if (installer.isInstaller()) {
        component.addOperation("CreateShortcut", 
            "@TargetDir@/QtCDB2.exe",
            "@StartMenuDir@/QtCDB2.lnk",
            "workingDirectory=@TargetDir@",
            "iconPath=@TargetDir@/QtCDB2.exe",
            "description=QtCDB2 Data Acquisition Application");
    }
}

function Controller()
{
    installer.setDefaultPageVisible(QInstaller.Introduction, true);
    installer.setDefaultPageVisible(QInstaller.TargetDirectory, true);
    installer.setDefaultPageVisible(QInstaller.ComponentSelection, false);
    installer.setDefaultPageVisible(QInstaller.StartMenuSelection, true);
    installer.setDefaultPageVisible(QInstaller.PerformInstallation, true);
    installer.setDefaultPageVisible(QInstaller.LicenseCheck, false);
    installer.setDefaultPageVisible(QInstaller.ReadyForInstallation, true);
    installer.setDefaultPageVisible(QInstaller.Finished, true);
}

Controller.prototype.IntroductionPageCallback = function()
{
    var widget = gui.currentPageWidget();
    if (widget != null) {
        widget.MessageLabel.setText("欢迎安装 QtCDB2 数据采集应用程序。\n\n" +
            "此安装程序将安装 QtCDB2 及其所有必需的组件。\n\n" +
            "点击 '下一步' 继续安装。");
    }
}

Controller.prototype.FinishedPageCallback = function()
{
    var widget = gui.currentPageWidget();
    if (widget != null && installer.isInstaller()) {
        // 设置启动程序复选框
        widget.LaunchQtCDB2CheckBox.checked = false; // 默认不自动启动
    }
}

