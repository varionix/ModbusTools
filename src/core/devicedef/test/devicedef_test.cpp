// Standalone-Test fuer core_devicedef (nur QtCore/QtXml + mbcore, keine GUI).
// Aufruf: devicedef_test <pfad/zu/example.mbdev>
#include <QBuffer>
#include <QByteArray>
#include <QFile>
#include <QTemporaryDir>
#include <QTextStream>

#include "core_devicedef.h"

using namespace mbdef;

static int g_fail = 0;
static int g_count = 0;

#define CHECK(cond) do { g_count++; if (!(cond)) { g_fail++; \
    QTextStream(stderr) << "FAIL line " << __LINE__ << ": " << #cond << "\n"; } } while (0)

static RegisterDef reg(const QString &name, MemoryType m, int addr, RegisterType t, int len = 1)
{
    RegisterDef r;
    r.name = name;
    r.memory = m;
    r.address = static_cast<quint16>(addr);
    r.type = t;
    r.length = static_cast<quint16>(len);
    return r;
}

// gueltiges Beispiel-Device mit allen vom Standard abweichenden Einstellungen
static DeviceDef sample()
{
    DeviceDef d;
    d.name = QStringLiteral("Test");
    d.hasDefaultUnit = true;
    d.defaultUnit = 17;
    d.swapBytes = mb::SwapYes;
    d.registerOrder = mb::R3R2R1R0;
    d.byteArrayFormat = mb::UDec;
    d.byteArraySeparator = QStringLiteral("\t");
    d.stringLengthType = mb::FullLength;
    d.stringEncoding = QByteArray("ISO-8859-1");
    d.maxReadHoldingRegisters = 100;
    d.registers << reg("A", MemoryType::HoldingRegisters4x, 0, RegisterType::Float)
                << reg("B", MemoryType::HoldingRegisters4x, 2, RegisterType::UInt32)
                << reg("C", MemoryType::InputRegisters3x, 0, RegisterType::Double)
                << reg("Name", MemoryType::HoldingRegisters4x, 10, RegisterType::String, 8)
                << reg("Flag", MemoryType::Coils0x, 5, RegisterType::Bool);
    return d;
}

static QByteArray toXml(const DeviceDef &d, bool *ok = nullptr, QStringList *errs = nullptr)
{
    QBuffer b;
    b.open(QIODevice::WriteOnly);
    const bool r = DeviceFile::write(&b, d, errs);
    if (ok) *ok = r;
    return b.data();
}

static bool parse(const QByteArray &xml, DeviceDef &out, QStringList *errs = nullptr)
{
    QBuffer b;
    b.setData(xml);
    b.open(QIODevice::ReadOnly);
    return DeviceFile::read(&b, out, errs);
}

static bool hasError(const QStringList &l, const QString &part)
{
    for (const QString &s : l)
        if (s.contains(part, Qt::CaseInsensitive))
            return true;
    return false;
}

static void testValidate()
{
    CHECK(sample().validate().isEmpty());

    DeviceDef d = sample();
    d.registers << reg("Ueberlapp", MemoryType::HoldingRegisters4x, 1, RegisterType::UInt16); // A belegt 0..1
    CHECK(hasError(d.validate(), "overlaps"));

    d = sample();
    d.registers << reg("Anschluss", MemoryType::HoldingRegisters4x, 4, RegisterType::UInt16);  // B belegt 2..3
    CHECK(d.validate().isEmpty());                                   // direkt angrenzend ist ok

    d = sample();
    d.registers << reg("A", MemoryType::HoldingRegisters4x, 50, RegisterType::UInt16);
    CHECK(hasError(d.validate(), "duplicate"));

    d = sample();
    d.registers << reg("BadBool", MemoryType::HoldingRegisters4x, 60, RegisterType::Bool);
    CHECK(hasError(d.validate(), "only allowed in 0x/1x"));

    d = sample();
    d.registers << reg("BadWord", MemoryType::Coils0x, 9, RegisterType::UInt16);
    CHECK(hasError(d.validate(), "only allows type bool"));

    d = sample();
    d.registers << reg("TooHigh", MemoryType::HoldingRegisters4x, 65535, RegisterType::UInt32);
    CHECK(hasError(d.validate(), "exceeds 65536"));

    d = sample();
    d.registers << reg("Last", MemoryType::HoldingRegisters4x, 65535, RegisterType::UInt16);
    CHECK(d.validate().isEmpty());                                   // Adresse 65535 selbst ist gueltig

    d = sample();
    d.registers << reg("NoLen", MemoryType::HoldingRegisters4x, 70, RegisterType::String, 0);
    CHECK(hasError(d.validate(), "length must be"));

    d = sample();
    d.registers << reg("", MemoryType::HoldingRegisters4x, 80, RegisterType::UInt16);
    CHECK(hasError(d.validate(), "name is empty"));

    d = sample();
    d.name.clear();
    CHECK(hasError(d.validate(), "Device name is empty"));

    d = sample();
    d.maxWriteMultipleRegisters = 0;
    CHECK(hasError(d.validate(), "maxWriteMultipleRegisters"));

    // gleiche Adresse in verschiedenen Bereichen ist kein Konflikt (A: 4x/0, C: 3x/0)
    CHECK(sample().validate().isEmpty());
}

