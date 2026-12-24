#include <QtTest>
#include "FrameParser.h"
class FrameParserTests : public QObject {
    Q_OBJECT
private slots:
    void oneFrame() {
        FrameParser p; auto data=QByteArray::fromHex("010203");
        auto frames=p.feed(FrameParser::encode(data));
        QCOMPARE(frames.size(),1); QCOMPARE(frames.first().payload,data);
    }
    void splitAndCombined() {
        FrameParser p; auto f=FrameParser::encode(QByteArray::fromHex("AA5501"));
        QCOMPARE(p.feed(f.left(2)).size(),0);
        QCOMPARE(p.feed(f.mid(2)).size(),1);
        QCOMPARE(p.feed(f+f).size(),2);
    }
    void invalidChecksumAndResync() {
        FrameParser p; auto bad=FrameParser::encode(QByteArray::fromHex("0102"));
        bad[bad.size()-1]=char(0);
        auto good=FrameParser::encode(QByteArray::fromHex("0304"));
        auto frames=p.feed(QByteArray::fromHex("CCDD")+bad+good);
        QCOMPARE(frames.size(),1); QCOMPARE(frames.first().raw,good);
    }
    void emptyPayloadAndHeaderSplit() {
        FrameParser p; QCOMPARE(p.feed(QByteArray::fromHex("FFAA")).size(),0);
        auto frames=p.feed(QByteArray::fromHex("550000"));
        QCOMPARE(frames.size(),1); QVERIFY(frames.first().payload.isEmpty());
    }
};
QTEST_GUILESS_MAIN(FrameParserTests)
#include "FrameParserTests.moc"
