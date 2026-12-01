// ENTWURF: Port-/Verbindungsbeschreibung (Projektebene, NICHT im Device-File)
//
// Felder entsprechen den beiden Dialogen "Edit Port" (Tab Settings + Advanced)
// und den Feldern in mbCorePort. Ein TCP-Port hat keine Baudrate und umgekehrt:
// die Felder sind pro Transportgruppe getrennt.
#ifndef CORE_PORTDEF_H
#define CORE_PORTDEF_H

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <mbcore.h>   // Modbus::ProtocolType, StopBits, Parity, FlowControl (wie in core_port.h)

namespace mbdef {

// RTU, ASCII (seriell)
struct SerialSettings
{
    QString              serialPortName;
    qint32               baudRate         = 9600;
    qint8                dataBits         = 8;
    Modbus::Parity       parity           = Modbus::NoParity;
    Modbus::StopBits     stopBits         = Modbus::OneStop;
    Modbus::FlowControl  flowControl      = Modbus::NoFlowControl;
    quint32              timeoutFirstByte = 1000; // ms
    quint32              timeoutInterByte = 50;   // ms
};

// TCP, UDP und die "RTU/ASCII over TCP/UDP"-Varianten
struct NetSettings
{
    QString  host;              // Client: Zieladresse; Server: Bind-Adresse (leer = alle)
    quint16  port           = 502;
    quint32  timeout        = 3000;   // ms
    quint32  maxConnections = 10;     // nur Server
};

struct MBTOOLS_EXPORT PortDef
{
    // allgemein
    QString               name;
    Modbus::ProtocolType  type = Modbus::TCP;
    bool                  broadcastEnabled = true;   // "Enable Broadcast for 0-unit address"

    SerialSettings        serial;   // gueltig, wenn isSerial(type)
    NetSettings           net;      // gueltig, wenn !isSerial(type)

    // leere Liste = ok. Prueft nur die Gruppe, die zum Typ gehoert.
    QStringList validate() const;
};

// Nur ASC und RTU sind seriell; TCP, UDP und die "over TCP/UDP"-Varianten laufen ueber das Netz.
MBTOOLS_EXPORT bool isSerial(Modbus::ProtocolType type);

// Projektebene: welches Device haengt an welchem Port unter welchen Units.
// Gleiche Form wie heute der Server (mbServerDeviceRef: Port + Device + Unit-Liste);
// der Client nutzt genau eine Unit. Eine leere Liste bedeutet: DeviceDef::defaultUnit.
struct DeviceBinding
{
    QString        deviceName;
    QString        portName;
    QList<quint8>  units;
};

// Pruefung der Bindings gegen die vorhandenen Device- und Portnamen:
// beide Namen muessen existieren, und dieselbe Unit darf an einem Port nicht zu zwei Devices gehoeren.
// Ohne eigene Unit zaehlt defaultUnit des Devices (defaultUnits: Device-Name -> Default-Unit).
MBTOOLS_EXPORT QStringList validateBindings(const QList<DeviceBinding> &bindings,
                                            const QStringList &deviceNames,
                                            const QStringList &portNames,
                                            const QHash<QString, quint8> &defaultUnits = QHash<QString, quint8>());

} // namespace mbdef

#endif // CORE_PORTDEF_H