static void testHelpers()
{
    const DeviceDef d = sample();
    CHECK(d.derivedCount(MemoryType::HoldingRegisters4x) == 18);   // Name: 10 + 8
    CHECK(d.derivedCount(MemoryType::InputRegisters3x) == 4);      // Double: 4 Register
    CHECK(d.derivedCount(MemoryType::Coils0x) == 6);               // Flag bei 5
    CHECK(d.derivedCount(MemoryType::DiscreteInputs1x) == 0);

    CHECK(registerCount(reg("x", MemoryType::HoldingRegisters4x, 0, RegisterType::Int16)) == 1);
    CHECK(registerCount(reg("x", MemoryType::HoldingRegisters4x, 0, RegisterType::Float)) == 2);
    CHECK(registerCount(reg("x", MemoryType::HoldingRegisters4x, 0, RegisterType::UInt64)) == 4);
    CHECK(registerCount(reg("x", MemoryType::HoldingRegisters4x, 0, RegisterType::ByteArray, 7)) == 7);
    CHECK(registerCount(reg("x", MemoryType::Coils0x, 0, RegisterType::Bool)) == 1);

    CHECK(defaultFormat(RegisterType::Int16) == mb::Dec16);
    CHECK(defaultFormat(RegisterType::UInt32) == mb::UDec32);
    CHECK(defaultFormat(RegisterType::Float) == mb::Float);
    CHECK(defaultFormat(RegisterType::String) == mb::String);

    bool ok = false;
    CHECK(memoryTypeFromKey("3X", &ok) == MemoryType::InputRegisters3x && ok);
    memoryTypeFromKey("5x", &ok);
    CHECK(!ok);
    CHECK(registerTypeFromKey(" UInt16 ", &ok) == RegisterType::UInt16 && ok);
    registerTypeFromKey("float32", &ok);
    CHECK(!ok);
}

static void testRoundTrip()
{
    const DeviceDef a = sample();
    bool ok = false;
    QStringList errs;
    const QByteArray xml1 = toXml(a, &ok, &errs);
    CHECK(ok && errs.isEmpty());

    DeviceDef b;
    CHECK(parse(xml1, b, &errs));
    CHECK(b.name == a.name);
    CHECK(b.hasDefaultUnit && b.defaultUnit == 17);
    CHECK(b.swapBytes == mb::SwapYes);
    CHECK(b.registerOrder == mb::R3R2R1R0);
    CHECK(b.byteArrayFormat == mb::UDec);
    CHECK(b.byteArraySeparator == QStringLiteral("\t"));
    CHECK(b.stringLengthType == mb::FullLength);
    CHECK(b.stringEncoding == QByteArray("ISO-8859-1"));
    CHECK(b.maxReadHoldingRegisters == 100);
    CHECK(b.registers.count() == a.registers.count());
    CHECK(b.registers.at(3).type == RegisterType::String && b.registers.at(3).length == 8);

    const QByteArray xml2 = toXml(b, &ok);
    CHECK(ok && xml1 == xml2);   // Schreiben -> Lesen -> Schreiben ist stabil

    // Separator Leerzeichen steht als "\s" im File
    DeviceDef c = sample();
    c.byteArraySeparator = QStringLiteral(" ");
    CHECK(toXml(c).contains("byteArraySeparator=\"\\s\""));

    // ohne Default-Unit wird kein Element geschrieben
    DeviceDef n = sample();
    n.hasDefaultUnit = false;
    CHECK(!toXml(n).contains("defaultUnit"));
}

