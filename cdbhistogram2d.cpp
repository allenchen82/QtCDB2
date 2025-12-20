#include "cdbhistogram2d.h"
#include <QDebug>
#include <QTransform>
#include <math.h>

CDBhistogram2D::CDBhistogram2D(int)
{
    noise=100;
}
/*
double CDBhistogram2D::FWHMold()
{
    int start=0;
    double A,B,C; //y=Ax^2+Bx+C
    double sum1X2=0, sum2X2=0,sumX1X2=0,sumX1Y=0,sumX2Y=0,prX1=0,prX2=0,prY=0;
    noise=inmax/4;

    for(int iX=0;iX<columns/2;iX++)
    {
       if(data[iX+iX*columns]<noise)start++;
    }
qDebug()<<"start="<<start;
    if(start>(columns/2-3))return 0;

    int iN=columns-2*start;
    for(int iX=start;iX<(columns-start);iX++)
    {prX1+=iX;
        prX2+=(iX*iX);
        prY+=log(data[iX+iX*columns]+1.0);
    }
    prX1=prX1/iN;
    prX2=prX2/iN;
    prY=prY/iN;
    for(int iX=start;iX<(columns-start);iX++)
    {
        sum1X2+=((iX-prX1)*(iX-prX1));
        sum2X2+=((iX*iX-prX2)*(iX*iX-prX2));
        sumX1X2+=((iX-prX1)*(iX*iX-prX2));
        sumX1Y+=((iX-prX1)*(log(data[iX+iX*columns]+1.0)-prY));
        sumX2Y+=((iX*iX-prX2)*(log(data[iX+iX*columns]+1.0)-prY));
    }
    B=((sumX1Y*sum2X2-(sumX2Y*sumX1X2))/(sum1X2*sum2X2-(sumX1X2*sumX1X2)));
    A=(sumX2Y*sum1X2-(sumX1Y*sumX1X2))/(sum1X2*sum2X2-(sumX1X2*sumX1X2));
    C=prY-B*prX1-A*prX2;
    qDebug()<<"A B C"<<A<<B<<C;
    double FWHM=sqrt(-4.0*log(2.0)/A);
    qDebug()<<"FWHM"<<FWHM;
    return (FWHM);//wikipedia Gauss FWHM=2*sqrt(2*ln2)*sigma, sigma=sqrt(-1/(2*A))
}
*/
double CDBhistogram2D::FWHM()
{
    int start=0;
    double A,B,C; //y=A+Bx+Cx^2
    double sX=0,sX2=0,sX3=0,sX4=0,sLnY=0,sXLnY=0,sX2LnY=0;
    noise=inmax/4;

    for(int iX=0;iX<columns/2;iX++)
    {
       if(data[iX+iX*columns]<noise)start++;
    }
qDebug()<<"start="<<start;
    if(start>(columns/2-3))return 0;

    int iN=columns-2*start;
    for(int i=start;i<(columns-start);i++)
    {
        double lnY;
        if(data[i+i*columns]>0)lnY=log(1.0*data[i+i*columns]);
        else lnY=0;
        sX+=i;
        sX2+=((double)i*i);
        sX3+=((double)i*i*i);
        sX4+=((double)i*i*i*i);
        sLnY+=(lnY);
        sXLnY+=(1.0*i*lnY);
        sX2LnY+=(1.0*i*i*lnY);
    }
    QTransform t(iN,sX,sX2,sX,sX2,sX3,sX2,sX3,sX4);
    QTransform b=t.inverted();
    A=b.m11()*sLnY+b.m12()*sXLnY+b.m13()*sX2LnY;
    B=b.m21()*sLnY+b.m22()*sXLnY+b.m23()*sX2LnY;
    C=b.m31()*sLnY+b.m32()*sXLnY+b.m33()*sX2LnY;
   // qDebug()<<"A B C"<<A<<B<<C;
    double FWHM=sqrt(-4.0*log(2.0)/C);
   // qDebug()<<"FWHM"<<FWHM;
    return (FWHM);//wikipedia Gauss FWHM=2*sqrt(2*ln2)*sigma, sigma=sqrt(-1/(2*C))
}
