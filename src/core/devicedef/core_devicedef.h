// ENTWURF: gemeinsame Device-Beschreibung fuer Client und Server (Core-Bibliothek)
//
// Regeln:
//  - reiner Datentyp, kein QObject, kein Client-/Server-Wissen
//  - enthaelt NUR das Geraet: Name, Registerliste, Datentypen, Order, Blockgrenzen, Default-Unit
//  - enthaelt KEINEN Transport (Port, Timeouts, Broadcast) -> siehe core_portdef.h
//  - Laufzeit (Periode, Status, Statistik, Speicher, Skripte) bleibt in Client/Server
//
// Typen aus mbcore.h (mb::Format, mb::SwapData, ...) sind aus core_device.h /
// client_dataview.h uebernommen; ihre Werte wurden NICHT geprueft.
#ifndef CORE_DEVICEDEF_H
#define CORE_DEVICEDEF_H

#include <QString>
#include <QList>
#include <QStringList>

#include <mbcore.h>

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

// Ein Register (oder eine Registergruppe) des Geraets.
struct RegisterDef
{
    QString      name;        // Bezeichnung, im Device eindeutig
    MemoryType   memory   = MemoryType::HoldingRegisters4x;
    quint16      address  = 0;          // 0-basiert (Darstellung 1-basiert/IEC macht die GUI)
    mb::Format   format;                // Datentyp, uebernommen aus bestehendem mb::Format
    quint16      length   = 1;          // nur fuer String/ByteArray: Anzahl Register
    QString      unit;                  // optional, z.B. "mbar"
    QString      comment;               // optional
};

// Das Geraet als Ganzes.
struct DeviceDef
{
    int      schemaVersion = 1;
    QString  name;

    // optional: Werks-Unit. Die Projekt-Bindung darf sie ueberschreiben.
    bool     hasDefaultUnit = false;
    quint8   defaultUnit    = 1;

    // Eigenschaften des Geraets (heute in mbCoreDevice::m_settingsCore)
    quint16  maxReadCoils              = 2000;  // Zahlenwerte = Platzhalter, aus Defaults uebernehmen
    quint16  maxReadDiscreteInputs     = 2000;
    quint16  maxReadHoldingRegisters   = 125;
    quint16  maxReadInputRegisters     = 125;
    quint16  maxWriteMultipleCoils     = 1968;
    quint16  maxWriteMultipleRegisters = 123;

    mb::SwapData         swapBytes;
    mb::RegisterOrder    registerOrder;
    mb::DigitalFormat    byteArrayFormat;
    QString              byteArraySeparator;
    mb::StringLengthType stringLengthType;
    mb::StringEncoding   stringEncoding;

    QList<RegisterDef>   registers;

    // Prueft: eindeutige Namen, gueltige Adressen, keine Ueberlappung im selben Bereich.
    // Rueckgabe: leere Liste = ok.
    QStringList validate() const;
};

// Laden/Speichern der Device-Datei. Beide Programme nutzen genau diese Klasse.
class DeviceFile
{
public:
    static constexpr const char *Extension = "mbdev";   // Vorschlag

    static bool load(const QString &path, DeviceDef &out, QStringList *errors = nullptr);
    static bool save(const QString &path, const DeviceDef &def, QStringList *errors = nullptr);
};

} // namespace mbdef

#endif // CORE_DEVICEDEF_H