static void testReadErrors()
{
    DeviceDef out;
    QStringList e;

    CHECK(!parse("<other/>", out, &e) && hasError(e, "root element"));
    e.clear();
    CHECK(!parse("<mbdevice><name>x</name></mbdevice>", out, &e) && hasError(e, "schema"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"2\"><name>x</name></mbdevice>", out, &e) && hasError(e, "unsupported schema"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"></mbdevice>", out, &e) && hasError(e, "missing <name>"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><foo/></mbdevice>", out, &e) && hasError(e, "unexpected element 'foo'"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><data swapBytes=\"Nope\"/></mbdevice>", out, &e) && hasError(e, "swapBytes"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><data bogus=\"1\"/></mbdevice>", out, &e) && hasError(e, "unknown attribute"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><registers><register name=\"r\" memory=\"4x\" address=\"0\" type=\"float32\"/></registers></mbdevice>", out, &e)
          && hasError(e, "'type'"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><registers><register name=\"r\" memory=\"4x\" address=\"70000\" type=\"uint16\"/></registers></mbdevice>", out, &e)
          && hasError(e, "'address'"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><registers><register name=\"r\" memory=\"4x\" type=\"uint16\"/></registers></mbdevice>", out, &e)
          && hasError(e, "needs valid"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><limits><maxReadCoils>abc</maxReadCoils></limits></mbdevice>", out, &e)
          && hasError(e, "maxReadCoils"));
    e.clear();
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name>", out, &e));          // abgeschnitten
    e.clear();
    // semantisch ungueltig: ueberlappende Register werden beim Laden abgelehnt
    CHECK(!parse("<mbdevice schema=\"1\"><name>x</name><registers>"
                 "<register name=\"a\" memory=\"4x\" address=\"0\" type=\"float\"/>"
                 "<register name=\"b\" memory=\"4x\" address=\"1\" type=\"uint16\"/>"
                 "</registers></mbdevice>", out, &e) && hasError(e, "overlaps"));

    // minimales gueltiges File: alles andere bekommt Standardwerte
    e.clear();
    CHECK(parse("<mbdevice schema=\"1\"><name>x</name></mbdevice>", out, &e));
    CHECK(out.maxReadHoldingRegisters == 125 && out.registers.isEmpty() && !out.hasDefaultUnit);
}

static void testFiles(const QString &examplePath)
{
    DeviceDef d;
    QStringList e;
    const bool loaded = DeviceFile::load(examplePath, d, &e);
    CHECK(loaded);
    if (!e.isEmpty())
        QTextStream(stderr) << e.join("\n") << "\n";
    if (!loaded)
        return;   // ohne geladenes Beispiel sind die folgenden Pruefungen sinnlos
    CHECK(d.name == QStringLiteral("Druckfuehler"));
    CHECK(d.registers.count() == 5);
    CHECK(d.hasDefaultUnit && d.defaultUnit == 1);
    CHECK(d.registers.at(2).comment == QStringLiteral("Regelsollwert"));
    CHECK(d.derivedCount(MemoryType::HoldingRegisters4x) == 108);   // Seriennr: 100 + 8

    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString p = dir.filePath(QStringLiteral("x.") + QLatin1String(DeviceFile::Extension));

    e.clear();
    CHECK(DeviceFile::save(p, d, &e) && QFile::exists(p));
    DeviceDef d2;
    CHECK(DeviceFile::load(p, d2, &e));
    CHECK(toXml(d) == toXml(d2));

    // ungueltiges Device wird nicht gespeichert, bestehende Datei bleibt unveraendert
    QFile f1(p);
    f1.open(QIODevice::ReadOnly);
    const QByteArray before = f1.readAll();
    f1.close();

    DeviceDef bad = d;
    bad.registers << reg("Dup", MemoryType::HoldingRegisters4x, 0, RegisterType::UInt16);
    e.clear();
    CHECK(!DeviceFile::save(p, bad, &e) && !e.isEmpty());

    QFile f2(p);
    f2.open(QIODevice::ReadOnly);
    CHECK(before == f2.readAll());

    CHECK(!DeviceFile::load(dir.filePath("gibt-es-nicht.mbdev"), d2, &e));
}

int main(int argc, char **argv)
{
    testValidate();
    testHelpers();
    testRoundTrip();
    testReadErrors();
    testFiles(argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("example.mbdev"));

    QTextStream(stdout) << g_count << " checks, " << g_fail << " failed\n";
    return g_fail ? 1 : 0;
}
