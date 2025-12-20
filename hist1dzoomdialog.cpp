#include "hist1dzoomdialog.h"
#include <QResizeEvent>
#include <QApplication>
#include "mainwindow.h"

Hist1dZoomDialog::Hist1dZoomDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("图形放大显示"));
    resize(1000, 700);  // 设置对话框大小
    
    m_layout = new QVBoxLayout(this);
    m_plot = new Hist1dplot(this);

    m_plot->setId(10);
    
    // 连接 logMessage 信号到 MainWindow（如果 parent 是 MainWindow）
    MainWindow *mainWin = qobject_cast<MainWindow*>(parent);
    if (mainWin) {
        connect(m_plot, SIGNAL(logMessage(QString)), mainWin, SLOT(addLog(QString)));
    }
    
    m_layout->addWidget(m_plot);
    m_layout->setContentsMargins(5, 5, 5, 5);
    
    setLayout(m_layout);
}

Hist1dZoomDialog::~Hist1dZoomDialog()
{
}

void Hist1dZoomDialog::setData(QVector<double>* data)
{
    if (m_plot && data) {
        m_plot->showData(data);
        if (isVisible()) {
            // 强制处理所有待处理的事件，确保图形立即更新
            QApplication::processEvents();
        }
    }
}

void Hist1dZoomDialog::setTitle(const QString& title)
{
    m_title = title;
    setWindowTitle(title);
    if (m_plot) {
        m_plot->setName(title);
    }
}

