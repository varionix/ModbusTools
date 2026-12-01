#include "core_devicedef.h"

#include <algorithm>

#include <QFile>
#include <QHash>
#include <QIODevice>
#include <QSaveFile>
#include <QSet>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace mbdef {

// -----------------------------------------------------------------------------
// keys
// -----------------------------------------------------------------------------

static const char *const g_memoryKeys[] = { "0x", "1x", "3x", "4x" };

static const char *const g_typeKeys[] = {
    "bool", "int16", "uint16", "int32", "uint32", "int64", "uint64",
    "float", "double", "bytearray", "string"
};

QString memoryTypeKey(MemoryType t)
{
    return QString::fromLatin1(g_memoryKeys[static_cast<int>(t)]);
}

MemoryType memoryTypeFromKey(const QString &key, bool *ok)
{
    const QString k = key.trimmed().toLower();
    for (int i = 0; i < 4; i++)
    {
        if (k == QLatin1String(g_memoryKeys[i]))
        {
            if (ok) *ok = true;
            return static_cast<MemoryType>(i);
        }
    }
    if (ok) *ok = false;
    return MemoryType::HoldingRegisters4x;
}

QString registerTypeKey(RegisterType t)
{
    return QString::fromLatin1(g_typeKeys[static_cast<int>(t)]);
}

RegisterType registerTypeFromKey(const QString &key, bool *ok)
{
    const QString k = key.trimmed().toLower();
    const int n = static_cast<int>(sizeof(g_typeKeys) / sizeof(g_typeKeys[0]));
    for (int i = 0; i < n; i++)
    {
        if (k == QLatin1String(g_typeKeys[i]))
        {
            if (ok) *ok = true;
            return static_cast<RegisterType>(i);
        }
    }
    if (ok) *ok = false;
    return RegisterType::UInt16;
}

// -----------------------------------------------------------------------------
// register helpers
// -----------------------------------------------------------------------------

int registerCount(const RegisterDef &r)
{
    if (isBitMemory(r.memory))
        return 1;
    switch (r.type)
    {
    case RegisterType::Bool:
    case RegisterType::Int16:
    case RegisterType::UInt16:
        return 1;
    case RegisterType::Int32:
    case RegisterType::UInt32:
    case RegisterType::Float:
        return 2;
    case RegisterType::Int64:
    case RegisterType::UInt64:
    case RegisterType::Double:
        return 4;
    case RegisterType::ByteArray:
    case RegisterType::String:
        return r.length;
    }
    return 1;
}

mb::Format defaultFormat(RegisterType t)
{
    switch (t)
    {
    case RegisterType::Bool     : return mb::Bool;
    case RegisterType::Int16    : return mb::Dec16;
    case RegisterType::UInt16   : return mb::UDec16;
    case RegisterType::Int32    : return mb::Dec32;
    case RegisterType::UInt32   : return mb::UDec32;
    case RegisterType::Int64    : return mb::Dec64;
    case RegisterType::UInt64   : return mb::UDec64;
    case RegisterType::Float    : return mb::Float;
    case RegisterType::Double   : return mb::Double;
    case RegisterType::ByteArray: return mb::ByteArray;
    case RegisterType::String   : return mb::String;
    }
    return mb::UDec16;
}

// -----------------------------------------------------------------------------
// DeviceDef
// -----------------------------------------------------------------------------

