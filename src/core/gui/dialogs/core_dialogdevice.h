/*
    Modbus Tools

    Created: 2023
    Author: Serhii Marchuk, https://github.com/serhmarch

    Copyright (C) 2023  Serhii Marchuk

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.

*/
#ifndef CORE_DIALOGDEVICE_H
#define CORE_DIALOGDEVICE_H

#include "core_dialogedit.h"

class QLineEdit;
class QSpinBox;
class QComboBox;
class QDialogButtonBox;
class QTabWidget;
class mbCoreRegisterEditor;

class MBTOOLS_EXPORT mbCoreDialogDevice : public mbCoreDialogEdit
{
public:
    struct MBTOOLS_EXPORT Strings : public mbCoreDialogEdit::Strings
    {
        const QString title;
        const QString cachePrefix;
        const QString registers; // key of the register list (QList<mbdef::RegisterDef>) in the settings passed to/from the dialog
        Strings();
        static const Strings &instance();
    };

public:
    mbCoreDialogDevice(QWidget *parent = nullptr);

protected:
    void initializeBaseUi();
    // Adds the "Registers" tab (register list editor) to tabs at index.
    void initializeRegisterEditor(QTabWidget *tabs, int index);
    void accept() override;

public:
    MBSETTINGS cachedSettings() const override;
    void setCachedSettings(const MBSETTINGS &m) override;

public:
    MBSETTINGS getSettings(const MBSETTINGS &settings = MBSETTINGS(), const QString &title = QString()) override;

protected:
    virtual void fillForm(const MBSETTINGS& params);
    virtual void fillData(MBSETTINGS& params) const;

protected:
    struct
    {
        QLineEdit        *lnName                     ;
        QSpinBox         *spMaxReadCoils             ;
        QSpinBox         *spMaxReadDiscreteInputs    ;
        QSpinBox         *spMaxReadHoldingRegisters  ;
        QSpinBox         *spMaxReadInputRegisters    ;
        QSpinBox         *spMaxWriteMultipleCoils    ;
        QSpinBox         *spMaxWriteMultipleRegisters;
        QComboBox        *cmbSwapBytes               ;
        QComboBox        *cmbRegisterOrder           ;
        QComboBox        *cmbByteArrayFormat         ;
        QLineEdit        *lnByteArraySeparator       ;
        QComboBox        *cmbStringLengthType        ;
        QComboBox        *cmbStringEncoding          ;
        QDialogButtonBox *buttonBox                  ;
        mbCoreRegisterEditor *registerEditor         ;
    } m_ui;
};

#endif // CORE_DIALOGDEVICE_H
