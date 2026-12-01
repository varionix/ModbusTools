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

Eingebunden (Client und Server bauen, CMake und qmake):

- `core_devicedef.*` ist Teil von `mbcore` (`MBTOOLS_EXPORT`), `readRegisters/writeRegisters` sind öffentlich.
- `mbCoreDevice` hält die Registerliste und hat `deviceDef()/setDeviceDef()`; `mbClientDevice` bildet `unit` auf `defaultUnit` ab.
- Projekt-XML speichert die Liste als `<registers>` im `<device>`; alte Dateien ohne `<registers>` lesen wie vorher. Ist `<registers>` ungültig, wird eine Warnung ausgegeben und die Liste bleibt leer.
- `mbCoreBuilder::importDevice/exportDevice` nehmen bei Endung `.mbdev` den neuen Weg, sonst wie bisher XML. Dialog-Filter „Device files (*.mbdev)“ steht in Client und Server zuerst.
- Edit-Device-Dialog (Client und Server): neuer Tab „Registers“ (`mbCoreRegisterEditor`) mit Name, Bereich, Adresse (0-basiert), Typ, Länge, Unit, Kommentar. Bit-Bereiche erzwingen Bool, die Länge gilt nur für byteArray/string, Fehler werden live angezeigt und OK ist bei ungültiger Liste gesperrt.
- Port: `PortDef` (Typ, serielle oder Netz-Gruppe, Broadcast) mit `validate()` und `isSerial()`; `mbCorePort::portDef()/setPortDef()` wandeln zum bestehenden Port um. Nur die zum Typ passende Gruppe wird geprüft; ein ungültiges `PortDef` ändert den Port nicht.
- Binding: `DeviceBinding` (Device, Port, Unit-Liste; leer = Default-Unit des Devices) und `validateBindings()` (unbekannte Namen, dieselbe Unit an einem Port bei zwei Devices). Das ist bisher nur Prüf-Logik, das Projekt speichert Bindings weiterhin wie vorher (Client: `portName` + `unit`, Server: `mbServerDeviceRef`).
- Server: `.mbdev` überträgt nur die gemeinsamen Felder; Server-Felder (Count, Skripte, Delay …) bleiben im Projekt.

Tests:

- `MODBUSLIB=/pfad/zu/ModbusLib ./test/run_test.sh` (74 Prüfungen, ModbusLib wird gebraucht, weil der Submodul `modbus` im Fork leer ist).
- `BUILD=/pfad/zu/build/Release MODBUSLIB=/pfad/zu/ModbusLib ./test/run_integration.sh` (70 Prüfungen gegen die gebaute `libmbcore`, inkl. Registereditor; schreibt ein Bild nach `/tmp/registereditor.png`).
- Nicht getestet: der komplette Edit-Device-Dialog per Klick (nur der Editor einzeln), der Menüeintrag „Items from Registers...“ als Ganzes (nur Dialog und Eintragsabbildung einzeln), Import/Export per Menü und ein Windows-Build.

## Offen

- Client: Dieselbe Unit an einem Port bei zwei Devices wird beim Anlegen und Bearbeiten abgelehnt (Meldung, nichts wird übernommen). Beim Laden eines Projekts gibt es nur eine Warnung (`mbClientProject::unitConflicts()`), damit alte Dateien öffnen.
- Server: `mbServerPort` verwirft doppelte Units schon lange still (und vergibt bei völligem Konflikt selbst eine freie). Jetzt weist die GUI beim Anlegen, Hinzufügen und Bearbeiten einer Device-Referenz einen Konflikt mit Meldung ab. Beim Laden meldet der Builder verworfene Units als Warnung (`mbServerProject::takeLoadWarnings()`), statt sie still zu verlieren.
- Ansicht aus Registern (Client): Menü „Data → Items from Registers...“ wählt ein Device mit Registerliste und beliebige Register und legt dafür Einträge in der aktiven Datenansicht an (`mbCoreDataViewItem::setRegister()`: Adresse, Format aus dem Datentyp, Länge, Kommentar = Name [Unit]). Swap, Register order und String length type werden auf „Default“ gesetzt und folgen damit dem Device, auch bei späteren Änderungen. Die festen Item-Standardwerte (SwapNo, R0R1R2R3) würden das Device sonst überstimmen. Das Byte-Array-Format hat kein „Default“ und wird beim Anlegen vom Device kopiert.
- Das Projekt-Dateiformat speichert Bindings weiterhin wie vorher (Client `portName`+`unit`, Server `mbServerDeviceRef`).
- Bestehender Mangel (nicht geändert): `~mbCoreDevice()` löscht `m_stat`, das nur die Unterklassen anlegen; ein reines `mbCoreDevice` stürzt beim Löschen ab.
- `core_projectdef.h` (Server-Einstellungen, Ansicht) kompiliert (Syntaxprüfung), hat aber keine Implementierung und keinen Test.
- Import bestehender Projekt-/Device-XML-Dateien ist nicht umgesetzt.
- Die Defaults in `DeviceDef` stimmen mit `mbCoreDevice::Defaults` überein (so gelesen), sind aber nicht daran gekoppelt.

## Lizenz

Abgeleitet von ModbusTools (Serhii Marchuk), GPL v3 oder später, siehe `LICENSE` im Wurzelverzeichnis.
