#pragma once
#include <QMainWindow>
#include <QSerialPort>
#include "FrameParser.h"
class QComboBox;
class QCheckBox;
class QLineEdit;
class QTextEdit;
class QPushButton;
class QLabel;
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private:
    QSerialPort serial_;
    FrameParser parser_;
    QComboBox *port_, *baud_, *dataBits_, *parity_, *stopBits_, *flow_;
    QCheckBox *hexDisplay_, *hexSend_, *frameSend_;
    QLineEdit *sendEdit_;
    QTextEdit *rawLog_, *frameLog_;
    QPushButton *toggle_;
    QLabel *status_;
    void refreshPorts();
    void togglePort();
    void readData();
    void sendData();
    void updateUi();
};
