/*
    SPDX-FileCopyrightText: 2012 Ni Hui <shuizhuyuanluo@126.com>
    SPDX-FileCopyrightText: 2025 Stefan Brüns <stefan.bruens@rwth-aachen.de>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include <QTest>
#include <kencodingprober.h>

namespace
{
template<size_t M>
constexpr std::array<uint8_t, 2 * (M - 1)> asU16LEArray(const char16_t (&in)[M])
{
    std::array<uint8_t, 2 * (M - 1)> out;
    for (size_t i = 0; i < (M - 1); i++) {
        out[i * 2] = in[i] & 0xff;
        out[i * 2 + 1] = (in[i] >> 8) & 0xff;
    }
    return out;
}
template<size_t M>
constexpr std::array<uint8_t, 2 * (M - 1)> asU16BEArray(const char16_t (&in)[M])
{
    std::array<uint8_t, 2 * (M - 1)> out;
    for (size_t i = 0; i < (M - 1); i++) {
        out[i * 2] = (in[i] >> 8) & 0xff;
        out[i * 2 + 1] = in[i] & 0xff;
    }
    return out;
}
static_assert(asU16LEArray(u"a") == std::array<uint8_t, 2>{0x61, 0x00});
static_assert(asU16BEArray(u"a") == std::array<uint8_t, 2>{0x00, 0x61});
static_assert(asU16LEArray(u"δΔ") == std::array<uint8_t, 4>{0xb4, 0x03, 0x94, 0x03});
static_assert(asU16BEArray(u"δΔ") == std::array<uint8_t, 4>{0x03, 0xb4, 0x03, 0x94});
}

class KEncodingProberTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testReset();
    void testShort();
    void testShort_data();
    void testProbe();
    void testProbe_data();

    void benchmarkProber();
    void benchmarkProber_data();
};

void KEncodingProberTest::testReset()
{
    using namespace Qt::StringLiterals;

    auto data = QByteArray::fromHex("d7d4d3c9b5c4b0d9bfc6c8abcae9");
    auto encoding = "gb18030"_ba;

    KEncodingProber ep(KEncodingProber::Universal);
    QCOMPARE(ep.state(), KEncodingProber::Probing);

    ep.feed(data);

    QCOMPARE(ep.state(), KEncodingProber::Probing);
    QCOMPARE(ep.encoding().toLower(), encoding);

    const auto garbage = QByteArray::fromHex("ff ff ff ff 00 80 90 00");
    ep.feed(garbage);
    QCOMPARE_NE(ep.encoding().toLower(), encoding);

    ep.reset();

    QCOMPARE(ep.proberType(), KEncodingProber::Universal);
    QCOMPARE(ep.state(), KEncodingProber::Probing);

    ep.feed(data);

    QCOMPARE(ep.state(), KEncodingProber::Probing);
    QCOMPARE(ep.encoding().toLower(), encoding);
}

void KEncodingProberTest::testShort()
{
    QFETCH(QByteArray, data);

    KEncodingProber ep(KEncodingProber::Universal);
    ep.feed(data);
}

void KEncodingProberTest::testShort_data()
{
    using namespace Qt::StringLiterals;

    QTest::addColumn<QByteArray>("data");

    QTest::addRow("empty") << QByteArray();
    QTest::addRow("Len1") << "a"_ba;
    QTest::addRow("Len2") << "ab"_ba;
    QTest::addRow("Len3") << "abc"_ba;
    QTest::addRow("Len4") << "ab d"_ba;
    QTest::addRow("Len5") << "ab de"_ba;

    QTest::addRow("Short BOM UTF-8") << QByteArray("\xef\xbb", 2);
    QTest::addRow("Short BOM UTF-16BE") << QByteArray("\xfe\xff", 2);
}

void KEncodingProberTest::testProbe()
{
    QFETCH(QByteArray, data);
    QFETCH(KEncodingProber::ProberType, proberType);
    QFETCH(QByteArray, encoding);

    KEncodingProber ep(proberType);
    QCOMPARE(ep.proberType(), proberType);
    ep.feed(data);
    if (encoding.isNull()) {
        return;
    }

    QEXPECT_FAIL("ASCII codepoints short UTF-8", "Short ASCII only detected as UTF16", Abort);
    QCOMPARE(ep.encoding().toLower(), encoding);

    QCOMPARE_GE(ep.confidence(), 0.2);
}

void KEncodingProberTest::testProbe_data()
{
    using namespace Qt::StringLiterals;

    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<KEncodingProber::ProberType>("proberType");
    QTest::addColumn<QByteArray>("encoding");

    QTest::addRow("utf-8 Simplified Chinese") // "阿尔卑斯山脉" - "The Alps"
        << QByteArray::fromHex("e998bfe5b094e58d91e696afe5b1b1e88489") //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("utf-16be Simplified Chinese") // "阿尔卑斯山脉" - "The Alps"
        << QByteArray(asU16BEArray(u"阿尔卑斯山脉")) //
        << KEncodingProber::Universal << QByteArray("utf-16be");
    QTest::addRow("utf-16le Simplified Chinese") // "阿尔卑斯山脉" - "The Alps"
        << QByteArray(asU16LEArray(u"阿尔卑斯山脉")) //
        << KEncodingProber::Universal << QByteArray("utf-16le");

    QTest::addRow("windows-1252 Latin1 short") //
        << "Latin1 Text h\xE4lt h\xF6rt f\xFChrt lie\xDF"_ba // "Latin1 Text hält hört führt ließ"
        << KEncodingProber::Universal << QByteArray("windows-1252");

    QTest::addRow("windows-1252 German") //
        << "Victor jagt zw\xf6lf Boxk\xe4mpfer quer \xfc\x62\x65r den gro\xdf\x65n Sylter Deich."_ba //
        << KEncodingProber::Universal << QByteArray("windows-1252");

    QTest::addRow("windows-1252 German WesternEuropean") //
        << "Victor jagt zw\xf6lf Boxk\xe4mpfer quer \xfc\x62\x65r den gro\xdf\x65n Sylter Deich."_ba //
        << KEncodingProber::WesternEuropean << QByteArray("windows-1252");

    QTest::addRow("Windows-1252 French") //
        << "L'ergoth\xe9rapeute effectue des prestations de r\xe9\xe9\x64ucation et de r\xe9\x61\x64\x61ptation."_ba //
        << KEncodingProber::Universal << QByteArray("windows-1252");

    QTest::addRow("Windows-1252 Spanish") //
        << "La socioling\xfc\xedstica sincr\xf3nica se centra en la estructura socioling\xfc\xedstica " //
           "y en las variaciones ling\xfc\xedsticas."_ba //
        << KEncodingProber::Universal << QByteArray("windows-1252");

    QTest::addRow("utf-8 Latin1 Supplement") //
        << "Latin1 Text h\xC3\xA4lt h\xC3\xB6rt f\xC3\xBChrt lie\xC3\x9F"_ba // "Latin1 Text hält hört führt ließ"
        << KEncodingProber::Universal << QByteArray("utf-8");

    QTest::addRow("utf-8 German") //
        << "Victor jagt zw\xc3\xb6lf Boxk\xc3\xa4mpfer quer \xc3\xbc\x62\x65r den gro\xc3\x9f\x65n Sylter Deich."_ba //
        << KEncodingProber::Universal << QByteArray("utf-8");

    QTest::addRow("gb18030") // "自由的百科全书" - "The free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("d7d4d3c9b5c4b0d9bfc6c8abcae9") //
        << KEncodingProber::ChineseSimplified << QByteArray("gb18030");

    QTest::addRow("gb18030 Universal") // "自由的百科全书" - "The free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("d7d4d3c9b5c4b0d9bfc6c8abcae9") //
        << KEncodingProber::Universal << QByteArray("gb18030");

    QTest::addRow("shift_jis") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("8374838a815b955389c88e969354") //
        << KEncodingProber::Japanese << QByteArray("shift_jis");

    QTest::addRow("eucjp") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("a5d5a5eaa1bcc9b4b2cabbf6c5b5") //
        << KEncodingProber::Japanese << QByteArray("euc-jp");

    QTest::addRow("eucjp Universal") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("a5d5a5eaa1bcc9b4b2cabbf6c5b5") //
        << KEncodingProber::Universal << QByteArray("euc-jp");

    QTest::addRow("iso-2022-jp") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << "\x1b$B%U%j!<I42J;vE5\x1b(B"_ba //
        << KEncodingProber::Japanese << QByteArray("iso-2022-jp");

    QTest::addRow("iso-2022-jp Universal") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << "\x1b$B%U%j!<I42J;vE5\x1b(B"_ba //
        << KEncodingProber::Universal << QByteArray("iso-2022-jp");

    QTest::addRow("utf-8 Japanese") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("e38395e383aae383bce799bee7a791e4ba8be585b8") //
        << KEncodingProber::Japanese << QByteArray("utf-8");

    QTest::addRow("utf-8 Japanese Universal") // "フリー百科事典" - "Free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("e38395e383aae383bce799bee7a791e4ba8be585b8") //
        << KEncodingProber::Universal << QByteArray("utf-8");

    QTest::addRow("IBM866") // "Свободная энциклопедия" - "Free encyclopedia" (from Wikipedia start page)
        << QByteArray::fromHex("91a2aea1aea4ada0ef20edade6a8aaabaeafa5a4a8ef") //
        << KEncodingProber::Universal << QByteArray("ibm866");

    QTest::addRow("IBM866 intersecting with Big5 UDC") // "Поэзия - Есенин" - "Poetry - Yesenin"
        << QByteArray::fromHex("8faeeda7a8ef202d2085e1a5ada8ad") //
        << KEncodingProber::Universal << QByteArray("ibm866");

    QTest::addRow("big5") //
        << QByteArray::fromHex("aefcafc7a6caa474a141a6b3ae65a444a46a") //
        << KEncodingProber::ChineseTraditional << QByteArray("big5");

    QTest::addRow("Big5 HKSCS Cantonese") // "維基百科係正嘢嚟㗎" - "Wikipedia is awesome"
        << QByteArray::fromHex("bafbb0f2a6caacecab59a5bf9dcf91c19dee") //
        << KEncodingProber::Universal << QByteArray("big5");

    // "שפן אכל קצת גזר בטעם חסה, ודי" - "A bunny ate some lettuce-flavored carrots, and he had enough"
    QTest::addRow("windows-1255 Hebrew") //
        << QByteArray::fromHex("f9f4ef20e0ebec20f7f6fa20e2e6f820e1e8f2ed20e7f1e42c20e5e3e9") //
        << KEncodingProber::Universal << QByteArray("windows-1255");

    // Same "שפן אכל קצת גזר בטעם חסה, ודי", but using UTF-8
    QTest::addRow("utf-8 Hebrew") << QByteArray::fromHex( //
        "d7a9d7a4d79f20d790d79bd79c20d7a7d7a6d7aa20d792d7"
        "96d7a820d791d798d7a2d79d20d797d7a1d7942c20d795d7"
        "93d799") << //
        KEncodingProber::Universal << QByteArray("utf-8");

    // "Από χθες βαδίζω μαγικά ξύπνιε ψηλέ φωστήρα." - "Since yesterday I have been magically walking up finely."
    QTest::addRow("windows-1253 Greek") //
        << QByteArray::fromHex( //
               "c1f0fc20f7e8e5f220e2e1e4dfe6f920ece1e3e9eadc20ee"
               "fdf0ede9e520f8e7ebdd20f6f9f3f4def1e12e") //
        // both iso8859-7 and windows-1253 are fine, as the input is identical for both
        << KEncodingProber::Universal << QByteArray("iso-8859-7");

    QTest::addRow("utf-8 Greek") //
        << QByteArray::fromHex( //
               "ce91cf80cf8c20cf87ceb8ceb5cf8220ceb2ceb1ceb4ceaf"
               "ceb6cf8920cebcceb1ceb3ceb9cebaceac20cebecf8dcf80"
               "cebdceb9ceb520cf88ceb7cebbcead20cf86cf89cf83cf84"
               "ceaecf81ceb12e") //
        << KEncodingProber::Universal << QByteArray("utf-8");

    // binary data, just make sure we do not crash (cf. crash in bug #357341)
    const auto binaryData = QByteArray::fromBase64( //
        "4QEAAAAOAAAAgVBYVIp1X0cQSZ67QGBARKLmgwFdRqxVgwJbyCougwNVrEZdiARNdogFmAScBkph"
        "Y2sgQXVkaW9DRIEHK4JhWg0OvPK2SjYuwNZv1ogI/xOICf8TgxUZjO5WiREAnBJIZWxsbyB2MC41"
        "MGGIE1DD");
    QTest::addRow("binaryData") //
        << binaryData << KEncodingProber::Universal << QByteArray();

    QTest::addRow("BOM UTF-8") //
        << QByteArray("\xef\xbb\xbfZ", 4) // "<UTF-8 BOM>Z"
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("BOM UTF-16BE") //
        << QByteArray("\xfe\xff\x00Z", 4) // "<UTF-16BE BOM>Z"
        << KEncodingProber::Universal << QByteArray("utf-16be");
    QTest::addRow("BOM UTF-16LE") //
        << QByteArray("\xff\xfeZ\x00", 4) // "<UTF-16LE BOM>Z"
        << KEncodingProber::Universal << QByteArray("utf-16le");

    QTest::addRow("UTF-16BE Unicode") //
        << QByteArray("\x00\x0a\x00\xc4\x00\xd6", 6) // "\nÄÖ"
        << KEncodingProber::Unicode << QByteArray("utf-16be");
    QTest::addRow("UTF-16LE Unicode") //
        << QByteArray("\x0a\x00\xc4\x00\xd6\x00", 6) // "\nÄÖ"
        << KEncodingProber::Unicode << QByteArray("utf-16le");
    QTest::addRow("UTF-16BE Unicode definite 1") //
        << QByteArray("\x00\xdc\x00\x20", 4) // "Ü "
        << KEncodingProber::Unicode << QByteArray("utf-16be");
    QTest::addRow("UTF-16LE Unicode definite 1") //
        << QByteArray("\xdc\x00\x20\x00", 4) // "Ü "
        << KEncodingProber::Unicode << QByteArray("utf-16le");
    QTest::addRow("UTF-16BE Unicode definite 2") //
        << QByteArray("\xc4\x00\x2a\x00\x00\xdc", 6) // "Ä*<inv>" or "쐀⨀Ü"
        << KEncodingProber::Unicode << QByteArray("utf-16be");
    QTest::addRow("UTF-16LE Unicode definite 2") //
        << QByteArray("\x00\xc4\x00\x2a\xdc\x00", 6) // "Ä*<inv>" or "쐀⨀Ü"
        << KEncodingProber::Unicode << QByteArray("utf-16le");

    QTest::addRow("Konnichiwa UTF-8") //
        << QStringLiteral(u"こんにちは").toUtf8() //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("Konnichiwa UTF-16LE") //
        << QByteArray(asU16LEArray(u"こんにちは")) //
        << KEncodingProber::Universal << QByteArray("utf-16le");
    QTest::addRow("Konnichiwa UTF-16BE") //
        << QByteArray(asU16BEArray(u"こんにちは")) //
        << KEncodingProber::Universal << QByteArray("utf-16be");
    QTest::addRow("Konnichiwa ISO-2022-JP") //
        << QByteArray("\x1b$B$3$s$K$A$O\x1b(B") //
        << KEncodingProber::Universal << QByteArray("iso-2022-jp");
    QTest::addRow("Konnichiwa UTF-8 Unicode") //
        << QStringLiteral(u"こんにちは").toUtf8() //
        << KEncodingProber::Unicode << QByteArray("utf-8");
    QTest::addRow("Konnichiwa UTF-8 Japanese") //
        << QStringLiteral(u"こんにちは").toUtf8() //
        << KEncodingProber::Japanese << QByteArray("utf-8");
    QTest::addRow("Konnichiwa Shift-JIS") //
        << QByteArray::fromHex("82b1 82f1 82c9 82bf 82cd") //
        << KEncodingProber::Universal << QByteArray("shift_jis");
    QTest::addRow("Konnichiwa EUC-JP") //
        << QByteArray::fromHex("a4b3 a4f3 a4cb a4c1 a4cf") //
        << KEncodingProber::Universal << QByteArray("euc-jp");

    // From kde.org: "Explore the Internet with Plasma. Connect with colleagues, "
    //   "friends and family. Manage your files. Enjoy music and videos."
    constexpr char16_t plasmaJPText[] =
        u"Plasma を使ってインターネットを探索しましょう。同僚や友人、"
        "家族とつながりましょう。ファイルを管理しましょう。音楽や動画を楽しみましょう。";
    QTest::addRow("EnjoyPlasma Japanese UTF-8 Universal") //
        << QString(plasmaJPText).toUtf8() //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("EnjoyPlasma Japanese UTF-16LE Universal") //
        << QByteArray(asU16LEArray(plasmaJPText)) //
        << KEncodingProber::Universal << QByteArray("utf-16le");
    QTest::addRow("EnjoyPlasma Japanese UTF-16LE") //
        << QByteArray(asU16LEArray(plasmaJPText)) //
        << KEncodingProber::Korean << QByteArray("utf-16le");
    QTest::addRow("EnjoyPlasma Japanese UTF-16BE Universal") //
        << QByteArray(asU16BEArray(plasmaJPText)) //
        << KEncodingProber::Universal << QByteArray("utf-16be");
    QTest::addRow("EnjoyPlasma Japanese UTF-16BE") //
        << QByteArray(asU16BEArray(plasmaJPText)) //
        << KEncodingProber::Korean << QByteArray("utf-16be");
    auto plasmaJPTextIso2022 =
        "Plasma \x1b$B$r;H$C$F%$%s%?!<%M%C%H$rC5:w$7$^$7$g$&!#F"
        "1N=$dM'?M!\"2HB2$H$D$J$,$j$^$7$g$&!#%U%!%$%k$r4IM}$7$^"
        "$7$g$&!#2;3Z$dF02h$r3Z$7$_$^$7$g$&!#\x1b(B"_ba;
    QTest::addRow("EnjoyPlasma ISO-2022-JP") //
        << plasmaJPTextIso2022 //
        << KEncodingProber::Universal << QByteArray("iso-2022-jp");

    constexpr char16_t plasmaENText[] =
        u"Explore the Internet with Plasma. Connect with colleagues, "
        "friends and family. Manage your files. Enjoy music and videos.";
    QTest::addRow("ASCII codepoints UTF-8 Universal") //
        << QString(plasmaENText).toUtf8() //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("ASCII codepoints UTF-16LE") //
        << QByteArray(asU16LEArray(plasmaENText)) //
        << KEncodingProber::Unicode << QByteArray("utf-16le");
    QTest::addRow("ASCII codepoints UTF-16LE Universal") //
        << QByteArray(asU16LEArray(plasmaENText)) //
        << KEncodingProber::Universal << QByteArray("utf-16le");
    QTest::addRow("ASCII codepoints UTF-16BE") //
        << QByteArray(asU16BEArray(plasmaENText)) //
        << KEncodingProber::Unicode << QByteArray("utf-16be");
    QTest::addRow("ASCII codepoints UTF-16BE Universal") //
        << QByteArray(asU16BEArray(plasmaENText)) //
        << KEncodingProber::Universal << QByteArray("utf-16be");

    constexpr char16_t plasmaENShortText[] = u"Explore the Internet.";
    QTest::addRow("ASCII codepoints short UTF-8") //
        << QString(plasmaENShortText).toUtf8() //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("ASCII codepoints short UTF-16LE") //
        << QByteArray(asU16LEArray(plasmaENShortText)) //
        << KEncodingProber::Universal << QByteArray("utf-16le");
    QTest::addRow("ASCII codepoints short UTF-16BE") //
        << QByteArray(asU16BEArray(plasmaENShortText)) //
        << KEncodingProber::Universal << QByteArray("utf-16be");

    constexpr char16_t plasmaUAText[] =
        u"Програмне забезпечення KDE працює у NASA, CERN, електромобілях "
        "Mercedes, Steam Deck, вашому улюбленому YouTube, а також школах, "
        "урядах та офісах по всьому світу.";
    QTest::addRow("Plasma Ukrainian UTF-8") //
        << QString(plasmaUAText).toUtf8() //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("Plasma Ukrainian UTF-16LE") //
        << QByteArray(asU16LEArray(plasmaUAText)) //
        << KEncodingProber::Universal << QByteArray("utf-16le");
    QTest::addRow("Plasma Ukrainian UTF-16BE") //
        << QByteArray(asU16BEArray(plasmaUAText)) //
        << KEncodingProber::Universal << QByteArray("utf-16be");
    QTest::addRow("Plasma Ukrainian Windows-1251") << QByteArray::fromHex( //
        "cff0eee3f0e0ecede520e7e0e1e5e7efe5f7e5ededff204b444520eff0e0"
        "f6feba20f3204e4153412c204345524e2c20e5ebe5eaf2f0eeeceee1b3eb"
        "fff5204d657263656465732c20537465616d204465636b2c20e2e0f8eeec"
        "f320f3ebfee1ebe5edeeecf320596f75547562652c20e020f2e0eaeee620"
        "f8eaeeebe0f52c20f3f0ffe4e0f520f2e020eef4b3f1e0f520efee20e2f1"
        "fceeecf320f1e2b3f2f32e0a") << //
        KEncodingProber::Universal << QByteArray("windows-1251");

    // "<html><body>Это html файл и он имеет кодировку windows-1251/Latin1.</body></html>" --
    // "<html><body>This is an HTML file and it uses the Windows-1251/Latin1 encoding.</html>"
    QTest::addRow("KFileMetadata HTML Windows-1251") //
        << QByteArray::fromHex( //
               "3c68746d6c3e0a3c626f64793e0addf2ee2068746d6c20f4e0e9eb0ae820"
               "eeed20e8ece5e5f220eaeee4e8f0eee2eaf32077696e646f77732d313235"
               "312f4c6174696e312e0a3c2f626f64793e0a3c2f68746d6c3e0a")
        << KEncodingProber::Universal << QByteArray("windows-1251");

    constexpr char16_t plasmaZH_CNText[] =
        u"KDE 软件为 NASA、CERN、奔驰电动汽车、Steam Deck、网络主播、"
        "世界各地的学校、政府部门和企业办公室赋能。";
    QTest::addRow("Plasma ZH-CN UTF-8") //
        << QString(plasmaZH_CNText).toUtf8() //
        << KEncodingProber::Universal << QByteArray("utf-8");
    QTest::addRow("Plasma ZH-CN UTF-16LE") //
        << QByteArray(asU16LEArray(plasmaZH_CNText)) //
        << KEncodingProber::Universal << QByteArray("utf-16le");
    QTest::addRow("Plasma ZH-CN UTF-16BE") //
        << QByteArray(asU16BEArray(plasmaZH_CNText)) //
        << KEncodingProber::Universal << QByteArray("utf-16be");
}

void KEncodingProberTest::benchmarkProber()
{
    QFETCH(QByteArray, data);
    QFETCH(int, numBlocks);
    QFETCH(int, totalLength);

    QByteArray dataBlock;
    while (dataBlock.size() < totalLength / numBlocks) {
        dataBlock += data;
    }
    QCOMPARE_GE(dataBlock.size() * numBlocks, totalLength);

    QBENCHMARK {
        KEncodingProber ep(KEncodingProber::Universal);
        for (int i = 0; i < numBlocks; i++) {
            ep.feed(dataBlock);
        }
    }
}

void KEncodingProberTest::benchmarkProber_data()
{
    using namespace Qt::StringLiterals;

    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<int>("numBlocks");
    QTest::addColumn<int>("totalLength");

    auto plainAscii = "The quick brown fox jumps over the lazy dog. "_ba;
    auto win1252German = "Victor jagt zw\xf6lf Boxk\xe4mpfer quer \xfc\x62\x65r den gro\xdf\x65n Sylter Deich. "_ba;
    auto utf8CJK = QByteArray::fromHex("e998bfe5b094e58d91e696afe5b1b1e88489"); // 阿尔卑斯山脉
    auto big5 = QByteArray::fromHex("aefcafc7a6caa474a141a6b3ae65a444a46a");

    for (int len : {10000, 100000}) {
        for (int blocks : {1, 5, 10}) {
            QTest::addRow("Ascii %i/%i", len, blocks) << plainAscii << blocks << len;
            QTest::addRow("Windows-1252 German %i/%i", len, blocks) << win1252German << blocks << len;
            QTest::addRow("utf-8 CJK %i/%i", len, blocks) << utf8CJK << blocks << len;
            QTest::addRow("big5 %i/%i", len, blocks) << big5 << blocks << len;
        }
    }
}

QTEST_MAIN(KEncodingProberTest)

#include "kencodingprobertest.moc"
