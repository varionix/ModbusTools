// ENTWURF: Port-/Verbindungsbeschreibung (Projektebene, NICHT im Device-File)
//
// Felder entsprechen den beiden Dialogen "Edit Port" (Tab Settings + Advanced)
// und den Feldern in mbCorePort. Ein TCP-Port hat keine Baudrate und umgekehrt:
// die Felder sind pro Transportgruppe getrennt.
#ifndef CORE_PORTDEF_H
#define CORE_PORTDEF_H

#include <QString>

#include <mbcore.h>   // Modbus::ProtocolType, StopBits, Parity, FlowControl (wie in core_port.h)

namespace mbdef {

// RTU, ASCII (seriell)
struct SerialSettings
{
    QString              serialPortName;
    qint32               baudRate    = 9600;
    qint8                dataBits    = 8;
    Modbus::Parity       parity;                 // Default "No"
    Modbus::StopBits     stopBits;               // Default 1
    Modbus::FlowControl  flowControl;            // Default "No"
    quint32              timeoutFirstByte = 1000; // ms, Dialog-Default
    quint32              timeoutInterByte = 50;   // ms, Dialog-Default
};

// TCP, UDP und die "RTU/ASCII over TCP/UDP"-Varianten
struct NetSettings
{
    QString  host;
    quint16  port    = 502;     // Platzhalter, Default aus bestehendem Code uebernehmen
    quint32  timeout = 3000;    // ms, Platzhalter
};

struct PortDef
{
    // allgemein
    QString               name;
    Modbus::ProtocolType  type;
    bool                  broadcastEnabled = true;   // "Enable Broadcast for 0-unit address"

    SerialSettings        serial;   // gueltig, wenn isSerial(type)
    NetSettings           net;      // gueltig, wenn !isSerial(type)
};

// Hilfsfunktion: nur RTU und ASCII sind seriell. Implementierung gegen die
// tatsaechlichen Enum-Werte von Modbus::ProtocolType schreiben.
bool isSerial(Modbus::ProtocolType type);

// Projektebene: welches Device haengt an welchem Port mit welcher Unit.
// Ersetzt die zwei heutigen Mechanismen (Client: portName-String, Server: mbServerDeviceRef).
struct DeviceBinding
{
    QString deviceName;
    QString portName;
    quint8  unit = 1;       // ueberschreibt DeviceDef::defaultUnit
};

} // namespace mbdef

#endif // CORE_PORTDEF_H
