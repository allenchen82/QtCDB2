#ifndef CHHIST2D_H
#define CHHIST2D_H
#include <QDebug>

class chhist2d
{
public:
    chhist2d(int sizeX=1025, int sizeY=1025);
    ~chhist2d();
    bool add(int x, double y);
    void reset();
    void setXResolution(double r){Xresolution=r;}
    void setYResolution(double r){Yresolution=r;}
    void setYoffset(double value){Yoffset=value;}
    double getMax(){return histmax;}
    int getXsize(){return xsize;}
    int getYsize(){return ysize;}
    double getXResolution(){return Xresolution;}
    double getYResolution(){return Yresolution;}
    double getYOffset(){return Yoffset;}

    double *getValue(int x, int y){return &hdata[x+y*xsize];}
private:
    double *hdata;
    int xsize;
    int ysize;
    double histmax;
    double Xresolution;
    double Yresolution;
    double Yoffset;
};

#endif // CHHIST2D_H
