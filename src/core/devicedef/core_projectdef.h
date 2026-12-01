// ENTWURF: Projektebene. Das Device-File (core_devicedef.h) bleibt fuer Client und Server identisch;
// alles, was nur eine Seite braucht, liegt hier im Projekt.
//
// Projekt = Ports + Device-Bindings + Ansichten (+ beim Server die Simulations-Einstellungen).
#ifndef CORE_PROJECTDEF_H
#define CORE_PROJECTDEF_H

#include <QString>
#include <QList>

#include <mbcore.h>

#include "core_devicedef.h"
#include "core_portdef.h"

namespace mbdef {

// ---------------------------------------------------------------------------------
// Nur Server: Simulationsverhalten eines gebundenen Devices
// (heute im Server-Device-Dialog: Settings + Advanced "Exception Status")
// ---------------------------------------------------------------------------------
struct ServerDeviceSettings
{
    QString deviceName;            // Verweis auf DeviceDef::name

    bool    saveData        = false;   // "Save data"
    bool    readOnly        = false;   // "Read Only"
    quint32 delayMs         = 0;       // "Delay (msec)"
    int     exceptionStatusAddress = 0;// "Exception Status"

    // Skripte (Init/Loop/Final)
    bool    enableScript    = false;
    QString scriptInit;
    QString scriptLoop;
    QString scriptFinal;

    // Speichergroesse: Standard = aus der Registerliste abgeleitet (hoechste Adresse + Laenge).
    // Nur wenn ein Wert >= 0 gesetzt ist, ueberschreibt er die abgeleitete Groesse.
    int     count0xOverride = -1;
    int     count1xOverride = -1;
    int     count3xOverride = -1;
    int     count4xOverride = -1;
};

// ---------------------------------------------------------------------------------
// Ansicht (Client: Datenliste, Server: Watch-Liste)
// Ein Eintrag zeigt auf ein Register des Devices und darf das Anzeigeformat ueberschreiben.
// VORSCHLAG: Swap und Register order sind pro Eintrag NICHT ueberschreibbar, sie gelten wie im Device.
// ---------------------------------------------------------------------------------
struct ViewItemDef
{
    QString deviceName;            // Binding/Device
    QString registerName;          // Verweis auf RegisterDef::name; leer = freie Adresse

    // freie Adresse (nur genutzt wenn registerName leer)
    MemoryType memory  = MemoryType::HoldingRegisters4x;
    quint16    address = 0;

    // Darstellung: Standard = defaultFormat(RegisterDef::type). Hier optional ueberschrieben, z.B. UInt16
    // als Hex oder zwei UInt16-Register als Float. Die Ansicht nutzt mb::Format (Typ + Zahlenbasis).
    bool       hasFormatOverride = false;
    mb::Format formatOverride    = mb::UDec16;

    // nur Client
    quint32    period = 0;
};

struct ViewDef
{
    QString              name;
    QList<ViewItemDef>   items;
};

} // namespace mbdef

#endif // CORE_PROJECTDEF_H
