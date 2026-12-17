#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox.h>
#include "windows.h"
#include "TCHAR.h"
#include "pdh.h"
#include "psapi.h"
#include <cmath>

#include "performance_counter.h"
//for system time
#include <time.h>
#include <QDateTime>


/////////////////////////////////////////////////////////////////////////////////////////


//Cpu usage için gerekli olan tanımlar




/////////////////////////////////////////////////////////////////////////////////////////
// gönderilecek verilerin global tanımı
float getMemUsage()
{
    float percentageMem;
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    //DWORDLONG totalVirtualMem = memInfo.ullTotalPageFile;
    double totalPhysMem = memInfo.ullTotalPhys;
    double physMemUsed = memInfo.ullTotalPhys - memInfo.ullAvailPhys; //DWORDLONG olarak geliyordu, yüzdeye çevirebilmek için double yapıp bölmem gerekti.
    // physMemUsed = physMemUsed / 1000000000.0 ;
    // totalPhysMem = totalPhysMem / 1000000000.0 ;
    physMemUsed = physMemUsed / (1024*1024*1024) ;
    totalPhysMem = totalPhysMem / (1024*1024*1024) ;
    // qDebug() << "Memory Using: " << physMemUsed <<"GB";
    return percentageMem = 100 * physMemUsed / totalPhysMem;
}



// alınacak verilerin global tanımı
float readMemUsage;
float readCpuUsage;
float temp;




QFile logFile("performanceLog.txt");


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , _serialPort1(nullptr)
    , _serialPort2(nullptr)
    , _serialPort3(nullptr)
    , _serialPort4(nullptr)
{
    ui->setupUi(this);

    ui->memGraph->setEnabled(false);

    ui->cpuAvrSdPlot->hide();
    ui->cpuPlot->hide();

    ui->memoryAvrSdPlot->hide();
    ui->memPlot->hide();

    ui->tempAvrSdPlot->hide();
    ui->tempPlot->hide();

    ui->label_2->hide();
    ui->showCpuTime->hide();
    ui->label_13->hide();
    ui->cpuLimit->hide();
    ui->btnGetCpuLimit->hide();
    ui->label_14->hide();
    ui->showSimulationTime->hide();
    ui->label_15->hide();
    ui->startTime->hide();

    ui->unusedFrame->hide();

    ui->label_25->hide();
    ui->label_26->hide();
    ui->label_27->hide();
    ui->label_28->hide();
    ui->label_29->hide();
    ui->label_30->hide();

    loadPorts(); //constructor olarak yaptık
    init();      //cpu process hesaplama için gerekli olan başlatıcı fonksiyon


    if(logFile.open(QIODevice::Append) | QIODevice::ReadWrite)
    {
        QTextStream stream(&logFile);
        stream << "CPU Time" << "                " << "Cpu Temperature (C)" <<  "         " << "Memory Usage" << "        " << "Cpu Usage"<< "        "<< "Limit Cpu Usage" << "        " << "averageCpu" <<"        " << "standartDdevCpu" <<"        " << "averageMemory" <<"        " << "standartDdevMemory"  <<"        "<< "averageTemperature" <<"        " << "standartDevTemperature"  << "\n";
    }

}


MainWindow::~MainWindow()
{
    delete ui;


    if(_serialPort1 != nullptr)
    {
        _serialPort1 -> close();
        delete _serialPort1;
    }

    if(_serialPort2 != nullptr)
    {
        _serialPort2 -> close();
        delete _serialPort2;
    }

    if(_serialPort3 != nullptr)
    {
        _serialPort3 -> close();
        delete _serialPort3;
    }

    if(_serialPort4 != nullptr)
    {
        _serialPort4 -> close();
        delete _serialPort4;
    }
}


QString portArray[10];

