#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMessageBox>
#include <QString>
#include <QDateTime>
#include <QStringList>

QSerialPort *serial = NULL;
QTcpServer *server = NULL;

QTcpSocket *client = NULL;

QLabel* SendStatLabel = NULL; // Template: Send: {int} bytes
QLabel* RecvStatLabel = NULL; // Template: Receive: {int} bytes
QPushButton* StartSRV = NULL;
QPushButton* StopSRV = NULL;
QTextEdit* LogOutput = NULL;
MainWindow* GlobalWindow = NULL;


quint64 totalSend = 0;
quint64 totalReceive = 0;

void PrintLog(QString content) {
    LogOutput->append(QString("[%1]: %2").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), content));
}

void SetInputState(bool isEnabled) {
    // for (QPushButton *btn : GlobalWindow->findChildren<QPushButton *>())
    //     btn->setEnabled(isEnabled);
    for (QComboBox *comboBox : GlobalWindow->findChildren<QComboBox *>())
        comboBox->setEnabled(isEnabled);
    for (QLineEdit* lineEdit : GlobalWindow->findChildren<QLineEdit *>())
        lineEdit->setReadOnly(!isEnabled);

}


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    GlobalWindow = this;
    connect(ui->ResetBtn, &QPushButton::clicked, this, &MainWindow::onResetBtnClicked);
    connect(ui->StopBtn, &QPushButton::clicked, this, &MainWindow::onStopBtnClicked);
    connect(ui->StartBtn, &QPushButton::clicked, this, &MainWindow::onStartBtnClicked);

    SendStatLabel = ui->SendStat;
    RecvStatLabel = ui->ReceiveStat;
    StartSRV = ui->StartBtn;
    StopSRV = ui->StopBtn;
    LogOutput = ui->LogOutput;

    for (const QSerialPortInfo &sport : QSerialPortInfo::availablePorts())
        ui->SPortInput->addItem(sport.portName());

    QString username = qgetenv("USER");
    if(username.isEmpty())
        username = qgetenv("USERNAME");
    PrintLog(QString("Hi %1, Software ready to use :3").arg(username.isEmpty() ? "Anonymous" : username));
}

MainWindow::~MainWindow()
{
    delete ui;
}

QStringList byteUnit = {"B", "KB", "MB", "GB", "TB", "PB", "WOAH"};
QString FormatUnit(quint64 input) {
    int CurrentUnit = 0;
    double curVal = input;
    while(curVal > 1000) {
        CurrentUnit++;
        curVal /= 1000;
    }

    return QString("%1 %2").arg(QString::number(curVal, 'f', 2), byteUnit[CurrentUnit]);
}

void TransmitTCPData() {
    QByteArray data = client->readAll();
    if(serial != NULL) {
        serial->write(data);
        totalReceive += data.length();
        RecvStatLabel->setText(QString("Receive: %1").arg(FormatUnit(totalReceive)));
    }

}

void TransmitSerialData() {
    QByteArray data = serial->readAll();

    if(client != NULL) {
        client->write(data);
        totalSend += data.length();
        SendStatLabel->setText(QString("Send: %1").arg(FormatUnit(totalSend)));
    }

}

void ClientDisconnectHandle() {
    if(client == NULL) return;
    client->deleteLater();
    client = NULL;
    if(!StopSRV->isEnabled()) {
        // Scheduled server shutdown
        server->deleteLater();
        server = NULL;
        PrintLog("Server and Serial connection are all shutdown!");
        SetInputState(true);
        StartSRV->setEnabled(true);
    } else
        PrintLog("New client can now be connected!");
    return;
}

