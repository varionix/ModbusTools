// Integrationspruefung: mbCoreDevice <-> DeviceDef <-> .mbdev und Projekt-XML (<registers>).
// Laeuft gegen die gebaute libmbcore (siehe run_integration.sh).
#include <cstdio>

#include <QBuffer>
#include <QApplication>
#include <QComboBox>
#include <QTableWidget>
#include <QPixmap>
#include <QTemporaryDir>

#include <gui/dialogs/core_registereditor.h>
#include <project/core_device.h>
#include <project/core_port.h>
#include <project/core_dataview.h>
#include <core_global.h>
#include <project/core_dom.h>

static int g_fail = 0, g_n = 0;
#define CHECK(c) do { ++g_n; if (!(c)) { ++g_fail; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static mbdef::RegisterDef reg(const char *n, mbdef::MemoryType m, quint16 a, mbdef::RegisterType t, quint16 len = 1)
{
    mbdef::RegisterDef r;
    r.name = QString::fromLatin1(n); r.memory = m; r.address = a; r.type = t; r.length = len;
    return r;
}

namespace {
struct TestItem : mbCoreDataViewItem
{
    QVariant value() const override { return QVariant(); }
    void setValue(const QVariant &) override {}
};
struct TestPort : mbCorePort
{
    QString extendedName() const override { return name(); }
};
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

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

    // 5) Register-Editor
    {
        mbCoreRegisterEditor ed;
        ed.setRegisters(def.registers);
        CHECK(ed.registers().size() == 2);
        CHECK(ed.registers()[0].type == mbdef::RegisterType::Float);
        CHECK(ed.registers()[1].type == mbdef::RegisterType::String && ed.registers()[1].length == 8);
        CHECK(ed.registers()[1].address == 10 && ed.registers()[1].memory == mbdef::MemoryType::HoldingRegisters4x);
        CHECK(ed.validate().isEmpty());

        // Bit-Bereich erzwingt Bool
        QTableWidget *t = ed.findChild<QTableWidget *>();
        CHECK(t && t->rowCount() == 2);
        QComboBox *area = static_cast<QComboBox *>(t->cellWidget(0, 1));
        area->setCurrentIndex(0); // 0x Coils
        CHECK(ed.registers()[0].memory == mbdef::MemoryType::Coils0x);
        CHECK(ed.registers()[0].type == mbdef::RegisterType::Bool);
        CHECK(ed.validate().isEmpty());

        // doppelter Name wird gemeldet
        QList<mbdef::RegisterDef> dup = def.registers;
        dup[1].name = dup[0].name;
        ed.setRegisters(dup);
        CHECK(!ed.validate().isEmpty());

        // ungueltige Liste darf nicht durch den Editor "repariert" werden
        CHECK(ed.registers()[1].name == dup[0].name);

        ed.setRegisters(def.registers);
        ed.resize(900, 300);
        ed.show();
        ed.grab().save("/tmp/registereditor.png");
    }

