#pragma once
#include <QByteArray>
#include <QVector>
#include <QtGlobal>
class FrameParser {
public:
    struct Frame { QByteArray payload; QByteArray raw; };
    QVector<Frame> feed(const QByteArray &chunk);
    void reset() { buffer_.clear(); }
    static QByteArray encode(const QByteArray &payload);
private:
    QByteArray buffer_;
};
