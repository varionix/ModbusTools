# devicedef (ENTWURF)

Entwurf einer gemeinsamen Device-Beschreibung für Client und Server. Nicht gebaut, nicht in
`core.pro`/`CMakeLists.txt` eingebunden, ändert keinen bestehenden Code.

## Aufteilung

| Ebene | Inhalt | Datei |
|---|---|---|
| Device-File (`.mbdev`), identisch für Client und Server | Name, Registerliste (Bezeichnung, Bereich, Adresse, Datentyp), Order/Swap, Byte-Array/String-Einstellungen, Maximum Message Size, optionale Default-Unit | `core_devicedef.h` |
| Port / Verbindung (Projekt) | Typ, serielle bzw. Netzwerk-Parameter, Timeouts, Broadcast Unit 0 | `core_portdef.h` |
| Binding (Projekt) | Device ↔ Port ↔ Unit | `core_portdef.h` |
| Nur Server (Projekt) | Save data, Read Only, Delay, Exception Status, Skripte, optionaler Speicher-Override | `core_projectdef.h` |
| Ansicht (Projekt) | Eintrag zeigt auf ein Register, Format überschreibbar | `core_projectdef.h` |

## Entscheidungen

- Der Transport (Port, Timeouts, Broadcast) steht nicht im Device-File.
- Keine überlappenden Registereinträge im Device; die Ansicht darf das Format frei umschalten.
- Swap und Register order gelten pro Device.
- Speichergröße des Servers wird aus der Registerliste abgeleitet; Override nur im Server-Projekt.

## Stand

Umgesetzt und getestet (`test/devicedef_test.cpp`, 74 Prüfungen, gebaut gegen Qt 5.15 und das echte `mbcore.h`):

- `DeviceDef::validate()`: Name, Limits, eindeutige Registernamen, Typ passt zum Bereich, Adressbereich, keine Überlappung.
- `DeviceDef::derivedCount()`: Speichergröße je Bereich aus der Registerliste.
- `DeviceFile::read/write/load/save`: XML, Schema-Version, strenge Fehlermeldungen mit Zeilennummer, `save()` atomar und nur für gültige Devices.
- Das Device-File speichert den Datentyp (`RegisterType`). `mb::Format` mischt Typ und Zahlenbasis (`Dec16`/`UDec16`/`Hex16`), deshalb gehört es in die Ansicht (`ViewItemDef::formatOverride`).

Test ausführen: `MODBUSLIB=/pfad/zu/ModbusLib ./test/run_test.sh` (ModbusLib wird gebraucht, weil der Submodul `modbus` im Fork leer ist).

## Offen

- Nicht eingebunden in `core.pro`/`CMakeLists.txt`, kein Builder und keine GUI nutzt das Format bisher.
- `core_portdef.h` und `core_projectdef.h` kompilieren (Syntaxprüfung), haben aber keine Implementierung und keinen Test; `isSerial()` ist nur deklariert.
- Import bestehender Projekt-/Device-XML-Dateien ist nicht umgesetzt.
- Die Defaults in `DeviceDef` stimmen mit `mbCoreDevice::Defaults` überein (so gelesen), sind aber nicht daran gekoppelt.

## Lizenz

Abgeleitet von ModbusTools (Serhii Marchuk), GPL v3 oder später, siehe `LICENSE` im Wurzelverzeichnis.
