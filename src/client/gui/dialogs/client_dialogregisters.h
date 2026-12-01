/*
    Modbus Tools (fork)

    Dialog: choose a device and some of its registers to create data view items from.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef CLIENT_DIALOGREGISTERS_H
#define CLIENT_DIALOGREGISTERS_H

#include <QList>

#include <devicedef/core_devicedef.h>

class QWidget;
class mbClientDevice;

class mbClientDialogRegisters
{
public:
    // Only devices that have registers are offered. Returns false if cancelled or nothing selected.
    // device: in = preselected device (may be nullptr), out = chosen device.
    static bool getRegisters(QWidget *parent,
                             const QList<mbClientDevice*> &devices,
                             mbClientDevice *&device,
                             QList<mbdef::RegisterDef> &selected);
};

#endif // CLIENT_DIALOGREGISTERS_H