    // 6) Port-Definition und Bindings
    {
        CHECK(mbdef::isSerial(Modbus::RTU) && mbdef::isSerial(Modbus::ASC));
        CHECK(!mbdef::isSerial(Modbus::TCP) && !mbdef::isSerial(Modbus::UDP));
        CHECK(!mbdef::isSerial(Modbus::RTUvTCP) && !mbdef::isSerial(Modbus::ASCvUDP));

        mbCorePort *port = new TestPort; // wie oben: nicht geloescht
        mbdef::PortDef pd = port->portDef();
        pd.name = QStringLiteral("COM-Bus");
        pd.type = Modbus::RTU;
        pd.serial.serialPortName = QStringLiteral("/dev/ttyUSB0");
        pd.serial.baudRate = 19200;
        pd.serial.parity = Modbus::EvenParity;
        pd.serial.timeoutFirstByte = 1000;
        pd.serial.timeoutInterByte = 50;
        pd.broadcastEnabled = false;
        CHECK(pd.validate().isEmpty());
        CHECK(port->setPortDef(pd));
        CHECK(port->name() == QStringLiteral("COM-Bus"));
        CHECK(port->baudRate() == 19200 && port->parity() == Modbus::EvenParity);
        CHECK(port->timeoutFirstByte() == 1000 && port->timeoutInterByte() == 50);
        CHECK(!port->isBroadcastEnabled());
        mbdef::PortDef back2 = port->portDef();
        CHECK(back2.type == Modbus::RTU && back2.serial.serialPortName == pd.serial.serialPortName);

        mbdef::PortDef bad2 = pd;
        bad2.serial.serialPortName.clear();
        CHECK(!bad2.validate().isEmpty());
        CHECK(!port->setPortDef(bad2));
        CHECK(port->baudRate() == 19200); // unveraendert

        mbdef::PortDef net;
        net.name = QStringLiteral("LAN");
        net.type = Modbus::TCP;
        net.net.host = QStringLiteral("192.168.1.10");
        CHECK(net.validate().isEmpty());
        net.net.port = 0;
        CHECK(!net.validate().isEmpty());
        // seriell ungueltig, aber Typ TCP: nur Netz-Gruppe wird geprueft
        net.net.port = 502;
        net.serial.baudRate = -1;
        CHECK(net.validate().isEmpty());

        QList<mbdef::DeviceBinding> b;
        b << mbdef::DeviceBinding{ "A", "COM-Bus", { 1 } }
          << mbdef::DeviceBinding{ "B", "COM-Bus", { 2, 3 } }
          << mbdef::DeviceBinding{ "A", "LAN", {} };
        const QStringList devs = { "A", "B" }, ports = { "COM-Bus", "LAN" };
        CHECK(mbdef::validateBindings(b, devs, ports).isEmpty());

        QList<mbdef::DeviceBinding> clash = b;
        clash << mbdef::DeviceBinding{ "B", "COM-Bus", { 1 } };   // Unit 1 gehoert schon A
        CHECK(!mbdef::validateBindings(clash, devs, ports).isEmpty());

        QList<mbdef::DeviceBinding> unknown = b;
        unknown << mbdef::DeviceBinding{ "X", "LAN", { 5 } } << mbdef::DeviceBinding{ "A", "Nix", { 5 } };
        CHECK(mbdef::validateBindings(unknown, devs, ports).size() == 2);

        // ohne eigene Unit zaehlt die Default-Unit des Devices
        QList<mbdef::DeviceBinding> def2;
        def2 << mbdef::DeviceBinding{ "A", "LAN", {} } << mbdef::DeviceBinding{ "B", "LAN", {} };
        CHECK(!mbdef::validateBindings(def2, devs, ports).isEmpty());           // beide Unit 1
        QHash<QString, quint8> du; du["A"] = 1; du["B"] = 2;
        CHECK(mbdef::validateBindings(def2, devs, ports, du).isEmpty());
    }

    // 7) Datenansicht-Eintrag aus Register
    {
        mbCoreDataViewItem *item = new TestItem; // wie oben: nicht geloescht
        item->setRegister(def.registers[0]); // Druck: 3x, Adresse 0, Float, Unit leer
        CHECK(item->addressType() == Modbus::Memory_3x && item->addressOffset() == 0);
        CHECK(item->format() == mb::Float);
        CHECK(item->comment() == QStringLiteral("Druck"));
        CHECK(item->length() == 2); // Float = 2 Register

        mbdef::RegisterDef str = def.registers[1]; // Name: 4x, Adresse 10, String, 8 Register
        str.unit = QStringLiteral("txt");
        item->setRegister(str);
        CHECK(item->addressType() == Modbus::Memory_4x && item->addressOffset() == 10);
        CHECK(item->format() == mb::String);
        CHECK(item->variableLength() == 16); // Bytes
        CHECK(item->length() == 8);          // wieder 8 Register
        CHECK(item->comment() == QStringLiteral("Name [txt]"));

        mbdef::RegisterDef coil = reg("Flag", mbdef::MemoryType::Coils0x, 5, mbdef::RegisterType::Bool);
        item->setRegister(coil);
        CHECK(item->addressType() == Modbus::Memory_0x && item->addressOffset() == 5);
        CHECK(item->format() == mb::Bool && item->length() == 1);

        // Swap/Order folgen dem Device (nur der Wert "Default" tut das)
        CHECK(item->swapBytes() == mb::DefaultSwapData);
        CHECK(item->registerOrder() == mb::DefaultRegisterOrder);
        item->setDeviceCore(&dev); // dev: Swap Yes, R3R2R1R0, siehe oben
        CHECK(mb::getSwapBytes(&dev, item->swapBytes()) == mb::SwapYes);
        CHECK(mb::getRegisterOrder(&dev, item->registerOrder()) == mb::R3R2R1R0);
        dev.setSwapBytes(mb::SwapNo);
        CHECK(mb::getSwapBytes(&dev, item->swapBytes()) == mb::SwapNo); // folgt spaeteren Aenderungen
    }

    std::printf("%d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
