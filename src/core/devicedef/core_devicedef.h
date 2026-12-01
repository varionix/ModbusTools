// ENTWURF: gemeinsame Device-Beschreibung fuer Client und Server (Core-Bibliothek)
//
// Regeln:
//  - reiner Datentyp, kein QObject, kein Client-/Server-Wissen
//  - enthaelt NUR das Geraet: Name, Registerliste, Datentypen, Order, Blockgrenzen, Default-Unit
//  - enthaelt KEINEN Transport (Port, Timeouts, Broadcast) -> siehe core_portdef.h
//  - Laufzeit (Periode, Status, Statistik, Speicher, Skripte) bleibt in Client/Server
//
// Datentyp vs. Darstellung: mb::Format mischt beides (Dec16/UDec16/Hex16 sind alle 16 Bit).
// Das Device-File speichert nur den Datentyp (RegisterType). Die Darstellung (mb::Format)
// waehlt die Ansicht, siehe core_projectdef.h.
#ifndef CORE_DEVICEDEF_H
#define CORE_DEVICEDEF_H

#include <QByteArray>
#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>

#include <mbcore.h>

class QIODevice;
class QXmlStreamReader;
class QXmlStreamWriter;

namespace mbdef {

// Modbus-Speicherbereich. 1x und 3x sind schreibgeschuetzt (wie mbClientDataViewItem::isReadOnly).
enum class MemoryType
{
    Coils0x,              // 0x  RW, bool
    DiscreteInputs1x,     // 1x  RO, bool
    InputRegisters3x,     // 3x  RO, 16 bit
    HoldingRegisters4x    // 4x  RW, 16 bit
};

inline bool isReadOnly(MemoryType t)
{
    return t == MemoryType::DiscreteInputs1x || t == MemoryType::InputRegisters3x;
}

inline bool isBitMemory(MemoryType t)
{
    return t == MemoryType::Coils0x || t == MemoryType::DiscreteInputs1x;
}

// Datentyp eines Registers. Bool nur in 0x/1x, alle anderen nur in 3x/4x.
enum class RegisterType
{
    Bool,
    Int16, UInt16,
    Int32, UInt32,
    Int64, UInt64,
    Float,       // 32 bit, 2 Register
    Double,      // 64 bit, 4 Register
    ByteArray,   // Laenge in Registern (RegisterDef::length)
    String       // Laenge in Registern (RegisterDef::length)
};

// Schluessel fuer das File: "0x","1x","3x","4x" bzw. "bool","int16","uint16",... (klein geschrieben)
MBTOOLS_EXPORT QString memoryTypeKey(MemoryType t);
MBTOOLS_EXPORT MemoryType memoryTypeFromKey(const QString &key, bool *ok = nullptr);
MBTOOLS_EXPORT QString registerTypeKey(RegisterType t);
MBTOOLS_EXPORT RegisterType registerTypeFromKey(const QString &key, bool *ok = nullptr);

// Ein Register (oder eine Registergruppe) des Geraets.
struct RegisterDef
{
    QString      name;        // Bezeichnung, im Device eindeutig
    MemoryType   memory   = MemoryType::HoldingRegisters4x;
    quint16      address  = 0;          // 0-basiert (Darstellung 1-basiert/IEC macht die GUI)
    RegisterType type     = RegisterType::UInt16;
    quint16      length   = 1;          // nur fuer ByteArray/String: Anzahl Register
    QString      unit;                  // optional, z.B. "mbar"
    QString      comment;               // optional
};

// Anzahl belegter Adressen: Bit-Bereiche immer 1, sonst aus Datentyp bzw. length.
MBTOOLS_EXPORT int registerCount(const RegisterDef &r);

// Standard-Anzeigeformat zu einem Datentyp (Int16 -> Dec16, UInt16 -> UDec16, Float -> Float, ...).
MBTOOLS_EXPORT mb::Format defaultFormat(RegisterType t);

// Das Geraet als Ganzes.
struct MBTOOLS_EXPORT DeviceDef
{
    static constexpr int CurrentSchemaVersion = 1;

    int      schemaVersion = CurrentSchemaVersion;
    QString  name;

    // optional: Werks-Unit. Die Projekt-Bindung darf sie ueberschreiben.
    bool     hasDefaultUnit = false;
    quint8   defaultUnit    = 1;

    // Eigenschaften des Geraets (heute in mbCoreDevice::m_settingsCore).
    // Standardwerte = mbCoreDevice::Defaults.
    quint16  maxReadCoils              = 2000;
    quint16  maxReadDiscreteInputs     = 2000;
    quint16  maxReadHoldingRegisters   = 125;
    quint16  maxReadInputRegisters     = 125;
    quint16  maxWriteMultipleCoils     = 1968;
    quint16  maxWriteMultipleRegisters = 123;

    mb::SwapData         swapBytes          = mb::SwapNo;
    mb::RegisterOrder    registerOrder      = mb::R0R1R2R3;
    mb::DigitalFormat    byteArrayFormat    = mb::Hex;
    QString              byteArraySeparator = QStringLiteral(" ");   // echtes Zeichen; im File als Escape ("\s")
    mb::StringLengthType stringLengthType   = mb::ZeroEnded;
    mb::StringEncoding   stringEncoding     = QByteArray("UTF-8");

    QList<RegisterDef>   registers;

    // Prueft: Name, Limits > 0, eindeutige Registernamen, Typ passt zum Bereich, Adressbereich
    // (<= 65536), keine Ueberlappung im selben Bereich.
    // Rueckgabe: leere Liste = ok.
    QStringList validate() const;

    // Speichergroesse pro Bereich, aus der Registerliste abgeleitet:
    // hoechste (Adresse + Anzahl); 0 wenn der Bereich leer ist. Beim Server: Standard fuer Count 0x..4x.
    int derivedCount(MemoryType t) const;
};

// <registers>-Element (Reader steht auf dem Start-Tag, danach auf dessen Ende).
// Fehler werden mit Zeilennummer an errs angehaengt; out wird nur ohne neue Fehler gesetzt.
MBTOOLS_EXPORT bool readRegisters(QXmlStreamReader &xml, QList<RegisterDef> &out, QStringList &errs);
MBTOOLS_EXPORT void writeRegisters(QXmlStreamWriter &xml, const QList<RegisterDef> &registers);

// Laden/Speichern der Device-Datei. Beide Programme nutzen genau diese Klasse.
// load() liefert nur gueltige Devices (ruft validate() auf), save() schreibt nur gueltige.
class MBTOOLS_EXPORT DeviceFile
{
public:
    static constexpr const char *Extension = "mbdev";   // Vorschlag

    static bool load(const QString &path, DeviceDef &out, QStringList *errors = nullptr);
    static bool save(const QString &path, const DeviceDef &def, QStringList *errors = nullptr);

    static bool read(QIODevice *io, DeviceDef &out, QStringList *errors = nullptr);
    static bool write(QIODevice *io, const DeviceDef &def, QStringList *errors = nullptr);
};

} // namespace mbdef

Q_DECLARE_METATYPE(QList<mbdef::RegisterDef>)

#endif // CORE_DEVICEDEF_H
