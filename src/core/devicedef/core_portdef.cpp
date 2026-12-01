#include "core_portdef.h"

#include <QSet>

namespace mbdef {

bool isSerial(Modbus::ProtocolType type)
{
    return type == Modbus::ASC || type == Modbus::RTU;
}

QStringList PortDef::validate() const
{
    QStringList e;
    if (name.trimmed().isEmpty())
        e << QStringLiteral("port name is empty");

    if (isSerial(type))
    {
        if (serial.serialPortName.trimmed().isEmpty())
            e << QStringLiteral("serial port name is empty");
        if (serial.baudRate <= 0)
            e << QStringLiteral("baud rate must be > 0");
        if (serial.dataBits < 5 || serial.dataBits > 8)
            e << QStringLiteral("data bits must be 5..8");
        if (serial.timeoutFirstByte == 0)
            e << QStringLiteral("timeout first byte must be > 0");
        if (serial.timeoutInterByte == 0)
            e << QStringLiteral("timeout inter byte must be > 0");
    }
    else
    {
        if (net.port == 0)
            e << QStringLiteral("network port must be > 0");
        if (net.timeout == 0)
            e << QStringLiteral("timeout must be > 0");
        if (net.maxConnections == 0)
            e << QStringLiteral("max connections must be > 0");
    }
    return e;
}

QStringList validateBindings(const QList<DeviceBinding> &bindings,
                             const QStringList &deviceNames,
                             const QStringList &portNames,
                             const QHash<QString, quint8> &defaultUnits)
{
    QStringList e;
    // (port, unit) -> device
    QHash<QString, QString> used;

    for (const DeviceBinding &b : bindings)
    {
        bool ok = true;
        if (!deviceNames.contains(b.deviceName))
        {
            e << QStringLiteral("binding refers to unknown device '%1'").arg(b.deviceName);
            ok = false;
        }
        if (!portNames.contains(b.portName))
        {
            e << QStringLiteral("binding refers to unknown port '%1'").arg(b.portName);
            ok = false;
        }
        if (!ok)
            continue;

        QList<quint8> units = b.units;
        if (units.isEmpty())
            units.append(defaultUnits.value(b.deviceName, 1));

        for (quint8 u : units)
        {
            const QString key = QStringLiteral("%1\n%2").arg(b.portName).arg(u);
            const auto it = used.constFind(key);
            if (it != used.constEnd() && it.value() != b.deviceName)
                e << QStringLiteral("unit %1 on port '%2' is used by '%3' and '%4'")
                         .arg(u).arg(b.portName, it.value(), b.deviceName);
            else
                used.insert(key, b.deviceName);
        }
    }
    return e;
}

} // namespace mbdef