void MainWindow::loadPorts()
{
    ui->portList->clear();

    int i=0;
    foreach(auto &port, QSerialPortInfo::availablePorts())
    {
        ui->portList->addItem(port.portName());
        portArray[i]=port.portName();
        //qDebug()<<portArray[i];
        i++;
    }



    if(portArray[0] == "" )
    {


        ui->label_17->show();
        ui->label_24->show();
        readMemUsage=0;
        temp=0;
    }
    else
    {
        ui->label_24->hide();
        ui->label_17->hide();
    }


    if(portArray[2] == "")
    {   ui->label_16->show();
        readCpuUsage = 0;
    }
    else
    {
        ui->label_16->hide();

    }




}


void MainWindow::showCpuTime()
{
    QDateTime now = QDateTime::currentDateTime();
    ui->showCpuTime->setStyleSheet("font: 12pt;");
    ui->showCpuTime->setText(now.toString("yyyy-MM-dd  HH:mm:ss"));
    ui->showCpuTime->update();
}


void MainWindow::showSimulationTime()
{
    ui->showSimulationTime->setStyleSheet("font: 12pt;");
    if(!timerSim.isValid())
        timerSim.start();
    QString formattedTime = QTime::fromMSecsSinceStartOfDay(timerSim.elapsed()).toString("hh:mm:ss");
    ui->showSimulationTime->setText(formattedTime);
    ui->showSimulationTime->update();
}

void MainWindow::showStartTime()
{
    QDateTime now = QDateTime::currentDateTime();
    ui->startTime->setStyleSheet("font: 12pt;");
    ui->startTime->setText(now.toString("yyyy-MM-dd  HH:mm:ss"));
    ui->startTime->update();
}



void MainWindow::showMemUsage()
{
    ui->showMemUsage->setStyleSheet("QLabel {background-color : white; color : blue; }");
    ui->showMemUsage->setText(QString::number(readMemUsage));
    ui->showMemUsage->update();

}


void MainWindow::showCpuUsage()
{

    ui->showCpuUsage->setStyleSheet("QLabel {background-color : white; color : blue; }");
    ui->showCpuUsage->setText(QString::number(readCpuUsage));
    ui->showCpuUsage->update();

}

void MainWindow::showTemperature()
{

    ui->showTemp->setStyleSheet("QLabel {background-color : white; color : blue; }");
    ui->showTemp->setText(QString::number(temp));
    ui->showTemp->update();

}







int arraySize;
double memArray[6000];
double cpuArray[6000];
double tempArray[6000];
double limit=100;
void MainWindow::updateMemoryDiagram()
{

    //searching for available ports on regular basis
    loadPorts();

    //CPU Usage Update
    showCpuUsage();

    //CPU Time Update
    showCpuTime();
    showSimulationTime();

    //Memory Usage Update
    showMemUsage();

    //temperature update
    showTemperature();

    ////
    ui->memGraph->setEnabled(false);
    ////

    //CPU Limit Check

    if(ui->checkBox->isChecked())
    {

        ui->btnGetCpuLimit->setEnabled(true);
        ui->cpuAvrSdPlot->show();
        ui->memoryAvrSdPlot->show();
        ui->tempAvrSdPlot->show();
        if(readCpuUsage>limit)
        {
            startAvrSdPlot();
        }
    }else
    {
        ui->btnGetCpuLimit->setEnabled(false);
    }

    //DATA SENDER BLOCK
    if(_serialPort1->isOpen())
    {

    //MEMORY USAGE
    QString percentageMemStr = QString::number(getMemUsage());
     _serialPort1->write(percentageMemStr.toUtf8());


    }



    //MEMORY ARRAY OPERASYONLARI
    ///////////////////////////////
    arraySize = time;
    memArray[arraySize] = readMemUsage;
    //qDebug() <<memArray[arraySize];
    ///////////////////////////////
    time += 1;





    //memory plot
    double graphMem = readMemUsage;
    ui->memPlot->graph(0)->addData(time, graphMem);
    if(time > 30)
    {
        ui->memPlot->xAxis->setRange(0,time+10);
    }


    ui->memPlot->replot();



}



double biggest=0; //cpu grafiğindeki limiti ayarlamak için

