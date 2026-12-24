#include "MainWindow.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSerialPortInfo>
#include <QTextEdit>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>
static QString hex(const QByteArray &b) { return QString::fromLatin1(b.toHex(' ').toUpper()); }
static void logLine(QTextEdit *view, const QString &s) {
    view->append(QDateTime::currentDateTime().toString("hh:mm:ss.zzz ") + s.toHtmlEscaped());
}
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle(tr("Qt6 串口解析工具"));
    resize(950,650);
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    auto *form = new QFormLayout;
    root->addLayout(form);
    port_ = new QComboBox;
    baud_ = new QComboBox; baud_->setEditable(true);
    for(int b : {9600,19200,38400,57600,115200,230400,460800,921600}) baud_->addItem(QString::number(b));
    baud_->setCurrentText("115200");
    dataBits_ = new QComboBox;
    for(int b : {5,6,7,8}) dataBits_->addItem(QString::number(b),b);
    dataBits_->setCurrentIndex(3);
    parity_ = new QComboBox;
    parity_->addItem("None",int(QSerialPort::NoParity));
    parity_->addItem("Even",int(QSerialPort::EvenParity));
    parity_->addItem("Odd",int(QSerialPort::OddParity));
    stopBits_ = new QComboBox;
    stopBits_->addItem("1",int(QSerialPort::OneStop));
    stopBits_->addItem("1.5",int(QSerialPort::OneAndHalfStop));
    stopBits_->addItem("2",int(QSerialPort::TwoStop));
    flow_ = new QComboBox;
    flow_->addItem("None",int(QSerialPort::NoFlowControl));
    flow_->addItem("RTS/CTS",int(QSerialPort::HardwareControl));
    flow_->addItem("XON/XOFF",int(QSerialPort::SoftwareControl));
    form->addRow(tr("串口"),port_); form->addRow(tr("波特率"),baud_);
    form->addRow(tr("数据位"),dataBits_); form->addRow(tr("校验"),parity_);
    form->addRow(tr("停止位"),stopBits_); form->addRow(tr("流控"),flow_);
    auto *controls = new QHBoxLayout; root->addLayout(controls);
    auto *refresh = new QPushButton(tr("刷新串口")); toggle_ = new QPushButton;
    hexDisplay_ = new QCheckBox(tr("接收HEX")); hexDisplay_->setChecked(true);
    hexSend_ = new QCheckBox(tr("发送HEX")); hexSend_->setChecked(true);
    frameSend_ = new QCheckBox(tr("自动封装AA55"));
    controls->addWidget(refresh); controls->addWidget(toggle_);
    controls->addWidget(hexDisplay_); controls->addWidget(hexSend_); controls->addWidget(frameSend_);
    auto *views = new QHBoxLayout; root->addLayout(views,1);
    rawLog_ = new QTextEdit; frameLog_ = new QTextEdit;
    for(auto *v : {rawLog_,frameLog_}) {
        v->setReadOnly(true); v->document()->setMaximumBlockCount(5000);
        views->addWidget(v);
    }
    rawLog_->setPlaceholderText(tr("原始收发日志")); frameLog_->setPlaceholderText(tr("有效协议帧"));
    auto *row = new QHBoxLayout; root->addLayout(row);
    sendEdit_ = new QLineEdit; sendEdit_->setPlaceholderText("01 02 03");
    auto *send = new QPushButton(tr("发送")); auto *clear = new QPushButton(tr("清空"));
    row->addWidget(sendEdit_,1); row->addWidget(send); row->addWidget(clear);
    status_ = new QLabel; root->addWidget(status_);
    connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshPorts);
    connect(toggle_,&QPushButton::clicked,this,&MainWindow::togglePort);
    connect(send,&QPushButton::clicked,this,&MainWindow::sendData);
    connect(sendEdit_,&QLineEdit::returnPressed,this,&MainWindow::sendData);
    connect(clear,&QPushButton::clicked,this,[this]{rawLog_->clear();frameLog_->clear();});
    connect(&serial_,&QSerialPort::readyRead,this,&MainWindow::readData);
    connect(&serial_,&QSerialPort::errorOccurred,this,[this](QSerialPort::SerialPortError e){
        if(e==QSerialPort::ResourceError && serial_.isOpen()) {
            logLine(rawLog_,serial_.errorString()); serial_.close(); parser_.reset(); updateUi();
        }
    });
    refreshPorts(); updateUi();
}
void MainWindow::refreshPorts() {
    if(serial_.isOpen()) return;
    const auto old=port_->currentData();
    port_->clear();
    for(const auto &p:QSerialPortInfo::availablePorts()) port_->addItem(p.portName()+" "+p.description(),p.portName());
    int i=port_->findData(old); if(i>=0) port_->setCurrentIndex(i);
}
void MainWindow::updateUi() {
    bool open=serial_.isOpen();
    toggle_->setText(open?tr("关闭串口"):tr("打开串口"));
    for(auto *w:{port_,baud_,dataBits_,parity_,stopBits_,flow_}) w->setEnabled(!open);
    status_->setText(open?serial_.portName()+" @ "+QString::number(serial_.baudRate()):tr("未连接"));
}
void MainWindow::togglePort() {
    if(serial_.isOpen()) {serial_.close();parser_.reset();updateUi();return;}
    bool ok=false; int baud=baud_->currentText().toInt(&ok);
    if(!ok||baud<=0||port_->currentIndex()<0) {QMessageBox::warning(this,tr("错误"),tr("检查串口和波特率"));return;}
    serial_.setPortName(port_->currentData().toString());
    bool configured=serial_.setBaudRate(baud)
      && serial_.setDataBits(static_cast<QSerialPort::DataBits>(dataBits_->currentData().toInt()))
      && serial_.setParity(static_cast<QSerialPort::Parity>(parity_->currentData().toInt()))
      && serial_.setStopBits(static_cast<QSerialPort::StopBits>(stopBits_->currentData().toInt()))
      && serial_.setFlowControl(static_cast<QSerialPort::FlowControl>(flow_->currentData().toInt()));
    parser_.reset();
    if(!configured||!serial_.open(QIODevice::ReadWrite)) QMessageBox::warning(this,tr("打开失败"),serial_.errorString());
    updateUi();
}
void MainWindow::readData() {
    auto bytes=serial_.readAll();
    if(bytes.isEmpty()) return;
    logLine(rawLog_,"RX "+(hexDisplay_->isChecked()?hex(bytes):QString::fromUtf8(bytes)));
    for(const auto &f:parser_.feed(bytes)) logLine(frameLog_,tr("载荷 %1 | 完整帧 %2").arg(hex(f.payload),hex(f.raw)));
}
void MainWindow::sendData() {
    if(!serial_.isOpen()) {QMessageBox::warning(this,tr("错误"),tr("请先打开串口"));return;}
    QByteArray bytes;
    if(hexSend_->isChecked()) {
        auto s=sendEdit_->text();s.remove(QRegularExpression("[\\s,;:]"));
        if(s.size()%2||!QRegularExpression("^[0-9A-Fa-f]*$").match(s).hasMatch()) {QMessageBox::warning(this,tr("错误"),tr("HEX格式无效"));return;}
        bytes=QByteArray::fromHex(s.toLatin1());
    } else bytes=sendEdit_->text().toUtf8();
    if(frameSend_->isChecked()) {
        if(bytes.size()>255) {QMessageBox::warning(this,tr("错误"),tr("载荷超过255字节"));return;}
        bytes=FrameParser::encode(bytes);
    }
    auto n=serial_.write(bytes);
    if(n!=bytes.size()) QMessageBox::warning(this,tr("发送异常"),serial_.errorString());
    if(n>0) logLine(rawLog_,"TX "+hex(bytes.left(n)));
}
