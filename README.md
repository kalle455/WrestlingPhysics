# WrestlingPhysics — Physik-Sandbox (M1 – erster Stabilitätsstand)

Eigenständiger Unreal-Engine-5-C++-Prototyp. **Status: experimentell, nicht in Unreal kompiliert oder ausgeführt.**
Dieser Stand ist keine spielbare Wrestling-Simulation und keine Zusicherung stabiler Fortbewegung.

## Was im Quellcode vorgesehen ist
- Zwei zur Laufzeit erzeugte 20-teilige, massenbehaftete Körper aus Kollisionskapseln (keine externen Assets).
- 19 physikalische Gelenke je Körper; lineare Verbindungen gesperrt, begrenzte Winkel, Knie/Ellbogen mit Ein-Achsen-Grenzen, benachbarte Kollisionen deaktiviert.
- Relative PD-Muskelmotoren mit gegenläufigem Drehmoment am Eltern- und Kindkörper.
- Schwerpunktmessung, drei Fußsonden pro Fuß, Stützsegment und begrenzte Beckenregelung. Diese externe Hilfe ist ausdrücklich ein Prototyp, kein anatomisch vollständiger Schrittregler.
- Laufversuch über prozedurale Zielpose, keine Teleportation bei normalen Bewegungen. Die Kraft wirkt am Becken nur bei erkanntem Bodenkontakt.
- Vollständige Muskelabschaltung, Testimpuls, manuelle Rücksetzung und Debug-Ansicht.
- Keyboard und Gamepad per UE-Achsen/-Aktionsmapping (für den Prototyp; Enhanced Input folgt).
- Erzeugung von zwei Figuren und einer Testfläche durch den GameMode.

## Lokaler Start (Windows)
1. Unreal Engine 5.5 als Ausgangspunkt; bei anderer UE5-Version den Engine-Bezug anpassen. Visual Studio 2022 mit C++-Spieleentwicklung und Windows SDK installieren.
2. ZIP entpacken bzw. Repository klonen und Rechtsklick auf WrestlingPhysics.uproject → Generate Visual Studio project files. Falls erforderlich: Switch Unreal Engine version.
3. Development Editor / Win64 in Visual Studio bauen. Bei Fehlern zuerst Build-Log sichern; noch keine Physikparameter optimieren.
4. Projekt im Unreal Editor öffnen, **neues leeres Level** (nicht Open World oder Basic) anlegen, z. B. /Game/Maps/PhysicsLab speichern.
5. World Settings → GameMode Override: WPSandboxGameMode oder Projektstandard. Play in Editor starten, nicht Simulate. Es werden Boden und Körper programmatisch erzeugt; Debug-Kapseln sollten sichtbar werden. Für Beleuchtung optional Licht hinzufügen.
6. Erst nach bestandener Testliste in Docs/LOCAL_TESTS.md den Stand als lauffähig markieren. Für dauerhaftes Startlevel in Project Settings → Maps & Modes die gespeicherte Map wählen.

## Steuerung
| Tastatur | Gamepad | Funktion |
|---|---|---|
| WASD | linker Stick | Bewegungsversuch relativ zu Weltachsen |
| R | B/Kreis | Muskelmotoren an/aus |
| T | Y/Dreieck | seitlicher Testimpuls an eigener Brust |
| Rücktaste | A/Kreuz | eigene Figur zurücksetzen |

Die zweite Figur ist ein passives Testziel mit eigener Balance, nicht spielbare KI.
Gelb: Schwerpunkt. Grün: berechnete Gelenkanker. Cyan: aktiver Körper. Rot: schlaff. Orange: Sturz erkannt. Blau: erkannte Fußkontakte und Stützsegment.
Debugdarstellung nur im Entwicklungsmodus prüfen.

## Nächster Schritt
Zuerst stabile Körper und reproduzierbare Reaktionen nachweisen. Keine Kampf-Moves, Ringseile, Karriere, Charaktergrafik oder Multiplayer vor den Physik-Gates.
Siehe Docs/ARCHITECTURE.md und Docs/LOCAL_TESTS.md.

## Versionskontrolle

Repository: https://github.com/kalle455/WrestlingPhysics

Zum lokalen Start unter Windows im gewünschten übergeordneten Ordner:

```powershell
git clone https://github.com/kalle455/WrestlingPhysics.git
cd WrestlingPhysics
```

Danach die Anleitung unter „Lokaler Start“ ausführen. Das Repository ist zum Zeitpunkt des ersten Prototyps öffentlich.

## Humanoides Rig
Ein originales, 74-knochiges humanoides Skelett mit segmentierter Proxy-Haut steht als FBX und reproduzierbarer Blender-Generator unter Art/Rig und Tools bereit. Der Blender-Rückimport ist geprüft; UE-Import, Physics Asset und Bindung an die aktiven Physikmotoren bleiben offen. Siehe Docs/HUMANOID_RIG.md.

### Prototyp der Mesh-Bindung (M1.2)
Wenn die FBX-Datei unter /Game/WrestlingPhysics/Rig/WP_Humanoid als Skeletal Mesh importiert wurde, versucht der Fighter automatisch, die 20 simulierten Körper an die entsprechenden Render-Knochen zu koppeln. Die Capsule-Physik bleibt aktiv; ohne importiertes Asset bleiben die Debug-Kapseln sichtbar. Der UE-Import und die Bindung sind ungetestet.

### Erweiterter Körper (M1.2)
20 Bodies und 19 Gelenke pro Figur, 96,5 kg nominelle Masse. Hals, zusätzliche Wirbelsäulensegmente, Schlüsselbeine und Hände sind nun eigene Bodies. Statische Geometrieprüfung der 171 nicht benachbarten Paare bestanden (`python Tools/validate_physics_layout.py`). Chaos-Laufzeittests bleiben offen.

### Externe Physikdiagnose (Update 05)
Tools/PhysicsProbe ist ein unabhängiges GodotPhysics-Testprogramm zur Vorprüfung der Capsule-Geometrie und Regelungsversuche (nicht Unreal). Passive Reaktion messbar; aktive Körperhaltung und Laufversuch sind durchgefallen. Siehe Docs/PHYSICS_PROBE.md und die Referenzanalyse Docs/MOVEMENT_RESEARCH.md.

### Haltungsregler (Update 06)
Ein getrenntes experimentelles Reglerprofil für Wirbelsäule, Beine, kleinere Gelenke und Boden-gebundene Becken-/Brustbalance ist im UE-C++-Quellcode implementiert. Externe Diagnose bei Faktor 1,5: reduzierte Oberkörperneigung und 30 Sekunden erhöhte Beckenhöhe, aber 0,677 m Drift und weiterhin Sturz beim Laufversuch. Siehe Docs/PHYSICS_PROBE.md und Docs/DEVELOPER_FORUM_RESEARCH.md. UE-Kompilierung/Chaos-Test noch offen.