void MainWindow::updateCpuDiagram()
{

    //searching for available ports on regular basis
    //loadPorts();

    //DATA SENDER BLOCK
    if(_serialPort3->isOpen())
    {
        //CPU USAGE
        QString percentageCpuStr = QString::number(getCurrentValue());
        _serialPort3->write(percentageCpuStr.toUtf8());

    }



   // time += 1;

    cpuArray[arraySize] = readCpuUsage;
    //qDebug() <<cpuArray[arraySize];

    //cpu plot
    double graphCpu = readCpuUsage;

    if(readCpuUsage > biggest){
        biggest = readCpuUsage;
    }



    ui->cpuPlot->graph(0)->addData(time, graphCpu);
    if(time > 30)
    {
        ui->cpuPlot->xAxis->setRange(0,time+10);
        ui->cpuPlot->yAxis->setRange(0,biggest);
    }
    ui->cpuPlot->replot();

}


void MainWindow::updateTempDiagram()
{
    temp = readCpuUsage + 65.0;
    tempArray[arraySize] = temp;

    ui->tempPlot->graph(0)->addData(time, temp);
    // ui->tempPlot->graph(1)->setData(avXt,avYt);
    // ui->tempPlot->graph(2)->setData(sdXt,sdYt);
    if(time > 30)
    {
        ui->tempPlot->xAxis->setRange(0,time+10);
    }



    ui->tempPlot->replot();

}

void MainWindow::updateCpuAvrSdDiagram()
{

    if(averageCpu() > biggest){
        biggest = readCpuUsage;
    }

    ui->cpuAvrSdPlot->graph(0)->setData(avX,avY);
    ui->cpuAvrSdPlot->graph(1)->setData(sdX,sdY);

    if(time > 30)
    {
        ui->cpuAvrSdPlot->xAxis->setRange(0,time+10);
        ui->cpuAvrSdPlot->yAxis->setRange(0,biggest);
    }
    ui->cpuAvrSdPlot->replot();
}

void MainWindow::updateMemoryAvrSdDiagram()
{
    ui->memoryAvrSdPlot->graph(0)->setData(avXm,avYm);
    ui->memoryAvrSdPlot->graph(1)->setData(sdXm,sdYm);

    if(time > 30)
    {
        ui->memoryAvrSdPlot->xAxis->setRange(0,time+10);
    }
    ui->memoryAvrSdPlot->replot();
}

void MainWindow::updateTempAvrSdDiagram()
{
    ui->tempAvrSdPlot->graph(0)->setData(avXt,avYt);
    ui->tempAvrSdPlot->graph(1)->setData(sdXt,sdYt);

    if(time > 30)
    {
        ui->tempAvrSdPlot->xAxis->setRange(0,time+10);
    }
    ui->tempAvrSdPlot->replot();
}



double sum=0;
double MainWindow::averageMemory()
{
    double av=0;
    int i;
    sum=0;
    for(i=0;i<arraySize;i++)
    {
        sum += memArray[i];
        //qDebug()<<memArray[i];
    }
    av =sum/arraySize;
    return av;
}

double MainWindow::sdMemory()
{

    int i;
    double sdMemory=0;
    for(i=0;i<arraySize;i++)
    {
        sdMemory += pow(memArray[i] - averageMemory(), 2);
    }

    return sqrt(sdMemory / arraySize);

}

double MainWindow::averageCpu()
{
    double av=0;
    int i;
    sum=0;
    for(i=0;i<arraySize;i++)
    {
        sum += cpuArray[i];
        //qDebug()<<memArray[i];
    }
    av =sum/arraySize;
    return av;
}

double MainWindow::sdCpu()
{
    int i;
    double sdCpu=0;
    for(i=0;i<arraySize;i++)
    {
        sdCpu += pow(cpuArray[i] - averageCpu(), 2);
    }

    return sqrt(sdCpu / arraySize);
}

double MainWindow::averageTemp()
{
    double av=0;
    int i;
    sum=0;
    for(i=0;i<arraySize;i++)
    {
        sum += tempArray[i];
    }
    av =sum/arraySize;
    return av;
}

