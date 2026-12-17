#include "mainwindow.h"

#include <QApplication>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QDebug>
#include <QListWidget>
#include <QDateTime>
#include <GraphGui.h>
#include <windows.h>
#include "pdh.h"
#include "psapi.h"
#include "TCHAR.h"


int main(int argc, char *argv[])
{

    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    QWidget *graphicWindow = new QWidget;

    return a.exec();


}

