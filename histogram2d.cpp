#include "histogram2d.h"
#include <qmath.h>
#include <QDebug>
#include <cstring>  // 用于 memset
Histogram2D::Histogram2D(int size)
{
    data_size=size;
    columns=qSqrt(size);
    data=new long[size];
    // 初始化数据数组为0，避免未初始化内存导致的问题
    memset(data, 0, size * sizeof(long));
    inmax=0;
    counts=0;
    // 初始化坐标参数，避免未初始化导致坐标计算错误
    resolution = 1.0;  // 默认值：1 keV/bin
    shift = 0.0;       // 默认值：从 0 keV 开始
}

Histogram2D::~Histogram2D()
{
    delete []data;
}

bool Histogram2D::add(int L, int R)
{//qDebug()<<"H2D L,R="<<L<<R;
    if((L<columns)&&(R<columns)&&(L>=0)&&(R>=0))
    {
        int index = L + R * columns;
        // 边界检查，防止数组越界
        if(index < 0 || index >= data_size) {
            return false;
        }
        // 递增数据值
        data[index]++;
        // 更新最大值：确保 inmax 至少为1（如果有数据被添加）
        // 修复：使用 >= 而不是 >，确保第一次添加数据时 inmax 能正确更新
        if(data[index] >= inmax) {
            inmax = data[index];
        }
        counts++;
        return true;
    }else return false;
}

void Histogram2D::reset()
{
    for(long i=0;i<data_size;i++)
        data[i]=0;
    inmax=0;
    counts=0;
}

long *Histogram2D::getValue(int L, int R)
{
    // 添加边界检查，防止访问越界内存导致程序崩溃
    if(L < 0 || R < 0 || L >= columns || R >= columns) {
        static long zero = 0;  // 返回静态的0值，避免返回nullptr
        return &zero;
    }
    int index = L + R * columns;
    if(index < 0 || index >= data_size) {
        static long zero = 0;
        return &zero;
    }
    return &data[index];
}