double MainWindow::sdTemp()
{
    int i;
    double sdTemp=0;
    for(i=0;i<arraySize;i++)
    {
        sdTemp += pow(tempArray[i] - averageTemp(), 2);
    }

    return sqrt(sdTemp / arraySize);
}

void MainWindow::hideLabels()
{
    ui->memGraph->hide();
    ui->cpuAvrSdPlot->hide();
    ui->cpuPlot->hide();
    ui->memoryAvrSdPlot->hide();
    ui->memPlot->hide();
    ui->label_2->hide();
    ui->showCpuTime->hide();
    ui->label_13->hide();
    ui->cpuLimit->hide();
    ui->btnGetCpuLimit->hide();
    ui->label_14->hide();
    ui->showSimulationTime->hide();
    ui->label_15->hide();
    ui->startTime->hide();

    ui->unusedFrame->hide();
}



void MainWindow::on_btnOpenPort2_clicked()
{


    _serialPort2 = new QSerialPort(this);
    _serialPort2->setPortName(portArray[1]);
    _serialPort2->setBaudRate(QSerialPort::Baud9600);
    _serialPort2->setDataBits(QSerialPort::Data8);
    _serialPort2->setParity(QSerialPort::NoParity);
    _serialPort2->setStopBits(QSerialPort::OneStop);

    if(_serialPort2->open(QIODevice::ReadOnly))
    {
        QMessageBox::information(this,"Port Connected","Port open");
        connect(_serialPort2, &QSerialPort::readyRead, this, &MainWindow::readData);
    }else{
        QMessageBox::critical(this,"Port Error","Unable to open the selected port or port is already open");
    }
}


void MainWindow::on_btnOpenPort1_clicked()
{

    // COM1
    _serialPort1 = new QSerialPort(this);
    _serialPort1->setPortName(portArray[0]);
    _serialPort1->setBaudRate(QSerialPort::Baud9600);
    _serialPort1->setDataBits(QSerialPort::Data8);
    _serialPort1->setParity(QSerialPort::NoParity);
    _serialPort1->setStopBits(QSerialPort::OneStop);

    if(_serialPort1->open(QIODevice::ReadWrite))
    {

        // QMessageBox::information(this,"Port Connected","Port open");
        //connect(_serialPort, &QSerialPort::readyRead, this, &MainWindow::readData);
    }else{
          QMessageBox::critical(this,"Port Error","Unable to open the COM1 port or port is already open");
    }


    //COM2
    _serialPort2 = new QSerialPort(this);
    _serialPort2->setPortName(portArray[1]);
    _serialPort2->setBaudRate(QSerialPort::Baud9600);
    _serialPort2->setDataBits(QSerialPort::Data8);
    _serialPort2->setParity(QSerialPort::NoParity);
    _serialPort2->setStopBits(QSerialPort::OneStop);

    if(_serialPort2->open(QIODevice::ReadOnly))
    {
        QMessageBox::information(this,"Port Connected","Ports are open to communication");
        connect(_serialPort2, &QSerialPort::readyRead, this, &MainWindow::readData);
    }else{
         QMessageBox::critical(this,"Port Error","Unable to open the COM2 port or port is already open");
    }



    // COM3
    _serialPort3 = new QSerialPort(this);
    _serialPort3->setPortName(portArray[2]);
    _serialPort3->setBaudRate(QSerialPort::Baud9600);
    _serialPort3->setDataBits(QSerialPort::Data8);
    _serialPort3->setParity(QSerialPort::NoParity);
    _serialPort3->setStopBits(QSerialPort::OneStop);

    if(_serialPort3->open(QIODevice::ReadWrite))
    {
        // QMessageBox::information(this,"Port Connected","Port open");
        //connect(_serialPort, &QSerialPort::readyRead, this, &MainWindow::readData);
    }else{
          QMessageBox::critical(this,"Port Error","Unable to open the COM3 port or port is already open");
    }


    //COM4
    _serialPort4 = new QSerialPort(this);
    _serialPort4->setPortName(portArray[3]);
    _serialPort4->setBaudRate(QSerialPort::Baud9600);
    _serialPort4->setDataBits(QSerialPort::Data8);
    _serialPort4->setParity(QSerialPort::NoParity);
    _serialPort4->setStopBits(QSerialPort::OneStop);

    if(_serialPort4->open(QIODevice::ReadOnly))
    {
       // QMessageBox::information(this,"Port Connected","Ports are open to communication");
       // connect(_serialPort2, &QSerialPort::readyRead, this, &MainWindow::readData);
    }else{
         QMessageBox::critical(this,"Port Error","Unable to open the COM4 port or port is already open");
    }





    //MEMORY USAGE DATA SENDER BLOCK - 1 time
    // if(_serialPort1->isOpen())
    // {

    ui->memGraph->setEnabled(true);

    //     QString percentageMemStr = QString::number(getMemUsage());
    //     _serialPort1->write(percentageMemStr.toUtf8());

    // }


    // if(_serialPort3->isOpen())
    // {
    //     ui->memGraph->show();
    //     QString percentageCpuStr = QString::number(getCurrentValue());
    //     _serialPort3->write(percentageCpuStr.toUtf8());

    // }








}

