#ifndef HISTOGRAM2D_H
#define HISTOGRAM2D_H
#include <QVector>
#include <QString>
class Histogram2D
{
public:
    Histogram2D(int size=1025*1025);
    ~Histogram2D();
    bool add(int L, int R);
    void reset();
    long *getValue(int L, int R);
    int getColumns(){return columns;}
    double getResolution(){return resolution;}
    double getShift(){return shift;}
    long getInMax(){return inmax;}
    double getCounts(){return counts;}
    void setResolution(double res){resolution=res;}
    void setShift(double sft){shift=sft;}
    void setName(QString m_name){name=m_name;}
    QString getName(){return name;}
protected:
    long *data;
    double resolution;
    double shift;
    int data_size;
    int columns;
    long inmax;
    double counts;
    QString name;
};

#endif // HISTOGRAM2D_H
