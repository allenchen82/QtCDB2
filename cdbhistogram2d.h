#ifndef CDBHISTOGRAM2D_H
#define CDBHISTOGRAM2D_H
#include "histogram2d.h"

class CDBhistogram2D : public Histogram2D
{
public:
    CDBhistogram2D(int);
    double FWHM();
private:
    double noise;
};

#endif // CDBHISTOGRAM2D_H