//QString dataArray[4]={"1234", "23", "21","44"};


void MainWindow::on_dataSend1_clicked()
{


    auto data = _serialPort2->readAll();

    QString percentageMemStr = QString::number(getMemUsage());
    _serialPort1->write(percentageMemStr.toUtf8());

    data = _serialPort2->readAll();
    readMemUsage = data.toDouble();
   _serialPort2->clear();
    QString percentageCpuStr = QString::number(getCurrentValue());
    _serialPort1->write(percentageCpuStr.toUtf8());

    data = _serialPort2->readAll();
    readCpuUsage = data.toDouble();
    _serialPort2->clear();


    // qDebug() << "Memory Using in Percent: " << getMemUsage() <<"%";
    // qDebug() << percentageMemStr <<" Sent message in QString";
    // qDebug() << getMemUsage() <<" Sent message in float";

}


void MainWindow::readData()
{
    auto dataMemory = _serialPort2->readAll();
    auto dataCpu = _serialPort4->readAll();

    readMemUsage = dataMemory.toFloat();
    readCpuUsage = dataCpu.toFloat();

   //qDebug()<<"readMemUsage: "<<readMemUsage;
   //qDebug()<<"readCpuUsage: "<<readCpuUsage;


        //dosyaya her okumada kayıt işlemi
        QDateTime now = QDateTime::currentDateTime();
        QTextStream stream(&logFile);

        if(ui->checkBox->isChecked())
        {
            if(ui->checkBox->isChecked() && limit<readCpuUsage)
            stream << now.toString("HH:mm:ss:zzz") <<"     "<< QString::number(temp,'f',2) << "                       " << QString::number(readMemUsage,'f',2) <<"               " << QString::number(readCpuUsage,'f',2) << "             "<< QString::number(limit,'f',2) << "                   "<<   QString::number(averageCpu(),'f',2)<< "              " <<QString::number(sdCpu(),'f',2) <<"                   "<<QString::number(averageMemory(),'f',2) <<"                "<<QString::number(sdMemory(),'f',2) << "                      " <<QString::number(averageTemp(),'f',2) <<"                     "<<QString::number(sdTemp(),'f',2) << "\n";
            else if(ui->checkBox->isChecked() && limit>readCpuUsage)
                stream << now.toString("HH:mm:ss:zzz") <<"     "<< QString::number(temp,'f',2) << "                       " << QString::number(readMemUsage,'f',2) <<"               " << QString::number(readCpuUsage,'f',2) << "             "<< QString::number(limit,'f',2) <<"\n";
        }else
        stream << now.toString("HH:mm:ss:zzz") <<"     "<< QString::number(temp,'f',2) << "                       " << QString::number(readMemUsage,'f',2) <<"               " << QString::number(readCpuUsage,'f',2) << "             "<< "\n";



}



