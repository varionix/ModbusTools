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

## Offen / ungeprüft

- Werte von `mb::Format`, `mb::SwapData` usw. nicht geprüft; XML-Werte in `example.mbdev` sind Platzhalter.
- Default-Zahlen in `core_devicedef.h` sind Platzhalter, müssen aus `mbCoreDevice::Defaults` kommen.
- `DeviceFile::load/save`, `DeviceDef::validate()` und `isSerial()` sind nur deklariert.
- Nicht kompiliert.

## Lizenz

Abgeleitet von ModbusTools (Serhii Marchuk), GPL v3 oder später, siehe `LICENSE` im Wurzelverzeichnis.
