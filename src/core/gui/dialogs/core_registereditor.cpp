/*
    Modbus Tools (fork)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "core_registereditor.h"

#include <algorithm>

#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

enum Column { ColName, ColArea, ColAddress, ColType, ColLength, ColUnit, ColComment, ColCount };

const int MemoryTypeCount   = 4;
const int RegisterTypeCount = 11;

QString areaText(mbdef::MemoryType t)
{
    switch (t)
    {
    case mbdef::MemoryType::Coils0x:          return QStringLiteral("0x Coils");
    case mbdef::MemoryType::DiscreteInputs1x: return QStringLiteral("1x Discrete Inputs");
    case mbdef::MemoryType::InputRegisters3x: return QStringLiteral("3x Input Registers");
    case mbdef::MemoryType::HoldingRegisters4x: return QStringLiteral("4x Holding Registers");
    }
    return QString();
}

} // namespace

mbCoreRegisterEditor::mbCoreRegisterEditor(QWidget *parent) :
    QWidget(parent),
    m_loading(false)
{
    m_table = new QTableWidget(0, ColCount, this);
    m_table->setHorizontalHeaderLabels({ tr("Name"), tr("Area"), tr("Address"), tr("Type"),
                                         tr("Length"), tr("Unit"), tr("Comment") });
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeaderItem(ColAddress)->setToolTip(tr("0-based address, as stored in the device file"));
    m_table->horizontalHeaderItem(ColLength)->setToolTip(tr("Number of registers, only for byteArray and string"));
    m_table->setColumnWidth(ColName,    150);
    m_table->setColumnWidth(ColArea,    170);
    m_table->setColumnWidth(ColAddress, 130);
    m_table->setColumnWidth(ColType,     90);
    m_table->setColumnWidth(ColLength,  100);
    m_table->setColumnWidth(ColUnit,     70);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->verticalHeader()->setVisible(false);

    m_btnAdd    = new QPushButton(tr("Add"), this);
    m_btnRemove = new QPushButton(tr("Remove"), this);
    m_btnUp     = new QPushButton(tr("Up"), this);
    m_btnDown   = new QPushButton(tr("Down"), this);

    m_lblState = new QLabel(this);
    m_lblState->setWordWrap(true);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(m_btnAdd);
    buttons->addWidget(m_btnRemove);
    buttons->addWidget(m_btnUp);
    buttons->addWidget(m_btnDown);
    buttons->addStretch(1);

    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->addLayout(buttons);
    lay->addWidget(m_table, 1);
    lay->addWidget(m_lblState);

    connect(m_btnAdd,    &QPushButton::clicked, this, [this]() { addNew(); });
    connect(m_btnRemove, &QPushButton::clicked, this, [this]() { removeSelected(); });
    connect(m_btnUp,     &QPushButton::clicked, this, [this]() { moveSelected(-1); });
    connect(m_btnDown,   &QPushButton::clicked, this, [this]() { moveSelected(+1); });
    connect(m_table, &QTableWidget::itemChanged, this, [this]() { if (!m_loading) updateValidation(); });

    updateValidation();
}

QList<mbdef::RegisterDef> mbCoreRegisterEditor::registers() const
{
    QList<mbdef::RegisterDef> list;
    for (int row = 0; row < m_table->rowCount(); ++row)
        list.append(rowRegister(row));
    return list;
}

void mbCoreRegisterEditor::setRegisters(const QList<mbdef::RegisterDef> &registers)
{
    m_loading = true;
    m_table->setRowCount(0);
    for (const mbdef::RegisterDef &r : registers)
        addRow(r);
    m_loading = false;
    updateValidation();
}

QStringList mbCoreRegisterEditor::validate() const
{
    mbdef::DeviceDef d;
    d.name = QStringLiteral("device"); // only the register list is checked here
    d.registers = registers();
    return d.validate();
}

int mbCoreRegisterEditor::rowOf(QObject *widget) const
{
    for (int row = 0; row < m_table->rowCount(); ++row)
        for (int col : { int(ColArea), int(ColAddress), int(ColType), int(ColLength) })
            if (m_table->cellWidget(row, col) == widget)
                return row;
    return -1;
}

void mbCoreRegisterEditor::addRow(const mbdef::RegisterDef &r)
{
    const int row = m_table->rowCount();
    m_table->insertRow(row);

    m_table->setItem(row, ColName,    new QTableWidgetItem(r.name));
    m_table->setItem(row, ColUnit,    new QTableWidgetItem(r.unit));
    m_table->setItem(row, ColComment, new QTableWidgetItem(r.comment));

    QComboBox *area = new QComboBox;
    for (int i = 0; i < MemoryTypeCount; ++i)
        area->addItem(areaText(static_cast<mbdef::MemoryType>(i)), i);
    area->setCurrentIndex(static_cast<int>(r.memory));
    m_table->setCellWidget(row, ColArea, area);

    QSpinBox *addr = new QSpinBox;
    addr->setRange(0, 65535);
    addr->setValue(r.address);
    m_table->setCellWidget(row, ColAddress, addr);

    QComboBox *type = new QComboBox;
    for (int i = 0; i < RegisterTypeCount; ++i)
        type->addItem(mbdef::registerTypeKey(static_cast<mbdef::RegisterType>(i)), i);
    type->setCurrentIndex(static_cast<int>(r.type));
    m_table->setCellWidget(row, ColType, type);

    QSpinBox *len = new QSpinBox;
    len->setRange(1, 65535);
    len->setValue(r.length < 1 ? 1 : r.length);
    m_table->setCellWidget(row, ColLength, len);

    auto changed = [this](QWidget *w) {
        if (m_loading)
            return;
        const int rw = rowOf(w);
        if (rw >= 0)
            updateRowState(rw);
        updateValidation();
    };
    connect(area, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=](int) { changed(area); });
    connect(type, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=](int) { changed(type); });
    connect(addr, QOverload<int>::of(&QSpinBox::valueChanged),         this, [=](int) { changed(addr); });
    connect(len,  QOverload<int>::of(&QSpinBox::valueChanged),         this, [=](int) { changed(len);  });

    updateRowState(row);
}

mbdef::RegisterDef mbCoreRegisterEditor::rowRegister(int row) const
{
    mbdef::RegisterDef r;
    auto text = [&](int col) {
        QTableWidgetItem *it = m_table->item(row, col);
        return it ? it->text() : QString();
    };
    r.name    = text(ColName).trimmed();
    r.unit    = text(ColUnit);
    r.comment = text(ColComment);
    r.memory  = static_cast<mbdef::MemoryType>(static_cast<QComboBox *>(m_table->cellWidget(row, ColArea))->currentData().toInt());
    r.address = static_cast<quint16>(static_cast<QSpinBox *>(m_table->cellWidget(row, ColAddress))->value());
    r.type    = static_cast<mbdef::RegisterType>(static_cast<QComboBox *>(m_table->cellWidget(row, ColType))->currentData().toInt());
    r.length  = static_cast<quint16>(static_cast<QSpinBox *>(m_table->cellWidget(row, ColLength))->value());
    if (r.type != mbdef::RegisterType::ByteArray && r.type != mbdef::RegisterType::String)
        r.length = 1;
    return r;
}

// Bit areas only allow Bool; length only applies to ByteArray/String.
void mbCoreRegisterEditor::updateRowState(int row)
{
    QComboBox *area = static_cast<QComboBox *>(m_table->cellWidget(row, ColArea));
    QComboBox *type = static_cast<QComboBox *>(m_table->cellWidget(row, ColType));
    QSpinBox  *len  = static_cast<QSpinBox  *>(m_table->cellWidget(row, ColLength));

    const bool bit = mbdef::isBitMemory(static_cast<mbdef::MemoryType>(area->currentData().toInt()));
    const bool wasLoading = m_loading;
    m_loading = true;
    if (bit)
        type->setCurrentIndex(static_cast<int>(mbdef::RegisterType::Bool));
    else if (type->currentData().toInt() == static_cast<int>(mbdef::RegisterType::Bool))
        type->setCurrentIndex(static_cast<int>(mbdef::RegisterType::UInt16));
    m_loading = wasLoading;

    type->setEnabled(!bit);
    const int t = type->currentData().toInt();
    len->setEnabled(t == static_cast<int>(mbdef::RegisterType::ByteArray) ||
                    t == static_cast<int>(mbdef::RegisterType::String));
}

void mbCoreRegisterEditor::updateValidation()
{
    const QStringList errs = validate();
    if (errs.isEmpty())
    {
        m_lblState->setStyleSheet(QString());
        m_lblState->setText(tr("%1 register(s), no problems.").arg(m_table->rowCount()));
    }
    else
    {
        m_lblState->setStyleSheet(QStringLiteral("color: #b00020;"));
        m_lblState->setText(errs.join(QLatin1Char('\n')));
    }
}

void mbCoreRegisterEditor::addNew()
{
    mbdef::RegisterDef r;
    r.name = QStringLiteral("Register%1").arg(m_table->rowCount() + 1);
    // continue after the last register of the same default area
    for (const mbdef::RegisterDef &e : registers())
        if (e.memory == r.memory)
        {
            const int next = e.address + mbdef::registerCount(e);
            if (next <= 65535 && next > r.address)
                r.address = static_cast<quint16>(next);
        }
    addRow(r);
    updateValidation();
    m_table->setCurrentCell(m_table->rowCount() - 1, ColName);
}

void mbCoreRegisterEditor::removeSelected()
{
    const int row = m_table->currentRow();
    if (row < 0)
        return;
    m_table->removeRow(row);
    updateValidation();
}

void mbCoreRegisterEditor::moveSelected(int delta)
{
    const int row = m_table->currentRow();
    const int to = row + delta;
    if (row < 0 || to < 0 || to >= m_table->rowCount())
        return;
    QList<mbdef::RegisterDef> list = registers();
    std::swap(list[row], list[to]);
    setRegisters(list);
    m_table->setCurrentCell(to, ColName);
}
