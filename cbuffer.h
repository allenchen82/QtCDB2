#ifndef CBUFFER_H
#define CBUFFER_H

#include <QObject>
#include <QVector>
#include <QSettings>
struct Energy{
    double L;
    double R;
};

class cbuffer : public QObject
{
    Q_OBJECT
public:
    explicit cbuffer(QObject *parent = 0);
    int getsize(){return bufsize;}
signals:
    void sendData(QVector <Energy> data, Energy min, Energy max);
    void cap(int perc);
    void switchbuffers();
    void logMessage(QString message);
public slots:
    void insertE(double l, double r);
    void clear();
    void switchThem();
private:
    QVector <Energy> evector1;
    QVector <Energy> evector2;
    int currvector;
    int bufsize;
    int currindex;
    Energy max;
    Energy min;
    QSettings settings;
    bool switchIt;
};

#endif // CBUFFER_H
