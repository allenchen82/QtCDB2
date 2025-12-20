
#include <QDebug>
#include "cbuffer.h"

cbuffer::cbuffer(QObject *parent) :
    QObject(parent)
{
    bufsize=settings.value("BuffSize",1000000).toInt();
    currindex=0;
    currvector=0;
    max.L=0;
    max.R=0;
    min.L=1E9;
    min.R=1E9;
    switchIt=false;
    emit logMessage(QString("[cbuffer] Constructor: initialized with buffer size=%1").arg(bufsize));
}

void cbuffer::insertE(double l, double r)
{
  Energy E;
  E.L=l;
  if(E.L<min.L)min.L=E.L;
  if(E.L>max.L)max.L=E.L;
  E.R=r;
  if(E.R<min.R)min.R=E.R;
  if(E.R>max.R)max.R=E.R;

  if(currvector==0)evector1+=E;
  else evector2+=E;
  currindex++;
  
  // 每10000条记录一次日志（避免日志过多）
  if(currindex % 10000 == 0) {
      emit logMessage(QString("[cbuffer] insertE: accumulated %1 events in buffer %2, current range: L=[%3, %4], R=[%5, %6]")
          .arg(currindex)
          .arg(currvector+1)
          .arg(min.L, 0, 'f', 2)
          .arg(max.L, 0, 'f', 2)
          .arg(min.R, 0, 'f', 2)
          .arg(max.R, 0, 'f', 2));
  }
  
  if((100*currindex)%(bufsize)==0)emit cap((100*currindex)/bufsize);
  const int TRIGGER_INTERVAL = 10000;
  bool shouldTrigger = false;
  bool isPeriodicTrigger = false;  // 标记是否为定期触发
  
  if (switchIt || currindex > bufsize) {
      shouldTrigger = true;
      isPeriodicTrigger = false;
  } else if (currindex >= TRIGGER_INTERVAL && currindex % TRIGGER_INTERVAL == 0) {
      shouldTrigger = true;
      isPeriodicTrigger = true;
      emit logMessage(QString("[cbuffer] TRIGGER: Periodic update at %1 events (every %2 events), triggering 2D plot")
          .arg(currindex)
          .arg(TRIGGER_INTERVAL));
  }
  
  if (shouldTrigger) {
      int dataSize = (currvector==0) ? evector1.size() : evector2.size();
      QString triggerType = isPeriodicTrigger ? "PERIODIC" : "FULL";
      emit logMessage(QString("[cbuffer] ===== TRIGGER POINT: Buffer %1 triggering 2D plot (%2) ===== currindex=%3 (bufsize=%4, interval=%5), dataSize=%6, sending data to histproducer...")
          .arg(currvector+1)
          .arg(triggerType)
          .arg(currindex)
          .arg(bufsize)
          .arg(TRIGGER_INTERVAL)
          .arg(dataSize));
      qDebug()<<"Buffer"<<currvector+1<<"triggering 2D plot"<<triggerType;
      
      if(currvector==0){
          currvector=1;
          evector2.clear(); 
          emit logMessage(QString("[cbuffer] TRIGGER POINT 1.1: Emitting sendData signal (buffer 1): size=%1, Min(L=%2, R=%3), Max(L=%4, R=%5)")
              .arg(evector1.size())
              .arg(min.L, 0, 'f', 2)
              .arg(min.R, 0, 'f', 2)
              .arg(max.L, 0, 'f', 2)
              .arg(max.R, 0, 'f', 2));
          emit sendData( evector1, min,max);
          emit logMessage(QString("[cbuffer] TRIGGER POINT 1.2: sendData signal emitted successfully (buffer 1)"));
          
          // 如果是定期触发，重置min/max但保持currindex继续累积；如果是缓冲区满，完全重置
          if (isPeriodicTrigger && currindex <= bufsize) {
              // 定期触发：保留currindex继续累积，只重置min/max用于下次统计
              max.L=0;
              max.R=0;
              min.L=1E9;
              min.R=1E9;
          } else {
              // 缓冲区满或强制切换：完全重置
              currindex=0;
              max.L=0;
              max.R=0;
              min.L=1E9;
              min.R=1E9;
          }
      }
      else {
          currvector=0;
          evector1.clear(); 
          emit logMessage(QString("[cbuffer] TRIGGER POINT 1.1: Emitting sendData signal (buffer 2): size=%1, Min(L=%2, R=%3), Max(L=%4, R=%5)")
              .arg(evector2.size())
              .arg(min.L, 0, 'f', 2)
              .arg(min.R, 0, 'f', 2)
              .arg(max.L, 0, 'f', 2)
              .arg(max.R, 0, 'f', 2));
          emit sendData( evector2, min,max);
          emit logMessage(QString("[cbuffer] TRIGGER POINT 1.2: sendData signal emitted successfully (buffer 2)"));
          
          // 如果是定期触发，重置min/max但保持currindex继续累积；如果是缓冲区满，完全重置
          if (isPeriodicTrigger && currindex <= bufsize) {
              // 定期触发：保留currindex继续累积，只重置min/max用于下次统计
              max.L=0;
              max.R=0;
              min.L=1E9;
              min.R=1E9;
          } else {
              // 缓冲区满或强制切换：完全重置
              currindex=0;
              max.L=0;
              max.R=0;
              min.L=1E9;
              min.R=1E9;
          }
      }
      switchIt=false;
      emit switchbuffers();
      emit logMessage(QString("[cbuffer] TRIGGER POINT 1.3: Buffer switch completed (%1), ready for next batch")
          .arg(isPeriodicTrigger ? "periodic trigger, currindex preserved" : "full buffer, currindex reset"));
  }
}

void cbuffer::clear()
{
    if(currvector==0){currvector=1;evector2.clear();}
    else {currvector=0;evector1.clear();}
    currindex=0;
    emit cap(0);
}

void cbuffer::switchThem()
{
    switchIt=true;
}
