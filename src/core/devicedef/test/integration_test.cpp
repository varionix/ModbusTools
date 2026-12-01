// Integrationspruefung: mbCoreDevice <-> DeviceDef <-> .mbdev und Projekt-XML (<registers>).
// Laeuft gegen die gebaute libmbcore (siehe run_integration.sh).
#include <cstdio>

#include <QBuffer>
#include <QCoreApplication>
#include <QTemporaryDir>

#include <project/core_device.h>
#include <project/core_dom.h>

static int g_fail = 0, g_n = 0;
#define CHECK(c) do { ++g_n; if (!(c)) { ++g_fail; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static mbdef::RegisterDef reg(const char *n, mbdef::MemoryType m, quint16 a, mbdef::RegisterType t, quint16 len = 1)
{
    mbdef::RegisterDef r;
    r.name = QString::fromLatin1(n); r.memory = m; r.address = a; r.type = t; r.length = len;
    return r;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    mbdef::DeviceDef def;
    def.name = QStringLiteral("Druckfuehler");
    def.hasDefaultUnit = true;
    def.defaultUnit = 7;
    def.swapBytes = mb::SwapYes;
    def.registerOrder = mb::R3R2R1R0;
    def.maxReadHoldingRegisters = 100;
    def.registers << reg("Druck", mbdef::MemoryType::InputRegisters3x, 0, mbdef::RegisterType::Float)
                  << reg("Name", mbdef::MemoryType::HoldingRegisters4x, 10, mbdef::RegisterType::String, 8);

    // 1) Geraet <-> DeviceDef
    // Absichtlich nicht geloescht: mbCoreDevice::m_stat wird erst von den Unterklassen angelegt,
    // ~mbCoreDevice() loescht aber einen nicht initialisierten Zeiger (bestehender Mangel, nicht Teil dieser Aenderung).
    mbCoreDevice &dev = *new mbCoreDevice;
    CHECK(dev.setDeviceDef(def));
    CHECK(dev.registers().size() == 2);
    CHECK(dev.swapBytes() == mb::SwapYes);
    CHECK(dev.maxReadHoldingRegisters() == 100);
    mbdef::DeviceDef back = dev.deviceDef();
    CHECK(back.name == def.name);
    CHECK(back.registers.size() == 2 && back.registers[1].length == 8);
    CHECK(back.registerOrder == mb::R3R2R1R0);

    // ungueltige Definition wird abgelehnt und aendert nichts
    mbdef::DeviceDef bad = def;
    bad.registers << reg("Druck", mbdef::MemoryType::InputRegisters3x, 5, mbdef::RegisterType::UInt16); // Name doppelt
    CHECK(!dev.setDeviceDef(bad));
    CHECK(dev.registers().size() == 2);

    // 2) .mbdev Datei
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath("d.mbdev");
    QStringList errs;
    CHECK(mbdef::DeviceFile::save(path, dev.deviceDef(), &errs));
    mbdef::DeviceDef loaded;
    CHECK(mbdef::DeviceFile::load(path, loaded, &errs));
    CHECK(loaded.registers.size() == 2 && loaded.maxReadHoldingRegisters == 100);

    // 3) Projekt-XML: <registers> wird geschrieben und wieder gelesen
    mbCoreDomDevice dom;
    dom.setSettings(dev.settings());
    dom.setRegisters(dev.registers());
    QByteArray xml;
    {
        QBuffer buf(&xml);
        buf.open(QIODevice::WriteOnly);
        mbCoreXmlStreamWriter w(&buf);
        w.writeStartDocument();
        dom.write(w);
        w.writeEndDocument();
    }
    CHECK(xml.contains("<registers>"));
    CHECK(xml.contains("name=\"Druck\""));

    mbCoreDomDevice dom2;
    {
        QBuffer buf(&xml);
        buf.open(QIODevice::ReadOnly);
        mbCoreXmlStreamReader r(&buf);
        while (!r.atEnd() && r.readNext() != QXmlStreamReader::StartElement) {}
        dom2.read(r);
        CHECK(!r.hasError());
    }
    CHECK(dom2.registers().size() == 2);
    CHECK(dom2.registers()[0].type == mbdef::RegisterType::Float);
    CHECK(dom2.registers()[1].length == 8);
    CHECK(dom2.name() == QStringLiteral("Druckfuehler"));

    // 4) altes XML ohne <registers> bleibt lesbar
    QByteArray old = "<?xml version=\"1.0\"?><device><name>Alt</name><maxReadCoils>100</maxReadCoils></device>";
    mbCoreDomDevice dom3;
    {
        QBuffer buf(&old);
        buf.open(QIODevice::ReadOnly);
        mbCoreXmlStreamReader r(&buf);
        while (!r.atEnd() && r.readNext() != QXmlStreamReader::StartElement) {}
        dom3.read(r);
    }
    CHECK(dom3.registers().isEmpty());
    CHECK(dom3.name() == QStringLiteral("Alt"));

    std::printf("%d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
