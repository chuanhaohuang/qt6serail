#include "FrameParser.h"
QByteArray FrameParser::encode(const QByteArray &payload) {
    if (payload.size() > 255) return {};
    QByteArray frame = QByteArray::fromHex("AA55");
    quint8 checksum = static_cast<quint8>(payload.size());
    frame.append(char(checksum));
    frame.append(payload);
    for (char c : payload) checksum = static_cast<quint8>(checksum + static_cast<quint8>(c));
    frame.append(char(checksum));
    return frame;
}
QVector<FrameParser::Frame> FrameParser::feed(const QByteArray &chunk) {
    buffer_.append(chunk);
    QVector<Frame> frames;
    const auto header = QByteArray::fromHex("AA55");
    while (true) {
        auto index = buffer_.indexOf(header);
        if (index < 0) {
            if (!buffer_.isEmpty() && static_cast<quint8>(buffer_.back()) == 0xAA)
                buffer_ = QByteArray(1, char(0xAA));
            else buffer_.clear();
            break;
        }
        buffer_.remove(0, index);
        if (buffer_.size() < 4) break;
        const quint8 length = static_cast<quint8>(buffer_.at(2));
        const qsizetype total = 4 + length;
        if (buffer_.size() < total) break;
        auto raw = buffer_.left(total);
        auto payload = raw.mid(3, length);
        quint8 checksum = length;
        for (char c : payload) checksum = static_cast<quint8>(checksum + static_cast<quint8>(c));
        if (checksum == static_cast<quint8>(raw.back())) {
            frames.push_back({payload, raw});
            buffer_.remove(0, total);
        } else buffer_.remove(0, 1);
    }
    return frames;
}
