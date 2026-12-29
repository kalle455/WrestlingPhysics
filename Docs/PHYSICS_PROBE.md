# Update 05 – unabhängiger Physiktest

Godot 4.8, GodotPhysics3D, 120 Physikschritte pro Sekunde, 5 Sekunden pro Versuch. 20 Kapseln, 19 Constraints, nominale Massen und Startgeometrie des UE-Entwurfs. Drei getrennte Körper mit Boden und ähnlichen Gelenk-/PD-Einstellungen. Ähnliche, aber nicht identische Mechanik: Godot nutzt eigene Constraint-Lösung und symmetrische Scharnierlimits, Bodenprobe per geometrischer Näherung, PD-Schleife am festen Physikframe. SI-Umrechnung für Kräfte/Drehmomente. Keine Unreal-Ausführung; keine Aussage über Chaos-Konvergenz.

## Reproduzieren
Im Ordner des Projekts:
```sh
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1
```
Der letzte Parameter ist ein globaler Motor-Gain-Multiplikator ausschließlich für dieses Diagnoseprogramm. `probe_result.json` enthält aufgenommene Körpertransformationen und Messwerte. Für den Vergleich die Parameter 3, 6 und 10 einsetzen. Die Geometrie in layout.json ist eine Momentaufnahme der 20 C++-Körper, kein zweiter produktiver Game-Code.

## Erster Basistest
Drei Wiederholungen bei der Basis-Konfiguration ergaben gerundet dieselbe minimale Beckenhöhe und maximale Joint-Anchor-Distanz.

| Versuch | Min. Beckenhöhe | Max. Gelenkanker-Abstand | Ergebnis |
|---|---:|---:|---|
| Passiv, seitlicher Impuls nach 0,3 s | 0,153 m | 1,52 cm | fällt, keine nicht-finiten Körperwerte |
| Aktive Ruhepose | 0,803 m | 0,80 cm | Becken bleibt angehoben, Oberkörper kippt stark (max. 133,5 Grad) – Standziel verfehlt |
| Laufversuch ab 1 s | 0,100 m | 1,17 cm | Sturz; stabile Lokomotion verfehlt |

Das Video basiert auf der tatsächlichen Aufzeichnung des ersten Versuchs; Kamerablick und Körperdarstellung werden grafisch visualisiert. Der aufrechte Stand ist ausdrücklich nicht bestanden, auch wenn Beckenhöhe allein positiv wirkt.

## Vergleich der Motorstärke (ein Lauf pro Faktor)
| Faktor | Min. Beckenhöhe Ruhe | Max. Brustneigung Ruhe | Max. Gelenkabstand Ruhe | Min. Beckenhöhe Lauf | Max. Gelenkabstand Lauf |
|---:|---:|---:|---:|---:|---:|
| 1 | 0,803 m | 133,5° | 0,008 m | 0,100 m | 0,012 m |
| 3 | 0,732 m | 135,4° | 0,013 m | 0,100 m | 0,027 m |
| 6 | 0,858 m | 115,1° | 0,408 m | 0,097 m | 0,405 m |
| 10 | 0,868 m | 86,7° | 0,500 m | 0,098 m | 0,728 m |

Alle untersuchten Läufe hatten endliche gemessene Körperpositionen und Geschwindigkeiten. Die hohen Faktoren erzeugen deutliche Constraint-Fehler, daher keine pauschale Erhöhung der UE-Kräfte. Kein Faktor hat stabilen Stand UND Gang nachgewiesen. Nächste Schritte: Richtungs-/Schwerpunktregler, Torso-Stabilisierung (Neigung und Winkelgeschwindigkeit), individuelle Motorgrenzen, Fußplanzustand und Schritte im tatsächlichen UE-Projekt testen.