QStringList DeviceDef::validate() const
{
    QStringList e;

    if (name.trimmed().isEmpty())
        e << QStringLiteral("Device name is empty");

    if (maxReadCoils == 0              ) e << QStringLiteral("maxReadCoils must be > 0");
    if (maxReadDiscreteInputs == 0     ) e << QStringLiteral("maxReadDiscreteInputs must be > 0");
    if (maxReadHoldingRegisters == 0   ) e << QStringLiteral("maxReadHoldingRegisters must be > 0");
    if (maxReadInputRegisters == 0     ) e << QStringLiteral("maxReadInputRegisters must be > 0");
    if (maxWriteMultipleCoils == 0     ) e << QStringLiteral("maxWriteMultipleCoils must be > 0");
    if (maxWriteMultipleRegisters == 0 ) e << QStringLiteral("maxWriteMultipleRegisters must be > 0");

    struct Span { int start; int end; QString name; };
    QList<Span> spans[4];
    QSet<QString> names;

    for (int i = 0; i < registers.count(); i++)
    {
        const RegisterDef &r = registers.at(i);
        const QString who = r.name.isEmpty() ? QStringLiteral("Register #%1").arg(i + 1)
                                             : QStringLiteral("Register '%1'").arg(r.name);

        if (r.name.trimmed().isEmpty())
            e << QStringLiteral("%1: name is empty").arg(who);
        else if (names.contains(r.name))
            e << QStringLiteral("%1: duplicate name").arg(who);
        names.insert(r.name);

        const bool bitArea = isBitMemory(r.memory);
        if (bitArea && r.type != RegisterType::Bool)
            e << QStringLiteral("%1: area %2 only allows type bool").arg(who, memoryTypeKey(r.memory));
        if (!bitArea && r.type == RegisterType::Bool)
            e << QStringLiteral("%1: type bool is only allowed in 0x/1x").arg(who);

        if ((r.type == RegisterType::ByteArray || r.type == RegisterType::String) && r.length < 1)
            e << QStringLiteral("%1: length must be >= 1").arg(who);

        const int count = registerCount(r);
        const int end = static_cast<int>(r.address) + count;
        if (end > 65536)
            e << QStringLiteral("%1: address range %2..%3 exceeds 65536").arg(who).arg(r.address).arg(end - 1);

        Span s;
        s.start = r.address;
        s.end = end;
        s.name = who;
        spans[static_cast<int>(r.memory)].append(s);
    }

    for (int m = 0; m < 4; m++)
    {
        QList<Span> &list = spans[m];
        std::sort(list.begin(), list.end(), [](const Span &a, const Span &b) { return a.start < b.start; });
        for (int i = 1; i < list.count(); i++)
        {
            if (list.at(i).start < list.at(i - 1).end)
                e << QStringLiteral("%1 overlaps %2 in area %3")
                         .arg(list.at(i).name, list.at(i - 1).name, memoryTypeKey(static_cast<MemoryType>(m)));
        }
    }

    return e;
}

int DeviceDef::derivedCount(MemoryType t) const
{
    int max = 0;
    for (const RegisterDef &r : registers)
    {
        if (r.memory != t)
            continue;
        const int end = static_cast<int>(r.address) + registerCount(r);
        if (end > max)
            max = end;
    }
    return max;
}

// -----------------------------------------------------------------------------
// file: XML
// -----------------------------------------------------------------------------

static const char *const g_tagRoot       = "mbdevice";
static const char *const g_tagName       = "name";
static const char *const g_tagUnit       = "defaultUnit";
static const char *const g_tagLimits     = "limits";
static const char *const g_tagData       = "data";
static const char *const g_tagRegisters  = "registers";
static const char *const g_tagRegister   = "register";

namespace {

void addError(QStringList *errors, const QString &text)
{
    if (errors)
        errors->append(text);
}

bool parseUInt(const QString &s, uint max, uint &out)
{
    bool ok;
    const uint v = s.trimmed().toUInt(&ok);
    if (!ok || v > max)
        return false;
    out = v;
    return true;
}

// liest den Text eines Elements ohne Kinder
QString elementText(QXmlStreamReader &xml)
{
    return xml.readElementText(QXmlStreamReader::ErrorOnUnexpectedElement);
}

} // namespace

