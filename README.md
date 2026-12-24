# Qt6 Serial Parser / Qt6 串口解析工程

C++17 / Qt 6.2+ / Qt Widgets / Qt SerialPort / CMake。

安装 Qt Serial Port，在 Qt Creator 打开 CMakeLists.txt，选择桌面 Kit 编译运行。

示例协议：AA 55 | LEN | PAYLOAD | CHECKSUM，校验为长度与载荷字节之和模256。真实设备协议需修改 FrameParser.cpp。
