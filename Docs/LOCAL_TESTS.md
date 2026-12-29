# Lokale Tests — Status NICHT AUSGEFÜHRT

Keine Unreal-Installation im Erstellungsumfeld; kein UnrealBuildTool, UHT, PIE oder Chaos-Test ausgeführt. Alle Kriterien sind Vorschläge und noch nicht bestanden. Die lokale UE-Version, CPU und Gamepad-Treiber notieren.

| ID | Test | Ziel / Abnahmekriterium | Status |
|---|---|---|---|
| B01 | Development Editor Win64 bauen | UHT/UBT ohne Fehler, alle Module laden | Offen |
| B02 | Neues leeres Level, PIE | Eine Testfläche, zwei Körper mit je 20 Bodies + 19 Constraints, Spieler besitzt erste Figur | Offen |
| P01 | Schlaff mit R, 10 s | Körper fällt unter Schwerkraft; Gelenke bleiben verbunden, keine NaN/Explosion | Offen |
| P02 | Ruhestand 30 s, 5 Wiederholungen | Kein Sturz ohne Impuls, keine sichtbaren unphysikalischen Schwingungen | Offen |
| P03 | Kleine, mittlere, große Impulse in verschiedene Richtungen | Kleine Impulse abfangen, bei großen dynamisch stürzen; keine Teleports | Offen |
| P04 | Gelenke bei Beugung/Rotation | Grenzen sichtbar, kein Durchschlagen, Knie/Arme anatomisch plausibel | Offen |
| P05 | Laufversuch 5 m und Halt | Bewegung ohne Teleport; Fußkontakt plausibel, kein dauerhaftes Gleiten | Offen |
| P06 | Zusammenstoß der beiden Figuren | Beide reagieren ohne Durchdringen oder Instabilität | Offen |
| P07 | Reset in Ruhe und nach Sturz, 10 Wiederholungen | Keine Constraint-Streckung, korrekte Startposition und Geschwindigkeit | Offen |
| P08 | 30/60/120 FPS | Gleiche qualitative Reaktion, Abweichungen protokollieren | Offen |
| P09 | Keyboard und Xbox/DualSense (falls erkannt) | Aktionen einmal pro Tastendruck; korrekte Achsen und Totzone | Offen |
| P10 | 10 Minuten Dauerlauf | Kein NaN, Absturz oder unbeschränkt wachsender Speicher/Impuls | Offen |

| M11 | Knie und Ellbogen isoliert bewegen | Nur sagittale Beugung; nominell -5 bis 95 Grad, keine seitliche Verdrehung | Offen |
| M12 | Ein Fuß angehoben | Nur bodennaher Fuß zählt als Stützpunkt; blaues Debugsignal prüfen | Offen |
| M13 | Beide Füße frei / Landung | Kein externes Beckenmoment oder Antrieb in der Luft; Kontakt korrekt beim Landen | Offen |
| M14 | Kurzer Schrägstand vs. Sturz | Sturzmerker erst nach 0,2 s niedriger/gekippter Haltung | Offen |
| M15 | Stick in Ruhe und diagonal | 15 % radiale Totzone; Diagonale nicht schneller als gerade Bewegung | Offen |

## Messprotokoll
- UE-Version, Commit-SHA, Hardware, FPS, Substep-Konfiguration.
- Pro Versuch: Startpose, Impuls, Position/Winkel, beobachtete Kontaktzustände.
- P02: Zeit bis Sturz, horizontale COM-Abweichung (Ziel < 15 cm), sichtbare Schwingung.
- P05: Strecke, Zeit, Schrittfrequenz, Fußgleiten.
- Bei Fehler: Log und Screenshot/Video sichern, nur einen Parameter pro Versuch ändern.

Wichtig: Ein nicht bestandener P01/P02 blockiert jede Entwicklung von Wrestling-Moves. P05 ist ein Entwicklungsziel; die aktuelle externe Beckenhilfe garantiert keinen stabilen Gang.

## Humanoider Rig-Entwurf
- Blender 4.3.2: Erzeugung und FBX-Rückimport bestanden (74 Bones, 73 Vertex Groups).
- UE5 FBX-Import, Ausrichtung, Maßstab, Skeleton Tree und Physics Asset: offen.
- Kopplung der Skeletal-Mesh-Körper an die Active-Ragdoll-Regelung: offen.

## Rig-Bindung M1.1 — offen
- R01: Asset unter vorgesehenem Pfad importieren. Knochenzahl, Maße, Ausrichtung, T-Pose und Vertex-Gewichte prüfen.
- R02: PIE mit Asset starten, beide Figuren müssen sichtbar sein; 20 Bindungen ohne Warnung und mit korrekten Extremitäten.
- R03: Ragdoll einschalten, kollidieren, zurücksetzen. Mesh folgt den Kapseln; Hand- und Fußknochen hängen korrekt an Vorfahren. Keine zweite Kollisionssimulation.
- R04: Blueprint mit anderem Asset ohne passende Knochen; Bindung bricht kontrolliert ab, Debugkörper bleiben verfügbar.
- R05: Bewegungs- und Sturztest einschließlich Kamera-Culling, Render-Bounds und FPS-Messung mit zwei Figuren.

## Statischer Körperlayout-Test M1.2 — bestanden
`python Tools/validate_physics_layout.py`: 20 Bodies, 19 Verbindungen, 96,5 kg Gesamtmasse, 171 nicht benachbarte Kapselpaarungen ohne Überlappung in der nominalen Startpose. Kleinster Oberflächenabstand 1,0 cm (Brust/Kopf). Alle 20 Render-Knochenbindungen sind eindeutig und ihre referenzierten Knochen existieren in der Rig-Hierarchie. Dies ist ein geometrischer Test der Quellwerte, kein Chaos-Kollisionstest. Kein Rückschluss auf dynamische Stabilität.

## Externer Diagnose-Stand (GodotPhysics, 120 Hz)
Passivtest: Sturz und endliche Werte beobachtet. Aktive Ruhepose: Beckenhöhe bleibt zunächst ausreichend, Brust kippt über 130°; nicht bestanden. Laufversuch: Sturz, nicht bestanden. Unreal-Tests bleiben offen. Reproduzierbares Testprogramm und Daten in Tools/PhysicsProbe; Messbericht in Docs/PHYSICS_PROBE.md.

## Update 06 – Haltungsprofil
Godot-30-s-Test: maximale Brustneigung 27,6 Grad, Becken mindestens 0,779 m, Joint-Anchor-Abweichung maximal 0,87 cm. Drift 0,677 m: Standplatztreue nicht erreicht; Laufversuch weiterhin nicht bestanden. UE-Tests P02, P05 und P08 mit aktiviertem und deaktiviertem PostureProfile wiederholen.