bool DeviceFile::write(QIODevice *io, const DeviceDef &def, QStringList *errors)
{
    const QStringList invalid = def.validate();
    if (!invalid.isEmpty())
    {
        if (errors)
            errors->append(invalid);
        return false;
    }

    QXmlStreamWriter xml(io);
    xml.setAutoFormatting(true);
    xml.setAutoFormattingIndent(2);
    xml.writeStartDocument();

    xml.writeStartElement(g_tagRoot);
    xml.writeAttribute(QStringLiteral("schema"), QString::number(def.schemaVersion));

    xml.writeTextElement(g_tagName, def.name);
    if (def.hasDefaultUnit)
        xml.writeTextElement(g_tagUnit, QString::number(def.defaultUnit));

    xml.writeStartElement(g_tagLimits);
    xml.writeTextElement(QStringLiteral("maxReadCoils"             ), QString::number(def.maxReadCoils));
    xml.writeTextElement(QStringLiteral("maxReadDiscreteInputs"    ), QString::number(def.maxReadDiscreteInputs));
    xml.writeTextElement(QStringLiteral("maxReadHoldingRegisters"  ), QString::number(def.maxReadHoldingRegisters));
    xml.writeTextElement(QStringLiteral("maxReadInputRegisters"    ), QString::number(def.maxReadInputRegisters));
    xml.writeTextElement(QStringLiteral("maxWriteMultipleCoils"    ), QString::number(def.maxWriteMultipleCoils));
    xml.writeTextElement(QStringLiteral("maxWriteMultipleRegisters"), QString::number(def.maxWriteMultipleRegisters));
    xml.writeEndElement(); // limits

    xml.writeStartElement(g_tagData);
    xml.writeAttribute(QStringLiteral("swapBytes"         ), mb::enumSwapDataKey(def.swapBytes));
    xml.writeAttribute(QStringLiteral("registerOrder"     ), mb::enumRegisterOrderKey(def.registerOrder));
    xml.writeAttribute(QStringLiteral("byteArrayFormat"   ), mb::enumDigitalFormatKey(def.byteArrayFormat));
    xml.writeAttribute(QStringLiteral("byteArraySeparator"), mb::makeEscapeSequnces(def.byteArraySeparator));
    xml.writeAttribute(QStringLiteral("stringLengthType"  ), mb::enumStringLengthTypeKey(def.stringLengthType));
    xml.writeAttribute(QStringLiteral("stringEncoding"    ), mb::fromStringEncoding(def.stringEncoding));
    xml.writeEndElement(); // data

    xml.writeStartElement(g_tagRegisters);
    for (const RegisterDef &r : def.registers)
    {
        xml.writeStartElement(g_tagRegister);
        xml.writeAttribute(QStringLiteral("name"   ), r.name);
        xml.writeAttribute(QStringLiteral("memory" ), memoryTypeKey(r.memory));
        xml.writeAttribute(QStringLiteral("address"), QString::number(r.address));
        xml.writeAttribute(QStringLiteral("type"   ), registerTypeKey(r.type));
        if (r.type == RegisterType::ByteArray || r.type == RegisterType::String)
            xml.writeAttribute(QStringLiteral("length"), QString::number(r.length));
        if (!r.unit.isEmpty())
            xml.writeAttribute(QStringLiteral("unit"), r.unit);
        if (!r.comment.isEmpty())
            xml.writeAttribute(QStringLiteral("comment"), r.comment);
        xml.writeEndElement(); // register
    }
    xml.writeEndElement(); // registers

    xml.writeEndElement(); // mbdevice
    xml.writeEndDocument();

    if (xml.hasError())
    {
        addError(errors, QStringLiteral("XML write error"));
        return false;
    }
    return true;
}

