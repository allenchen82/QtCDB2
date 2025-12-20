#include <QApplication>
//#include <QStyleFactory>
#include <QStringConverter> 
#include "mainwindow.h"
#include "adlinkadc.h"
#if QT_VERSION < QT_VERSION_CHECK(6,0,0)
//#include <QtCore/QTextCodec>
#else
#include <QtCore5Compat/QTextCodec>
#endif
#include <QLocale>
#include <QMetaType>


int main(int argc, char *argv[])
{
   
    QApplication a(argc, argv);
    // 设置默认编码为UTF-8（解决中文乱码问题）
#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    // Qt6: 使用QtCore5Compat模块的QTextCodec
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
#else
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
#endif
    //QLocale::setDefault(QLocale::Chinese);
    QFont font("Microsoft YaHei", 9); 
    a.setFont(font);
    qRegisterMetaType<ShapeMetrics>("ShapeMetrics");

    a.setOrganizationName("UJFI FEI STU");
    a.setOrganizationDomain("www.fei.stuba.sk");
    a.setApplicationName("QtCDB2");
    /*
      a.setStyle(QStyleFactory::create("Fusion"));

        QPalette p;
        p = a.palette();
        p.setColor(QPalette::Window, QColor(53,53,53));
        p.setColor(QPalette::Button, QColor(53,53,53));
        p.setColor(QPalette::Foreground, QColor(53,53,53));
        p.setColor(QPalette::Highlight, QColor(120,142,120));
        p.setColor(QPalette::ButtonText, QColor(255,255,255));
        p.setColor(QPalette::Text, QColor(255,255,255));
        p.setColor(QPalette::WindowText, QColor(255,255,255));
        a.setPalette(p);
 */
    MainWindow w;
    w.readSettings();
    w.show();
    
    return a.exec();
}
