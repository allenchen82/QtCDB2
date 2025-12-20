#include "chhist2d.h"
#include <QDebug>

chhist2d::chhist2d(int sizeX, int sizeY)
{
    xsize=sizeX;
    ysize=sizeY;
    int size=xsize*ysize;
    hdata= new double[size];

    this->reset();
    histmax=0;
    Xresolution=1;
    Yresolution=1;
    Yoffset=0;
}

chhist2d::~chhist2d()
{
    delete [] hdata;
}

bool chhist2d::add(int x, double v)
{

    int y=(v-Yoffset)/Yresolution;
    if((x>=0)&&(y>=0)&&(x<xsize)&&(y<ysize)){
        hdata[x+y*xsize]++;
        if(hdata[x+y*xsize]>histmax)histmax=hdata[x+y*xsize];
        return true;
    }
    return false;
}


void chhist2d::reset()
{

    for(int i=0;i<xsize;i++)
        for(int j=0;j<ysize;j++)
        {
            hdata[j+i*ysize]=0;
        }
    histmax=0;
}
