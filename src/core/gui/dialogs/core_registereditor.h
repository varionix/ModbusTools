/*
    Modbus Tools (fork)

    Editor widget for the register list of a device (see devicedef/core_devicedef.h).

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef CORE_REGISTEREDITOR_H
#define CORE_REGISTEREDITOR_H

#include <QWidget>

#include <devicedef/core_devicedef.h>

class QTableWidget;
class QLabel;
class QPushButton;

// Table editor for QList<mbdef::RegisterDef>. Addresses are 0-based, as in the device file.
// Shows validation problems live (same rules as DeviceDef::validate()).
class MBTOOLS_EXPORT mbCoreRegisterEditor : public QWidget
{
public:
    explicit mbCoreRegisterEditor(QWidget *parent = nullptr);

    QList<mbdef::RegisterDef> registers() const;
    void setRegisters(const QList<mbdef::RegisterDef> &registers);

    // Problems of the current list (empty = ok).
    QStringList validate() const;

private:
    void addRow(const mbdef::RegisterDef &r);
    mbdef::RegisterDef rowRegister(int row) const;
    void updateRowState(int row);
    void updateValidation();
    int rowOf(QObject *widget) const;
    void addNew();
    void removeSelected();
    void moveSelected(int delta);

private:
    QTableWidget *m_table;
    QLabel       *m_lblState;
    QPushButton  *m_btnAdd;
    QPushButton  *m_btnRemove;
    QPushButton  *m_btnUp;
    QPushButton  *m_btnDown;
    bool          m_loading;
};

#endif // CORE_REGISTEREDITOR_H
