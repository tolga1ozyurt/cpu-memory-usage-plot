#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include "qcustomplot.h"
#include <QDateTime>
#include <QTimer>
#include <QTextStream>
#include <QFile>
#include <QDir>
#include <QString>
#include "pdh.h"
#include "TCHAR.h"



QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT


public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();



private slots:

    void on_btnOpenPort2_clicked();

    void on_btnOpenPort1_clicked();

    void on_dataSend1_clicked();

    void readData();

    void on_btnRefresh_clicked();

    void on_getMemData_clicked();





private:
    Ui::MainWindow *ui;
    QSerialPort *_serialPort1, *_serialPort2, *_serialPort3, *_serialPort4; //serialport class ı için pointer

    void loadPorts();

    void showCpuTime();
    void showSimulationTime();
    void showStartTime();
    void showMemUsage();
    void showCpuUsage();
    void showTemperature();

    void startAvrSdPlot();
    void resizeMainWindow();
    int time;

    double averageMemory();
    double sdMemory();

    double averageCpu();
    double sdCpu();

    double averageTemp();
    double sdTemp();

    void hideLabels();
    void showLabels();

    QTimer * myTimer;
    QDateTime now;

    QVector<double> avX,avY;
    QVector<double> sdX,sdY;

    QVector<double> avXm,avYm;
    QVector<double> sdXm,sdYm;

    QVector<double> avXt,avYt;
    QVector<double> sdXt,sdYt;

    QLineEdit* lineEdit;
    QElapsedTimer timerSim;


private slots:
    void updateMemoryDiagram();
    void updateCpuDiagram();
    void updateTempDiagram();

    void updateCpuAvrSdDiagram();
    void updateMemoryAvrSdDiagram();
    void updateTempAvrSdDiagram();
   // void sendData();

    void on_memGraph_clicked();
    void on_getMemAv_clicked();

    void on_btnGetCpuLimit_clicked();

};
#endif // MAINWINDOW_H