void MainWindow::on_btnRefresh_clicked()
{

    ui->portList->clear();
    int i=0;
    foreach(auto &port, QSerialPortInfo::availablePorts())
    {
        ui->portList->addItem(port.portName());
        portArray[i]=port.portName();
        i++;
    }
    if(portArray[1] == "" )
    {
        ui->label_17->show();
        ui->label_24->show();
        readMemUsage=0;
        temp=0;
    }
    else
    {
        ui->label_24->hide();
        ui->label_17->hide();
    }


    if(portArray[2] == "")
    {   ui->label_16->show();
        readCpuUsage = 0;
    }
    else
    {
        ui->label_16->hide();

    }



}





void MainWindow::on_getMemData_clicked()
{

    //MEMORY USAGE
    getMemUsage();
    // qDebug() << "Memory Using: " << physMemUsed <<"GB";
    // qDebug() << "Memory Using in Percent: " << percentageMem <<"%";

    // qDebug()<<"*************";





}


//burdan sonra başladın yeni connect yazmaya

void MainWindow::on_memGraph_clicked()
{
    resizeMainWindow();

    ui->cpuPlot->show();

    ui->memPlot->show();
    ui->label_2->show();
    ui->showCpuTime->show();
    ui->label_13->show();
    ui->cpuLimit->show();
    ui->btnGetCpuLimit->show();
    ui->label_14->show();
    ui->showSimulationTime->show();
    ui->tempPlot->show();

    showStartTime();
    ui->label_15->show();
    ui->startTime->show();

    ui->label_25->show();
    ui->label_26->show();
    ui->label_27->show();
    ui->label_28->show();
    ui->label_29->show();
    ui->label_30->show();


    //zaman başlatıcı
    time = -1;

        //MEMORY
        ui->memPlot->addGraph();
        ui->memPlot->xAxis->setLabel("Time (s)");
        ui->memPlot->yAxis->setLabel("Memory Usage (%)");
        ui->memPlot->xAxis->setRange(0, 30);
        ui->memPlot->yAxis->setRange(0, 100);


        //CPU
        ui->cpuPlot->addGraph();
        ui->cpuPlot->xAxis->setLabel("Time (s)");
        ui->cpuPlot->yAxis->setLabel("Total CPU Usage (%)");
        ui->cpuPlot->xAxis->setRange(0, 30);
        ui->cpuPlot->yAxis->setRange(0, 10);


        //Temperature
        ui->tempPlot->addGraph();
        ui->tempPlot->addGraph();
        ui->tempPlot->addGraph();
        // ui->tempPlot->graph(1)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        // ui->tempPlot->graph(2)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        // ui->tempPlot->graph(1)->setPen(QPen(Qt::red));
        // ui->tempPlot->graph(2)->setPen(QPen(Qt::green));
        ui->tempPlot->xAxis->setLabel("Time (s)");
        ui->tempPlot->yAxis->setLabel("CPU Temperature (C)");
        ui->tempPlot->xAxis->setRange(0, 30);
        ui->tempPlot->yAxis->setRange(0, 100);


        //Temperature Av ve Sd Grafiği
        ui->tempAvrSdPlot->addGraph();
        ui->tempAvrSdPlot->addGraph();
        ui->tempAvrSdPlot->graph(0)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        ui->tempAvrSdPlot->graph(1)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        ui->tempAvrSdPlot->graph(0)->setPen(QPen(Qt::red));
        ui->tempAvrSdPlot->graph(1)->setPen(QPen(Qt::green));
        ui->tempAvrSdPlot->xAxis->setLabel("Time (s)");
        ui->tempAvrSdPlot->yAxis->setLabel("Average and Standart Deviation Values");
        ui->tempAvrSdPlot->xAxis->setRange(0, 30);
        ui->tempAvrSdPlot->yAxis->setRange(0, 100);



        //CPU Av ve SD grafiği
        ui->cpuAvrSdPlot->addGraph();
        ui->cpuAvrSdPlot->addGraph();
        ui->cpuAvrSdPlot->graph(0)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        ui->cpuAvrSdPlot->graph(1)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        ui->cpuAvrSdPlot->graph(0)->setPen(QPen(Qt::red));
        ui->cpuAvrSdPlot->graph(1)->setPen(QPen(Qt::green));
        ui->cpuAvrSdPlot->xAxis->setLabel("Time (s)");
        ui->cpuAvrSdPlot->yAxis->setLabel("Average and Standart Deviation Values");
        ui->cpuAvrSdPlot->xAxis->setRange(0, 30);
        ui->cpuAvrSdPlot->yAxis->setRange(0, 10);




        //Memory Av ve SD grafiği
        ui->memoryAvrSdPlot->addGraph();
        ui->memoryAvrSdPlot->addGraph();
        ui->memoryAvrSdPlot->graph(0)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        ui->memoryAvrSdPlot->graph(1)->setScatterStyle(QCPScatterStyle::ssCrossSquare);
        ui->memoryAvrSdPlot->graph(0)->setPen(QPen(Qt::red));
        ui->memoryAvrSdPlot->graph(1)->setPen(QPen(Qt::green));
        ui->memoryAvrSdPlot->xAxis->setLabel("Time (s)");
        ui->memoryAvrSdPlot->yAxis->setLabel("Average and Standart Deviation Values");
        ui->memoryAvrSdPlot->xAxis->setRange(0, 30);
        ui->memoryAvrSdPlot->yAxis->setRange(0, 100);



        //Qtimer kullanma
        myTimer = new QTimer (this);

        connect(myTimer, &QTimer::timeout, this, &MainWindow::updateMemoryDiagram); //MEMORY UPDATE
        connect(myTimer, &QTimer::timeout, this, &MainWindow::updateCpuDiagram);    //CPU UPDATE
        connect(myTimer, &QTimer::timeout, this, &MainWindow::updateTempDiagram);   //Temp diagram
        connect(myTimer, &QTimer::timeout, this, &MainWindow::updateCpuAvrSdDiagram); // CPU AV & SD UPDATE
        connect(myTimer, &QTimer::timeout, this, &MainWindow::updateMemoryAvrSdDiagram); // CPU AV & SD UPDATE
        connect(myTimer, &QTimer::timeout, this, &MainWindow::updateTempAvrSdDiagram); // Temp AV & SD UPDATE



        myTimer->start(1000); //her 1000ms'de güncelle

        ui->memGraph->setEnabled(false);
}