bool DeviceFile::read(QIODevice *io, DeviceDef &out, QStringList *errors)
{
    QXmlStreamReader xml(io);
    DeviceDef def;
    QStringList errs;
    bool rootFound = false;
    bool nameFound = false;

    auto err = [&](const QString &text) {
        errs << QStringLiteral("line %1: %2").arg(xml.lineNumber()).arg(text);
    };

    while (!xml.atEnd() && !xml.hasError())
    {
        if (xml.readNext() != QXmlStreamReader::StartElement)
            continue;

        if (rootFound)
        {
            err(QStringLiteral("unexpected element '%1'").arg(xml.name().toString()));
            xml.skipCurrentElement();
            continue;
        }

        if (xml.name() != QLatin1String(g_tagRoot))
        {
            err(QStringLiteral("root element must be '%1', found '%2'").arg(QLatin1String(g_tagRoot), xml.name().toString()));
            break;
        }
        rootFound = true;

        // schema
        const QString schemaStr = xml.attributes().value(QStringLiteral("schema")).toString();
        uint schema = 0;
        if (!parseUInt(schemaStr, 1000000, schema) || schema < 1)
        {
            err(QStringLiteral("missing or invalid schema attribute"));
            break;
        }
        if (static_cast<int>(schema) > DeviceDef::CurrentSchemaVersion)
        {
            err(QStringLiteral("unsupported schema version %1 (supported: up to %2)").arg(schema).arg(DeviceDef::CurrentSchemaVersion));
            break;
        }
        def.schemaVersion = static_cast<int>(schema);

        // root children
        while (xml.readNextStartElement())
        {
            const QString tag = xml.name().toString();

            if (tag == QLatin1String(g_tagName))
            {
                def.name = elementText(xml);
                nameFound = true;
            }
            else if (tag == QLatin1String(g_tagUnit))
            {
                uint v;
                if (parseUInt(elementText(xml), 255, v))
                {
                    def.hasDefaultUnit = true;
                    def.defaultUnit = static_cast<quint8>(v);
                }
                else
                    err(QStringLiteral("defaultUnit must be 0..255"));
            }
            else if (tag == QLatin1String(g_tagLimits))
            {
                while (xml.readNextStartElement())
                {
                    const QString key = xml.name().toString();
                    uint v = 0;
                    const bool ok = parseUInt(elementText(xml), 65535, v);
                    quint16 *dst = nullptr;
                    if      (key == QLatin1String("maxReadCoils"             )) dst = &def.maxReadCoils;
                    else if (key == QLatin1String("maxReadDiscreteInputs"    )) dst = &def.maxReadDiscreteInputs;
                    else if (key == QLatin1String("maxReadHoldingRegisters"  )) dst = &def.maxReadHoldingRegisters;
                    else if (key == QLatin1String("maxReadInputRegisters"    )) dst = &def.maxReadInputRegisters;
                    else if (key == QLatin1String("maxWriteMultipleCoils"    )) dst = &def.maxWriteMultipleCoils;
                    else if (key == QLatin1String("maxWriteMultipleRegisters")) dst = &def.maxWriteMultipleRegisters;

                    if (!dst)
                        err(QStringLiteral("unknown limit '%1'").arg(key));
                    else if (!ok)
                        err(QStringLiteral("limit '%1' must be 0..65535").arg(key));
                    else
                        *dst = static_cast<quint16>(v);
                }
            }
            else if (tag == QLatin1String(g_tagData))
            {
                const QXmlStreamAttributes a = xml.attributes();
                for (const QXmlStreamAttribute &attr : a)
                {
                    const QString key = attr.name().toString();
                    const QString val = attr.value().toString();
                    bool ok = true;

                    if (key == QLatin1String("swapBytes"))
                    {
                        def.swapBytes = mb::enumSwapDataValue(val, &ok);
                        if (ok && def.swapBytes == mb::DefaultSwapData) ok = false;
                    }
                    else if (key == QLatin1String("registerOrder"))
                    {
                        def.registerOrder = mb::enumRegisterOrderValue(val, &ok);
                        if (ok && def.registerOrder == mb::DefaultRegisterOrder) ok = false;
                    }
                    else if (key == QLatin1String("byteArrayFormat"))
                    {
                        def.byteArrayFormat = mb::enumDigitalFormatValue(val, &ok);
                        if (ok && def.byteArrayFormat == mb::DefaultDigitalFormat) ok = false;
                    }
                    else if (key == QLatin1String("byteArraySeparator"))
                        def.byteArraySeparator = mb::resolveEscapeSequnces(val);
                    else if (key == QLatin1String("stringLengthType"))
                    {
                        def.stringLengthType = mb::enumStringLengthTypeValue(val, &ok);
                        if (ok && def.stringLengthType == mb::DefaultStringLengthType) ok = false;
                    }
                    else if (key == QLatin1String("stringEncoding"))
                    {
                        if (val.trimmed().isEmpty())
                            ok = false;
                        else
                            def.stringEncoding = mb::toStringEncoding(val);
                    }
                    else
                    {
                        err(QStringLiteral("unknown attribute '%1' in <data>").arg(key));
                        continue;
                    }
                    if (!ok)
                        err(QStringLiteral("invalid value '%1' for '%2'").arg(val, key));
                }
                xml.skipCurrentElement();
            }
            else if (tag == QLatin1String(g_tagRegisters))
            {
                while (xml.readNextStartElement())
                {
                    if (xml.name() != QLatin1String(g_tagRegister))
                    {
                        err(QStringLiteral("unexpected element '%1' in <registers>").arg(xml.name().toString()));
                        xml.skipCurrentElement();
                        continue;
                    }

                    RegisterDef r;
                    bool hasName = false, hasMemory = false, hasAddress = false, hasType = false;
                    const QXmlStreamAttributes a = xml.attributes();
                    for (const QXmlStreamAttribute &attr : a)
                    {
                        const QString key = attr.name().toString();
                        const QString val = attr.value().toString();
                        bool ok = true;
                        uint v = 0;

                        if (key == QLatin1String("name"))
                        {
                            r.name = val;
                            hasName = true;
                        }
                        else if (key == QLatin1String("memory"))
                        {
                            r.memory = memoryTypeFromKey(val, &ok);
                            hasMemory = ok;
                        }
                        else if (key == QLatin1String("address"))
                        {
                            ok = parseUInt(val, 65535, v);
                            if (ok) r.address = static_cast<quint16>(v);
                            hasAddress = ok;
                        }
                        else if (key == QLatin1String("type"))
                        {
                            r.type = registerTypeFromKey(val, &ok);
                            hasType = ok;
                        }
                        else if (key == QLatin1String("length"))
                        {
                            ok = parseUInt(val, 65535, v);
                            if (ok) r.length = static_cast<quint16>(v);
                        }
                        else if (key == QLatin1String("unit"))
                            r.unit = val;
                        else if (key == QLatin1String("comment"))
                            r.comment = val;
                        else
                        {
                            err(QStringLiteral("unknown attribute '%1' in <register>").arg(key));
                            continue;
                        }
                        if (!ok)
                            err(QStringLiteral("invalid value '%1' for '%2'").arg(val, key));
                    }
                    if (!hasName || !hasMemory || !hasAddress || !hasType)
                        err(QStringLiteral("<register> needs valid name, memory, address and type"));
                    else
                        def.registers.append(r);
                    xml.skipCurrentElement();
                }
            }
            else
            {
                err(QStringLiteral("unexpected element '%1'").arg(tag));
                xml.skipCurrentElement();
            }
        }
    }

    if (xml.hasError())
        errs << QStringLiteral("line %1: %2").arg(xml.lineNumber()).arg(xml.errorString());
    if (!rootFound && errs.isEmpty())
        errs << QStringLiteral("no <%1> element found").arg(QLatin1String(g_tagRoot));
    if (rootFound && !nameFound)
        errs << QStringLiteral("missing <name>");

    if (errs.isEmpty())
        errs << def.validate();

    if (!errs.isEmpty())
    {
        if (errors)
            errors->append(errs);
        return false;
    }

    out = def;
    return true;
}

bool DeviceFile::load(const QString &path, DeviceDef &out, QStringList *errors)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
    {
        addError(errors, QStringLiteral("cannot open '%1': %2").arg(path, f.errorString()));
        return false;
    }
    return read(&f, out, errors);
}

bool DeviceFile::save(const QString &path, const DeviceDef &def, QStringList *errors)
{
    QSaveFile f(path);   // atomar: Zieldatei bleibt bei Fehler unveraendert
    if (!f.open(QIODevice::WriteOnly))
    {
        addError(errors, QStringLiteral("cannot write '%1': %2").arg(path, f.errorString()));
        return false;
    }
    if (!write(&f, def, errors))
    {
        f.cancelWriting();
        return false;
    }
    if (!f.commit())
    {
        addError(errors, QStringLiteral("cannot write '%1': %2").arg(path, f.errorString()));
        return false;
    }
    return true;
}

} // namespace mbdef
