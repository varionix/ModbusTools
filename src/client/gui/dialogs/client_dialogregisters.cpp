/*
    Modbus Tools (fork)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "client_dialogregisters.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>

#include <project/client_device.h>

namespace {

QString areaText(mbdef::MemoryType t)
{
    switch (t)
    {
    case mbdef::MemoryType::Coils0x:            return QStringLiteral("0x");
    case mbdef::MemoryType::DiscreteInputs1x:   return QStringLiteral("1x");
    case mbdef::MemoryType::InputRegisters3x:   return QStringLiteral("3x");
    case mbdef::MemoryType::HoldingRegisters4x: return QStringLiteral("4x");
    }
    return QString();
}

} // namespace

bool mbClientDialogRegisters::getRegisters(QWidget *parent,
                                           const QList<mbClientDevice*> &devices,
                                           mbClientDevice *&device,
                                           QList<mbdef::RegisterDef> &selected)
{
    QList<mbClientDevice*> usable;
    for (mbClientDevice *d : devices)
        if (!d->registers().isEmpty())
            usable.append(d);
    if (usable.isEmpty())
        return false;

    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Items from Registers"));
    dlg.resize(620, 420);

    QComboBox *cmb = new QComboBox(&dlg);
    for (mbClientDevice *d : usable)
        cmb->addItem(d->name());
    if (device && usable.contains(device))
        cmb->setCurrentIndex(usable.indexOf(device));

    QTableWidget *table = new QTableWidget(0, 5, &dlg);
    table->setHorizontalHeaderLabels({ QStringLiteral("Name"), QStringLiteral("Area"), QStringLiteral("Address"),
                                       QStringLiteral("Type"), QStringLiteral("Unit") });
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setColumnWidth(0, 200);
    table->setColumnWidth(1, 60);
    table->setColumnWidth(2, 80);
    table->setColumnWidth(3, 90);

    QPushButton *btnAll  = new QPushButton(QStringLiteral("Select all"), &dlg);
    QPushButton *btnNone = new QPushButton(QStringLiteral("Select none"), &dlg);
    QDialogButtonBox *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(new QLabel(QStringLiteral("Device:"), &dlg));
    top->addWidget(cmb, 1);
    top->addWidget(btnAll);
    top->addWidget(btnNone);
    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    lay->addLayout(top);
    lay->addWidget(table, 1);
    lay->addWidget(box);

    auto fill = [&]() {
        table->setRowCount(0);
        const QList<mbdef::RegisterDef> regs = usable.at(cmb->currentIndex())->registers();
        for (const mbdef::RegisterDef &r : regs)
        {
            const int row = table->rowCount();
            table->insertRow(row);
            QTableWidgetItem *name = new QTableWidgetItem(r.name);
            name->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
            name->setCheckState(Qt::Checked);
            table->setItem(row, 0, name);
            table->setItem(row, 1, new QTableWidgetItem(areaText(r.memory)));
            table->setItem(row, 2, new QTableWidgetItem(QString::number(r.address)));
            table->setItem(row, 3, new QTableWidgetItem(mbdef::registerTypeKey(r.type)));
            table->setItem(row, 4, new QTableWidgetItem(r.unit));
        }
    };
    auto setAll = [&](Qt::CheckState s) {
        for (int row = 0; row < table->rowCount(); ++row)
            table->item(row, 0)->setCheckState(s);
    };

    QObject::connect(cmb, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [&](int) { fill(); });
    QObject::connect(btnAll,  &QPushButton::clicked, &dlg, [&]() { setAll(Qt::Checked); });
    QObject::connect(btnNone, &QPushButton::clicked, &dlg, [&]() { setAll(Qt::Unchecked); });
    QObject::connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    fill();

    if (dlg.exec() != QDialog::Accepted)
        return false;

    mbClientDevice *chosen = usable.at(cmb->currentIndex());
    const QList<mbdef::RegisterDef> regs = chosen->registers();
    QList<mbdef::RegisterDef> res;
    for (int row = 0; row < table->rowCount() && row < regs.size(); ++row)
        if (table->item(row, 0)->checkState() == Qt::Checked)
            res.append(regs.at(row));
    if (res.isEmpty())
        return false;
    device = chosen;
    selected = res;
    return true;
}