void MainWindow::on_getMemAv_clicked()
{
    // qDebug()<< "total sample: " << arraySize+1;
    // qDebug()<< "av is: "<< averageMemory();
    // qDebug()<< "sd is: "<< sdMemory();

    qDebug()<< "total sample: " << arraySize+1;
    qDebug()<< "av is: "<< averageCpu();
    qDebug()<< "sd is: "<< sdCpu();

    //cpu
    avY.append(averageCpu());
    avX.append(time);
    sdY.append(sdCpu());
    sdX.append(time);

    //memory
    avYm.append(averageMemory());
    avXm.append(time);
    sdYm.append(sdMemory());
    sdXm.append(time);


}



void MainWindow::on_btnGetCpuLimit_clicked()
{


    limit = ui->cpuLimit->text().toDouble();


}

void MainWindow::startAvrSdPlot()
{
    //cpu
    avY.append(averageCpu());
    avX.append(time);
    sdY.append(sdCpu());
    sdX.append(time);

    //memory
    avYm.append(averageMemory());
    avXm.append(time);
    sdYm.append(sdMemory());
    sdXm.append(time);

    //temperature
    avYt.append(averageMemory());
    avXt.append(time);
    sdYt.append(sdMemory());
    sdXt.append(time);
}

void MainWindow::resizeMainWindow()
{
    MainWindow::resize(1537,957);
}