void AcceptClient() {
    QTcpSocket *CurrCli = server->nextPendingConnection();
    if(client != NULL) {
        PrintLog(QString("Rejected Client: %1 (Another client already connected)").arg(CurrCli->peerAddress().toString()));
        CurrCli->disconnectFromHost();
        CurrCli->deleteLater();
        return;
    }

    client = CurrCli;
    MainWindow::connect(client, &QTcpSocket::disconnected, client, ClientDisconnectHandle);
    MainWindow::connect(client, &QTcpSocket::readyRead, client, TransmitTCPData);
    PrintLog("Accepted Client: " + client->peerAddress().toString());
}



void MainWindow::onStartBtnClicked()
{
    ui->StartBtn->setEnabled(false);
    if(serial == NULL) {
        serial = new QSerialPort(this);
        serial->setPortName(ui->SPortInput->currentText());
        serial->setBaudRate(ui->BaudInput->currentText().toInt());

        switch(ui->BitsInput->currentIndex()) {
        case 0:
            serial->setDataBits(QSerialPort::Data8);
            break;
        case 1:
            serial->setDataBits(QSerialPort::Data7);
            break;
        case 2:
            serial->setDataBits(QSerialPort::Data6);
            break;
        case 3:
            serial->setDataBits(QSerialPort::Data5);
            break;
        }

        switch(ui->ParityInput->currentIndex()) {
        case 0:
            serial->setParity(QSerialPort::NoParity);
            break;
        case 1:
            serial->setParity(QSerialPort::EvenParity);
            break;
        case 2:
            serial->setParity(QSerialPort::OddParity);
            break;
        }

        switch(ui->StopInput->currentIndex()) {
        case 0:
            serial->setStopBits(QSerialPort::OneStop);
            break;
        case 1:
            serial->setStopBits(QSerialPort::TwoStop);
            break;
        }

        switch(ui->CtrlFlowInput->currentIndex()) {
        case 0:
            serial->setFlowControl(QSerialPort::NoFlowControl);
            break;
        case 1:
            serial->setFlowControl(QSerialPort::HardwareControl);
            break;
        case 2:
            serial->setFlowControl(QSerialPort::SoftwareControl);
            break;
        }

        if(!serial->open(QIODevice::ReadWrite)) {
            serial->deleteLater();
            serial = NULL;
            PrintLog("Unable to establish serial connection, try again");
            ui->StartBtn->setEnabled(true);
            return;
        }

        connect(serial, &QSerialPort::readyRead, serial, TransmitSerialData);
        SetInputState(false);
        PrintLog("Server and Serial connections are now ready!");
    }

    if(server == NULL) {
        server = new QTcpServer(this);
        QHostAddress OPAddr(ui->IPInput->text());
        if (!server->listen(OPAddr, ui->PortInput->text().toInt())) {
            server->deleteLater();
            server = NULL;

            serial->close();
            serial->deleteLater();
            serial = NULL;

            PrintLog("Unable to start TCP server, try again");
            ui->StartBtn->setEnabled(true);
            return;
        }
        connect(server, &QTcpServer::newConnection, server, AcceptClient);
    }
    ui->StopBtn->setEnabled(true);
}


void MainWindow::onStopBtnClicked()
{
    ui->StopBtn->setEnabled(false);
    if(server != NULL)
        server->close();

    if(serial != NULL) {
        serial->close();
        serial->deleteLater();
        serial = NULL;
    }

    // If there's client, it needs to be closed before server can clean up
    if(client == NULL) {
        server->deleteLater();
        server = NULL;
        PrintLog("Server and Serial connection are all shutdown!");
        SetInputState(true);
        StartSRV->setEnabled(true);
    } else {
        PrintLog("Waiting for client to clean up...");
        client->disconnectFromHost();
    }



}


void MainWindow::onResetBtnClicked()
{
    PrintLog(QString("Stat Resetted, Last Send Stat (%1) and Receive Stat (%2)").arg(FormatUnit(totalSend), FormatUnit(totalReceive)));
    ui->SendStat->setText("Send: 0 B");
    ui->ReceiveStat->setText("Receive: 0 B");
    totalSend = 0;
    totalReceive = 0;
}

