#ifndef HISTOGRAM1D_H
#define HISTOGRAM1D_H
#include <QObject>
#include <QVector>
#include <QMutex>
#include <QSettings>
#include <QString>

class Histogram1d : public QObject
{
    Q_OBJECT
public:
    explicit Histogram1d(QObject *parent = 0);
    ~Histogram1d();
    QVector<double> *getData();
    double getB_k(){return b_k;}
    double getB_q(){return b_q;}
    double getN(){return N;}
signals:
    void isFull();
    void calib1(double k,double q);
    void logMessage(const QString& message);
public slots:
    int addValue(double value);
    bool init(int vsize, double vmin, double vmax, double vNmax, int viD);
    void loadSettings();
    void calibrate();
    void reset();
private:

    QVector<double> data;
    QVector<double> buf0;
    QVector<double> buf1;
    QVector<double> *actBuf;
    int size;
    double min;
    double max;
    double width;
    bool InitOk;
    double N;
    double Nmax;
    QMutex mutex;
    QSettings settings;
    int iD;
    double Peak1E;
    double Peak2E;
    double Peak1Ch;
    double Peak2Ch;

    double Peak1FWHM;
    double Peak2FWHM;

    int Peak1LLD;
    int Peak1ULD;
    int Peak2LLD;
    int Peak2ULD;
    double b_k,b_q; //calibration input value to bin
    double c_k,c_q; //calibratrion y=kx+q; bin to kV
    double v_k,v_q; //calibration input value to kV
    void parabola(int from,int to,double &a,double &b,double &c);
    int actBufiD;


};

#endif // HISTOGRAM1D_H
