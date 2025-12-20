#include "temperature.h"
#include <QDebug>

#ifdef _WIN32

//#define _DRSTEMP
#define _Speedfan
 #ifdef _Speedfan
#include <stdio.h>
#include <Windows.h>

// code from: http://allthingsgeek.wordpress.com/2008/07/30/accessing-speedfan-data-from-c/

// pragma pack is included here because the struct is a pascal Packed Record,
// meaning that fields aren't aligned on a 4-byte boundary. 4 bytes fit 2
// 2-byte records.
#pragma pack(1)

// This is the struct we're using to access the shared memory.
struct SFMemory {
    WORD version;
    WORD flags;
    int MemSize;
    int handle;
    WORD NumTemps;
    WORD NumFans;
    WORD NumVolts;
    signed int temps[32];
    signed int fans[32];
    signed int volts[32];
};
 #endif

 #ifdef _DRSTEMP
#include "drs/DRS.h"
#include "strlcpy.h"
 #endif
#endif













temperature::temperature()
{





}








double temperature::getTemp(int n)
{
   #ifdef _WIN32
   #ifdef _Speedfan

    LPCWSTR filename = TEXT("SFSharedMemory_ALM");
    LPCWSTR mapname  = TEXT("SFSharedMemory_ALM");
    double temp[32];
    UINT nSize = sizeof(SFMemory);
    HANDLE file = (HANDLE)CreateFile(filename,GENERIC_READ | GENERIC_WRITE, 0,
            NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        // Create file mapping
        HANDLE filemap = (HANDLE)CreateFileMapping(file,NULL,PAGE_READWRITE,0,nSize,mapname);
        // Get pointer
        SFMemory* sfmemory = (SFMemory*)MapViewOfFile(filemap, FILE_MAP_READ, 0, 0, nSize);

        if (sfmemory) {

            for (int n = 0; n < 7; n++) {
                temp[n] = (sfmemory->temps[n]/100);
              //  qDebug()<<"Temp"<<n<<"="<<temp[n];
            }


        } else {
            printf("Failed to open shared memory.");
        }
        CloseHandle(filemap);
        CloseHandle(file);


        if(temp[0]==0 && temp[1]==0 && temp[2]==0 && temp[3]==0 && temp[4]==0 && temp[5]==0 && temp[6]==0){printf("SpeedFan doesnt run");return -1;}
        if((n>7)||(n<0))return -1;
        else return temp[n];
  #endif
  #ifdef _DRSTEMP
        DRS *drs;
        DRSBoard *b;
        drs=new DRS();
        int nBoards = drs->GetNumberOfBoards();
        if (nBoards == 0) {
              qDebug()<<"No DRS4 evaluation board found\n";
              return -1;
           }else{
        b=drs->GetBoard(0);
        qDebug()<<"Found DRS4 evaluation board, serial, firmware revision"<<b->GetBoardSerialNumber()<<b->GetFirmwareVersion();

        return b->GetTemperature();
        }
        delete drs;

  #endif
#else
    return 0; // ToDo lmsensors for linux
#endif
}
