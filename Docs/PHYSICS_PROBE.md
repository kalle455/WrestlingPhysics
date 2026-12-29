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

## Update 06 – segmentierte Haltungsregelung
Vergleich: `godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 posture 30`.
Profil nutzt unterschiedliche PD-Gewinne/Dämpfung für Wirbelsäule, Beine und übrige Gelenke, zusätzlich kontaktabhängige begrenzte Ausgleichsdrehmomente an Becken und Brust. Die bestehende Baseline bleibt mit `-- 1 baseline 5` reproduzierbar. Winkel sind relativ zur Vertikalen. Unreal-Umrechnung der Drehmomentwerte von Nm nach kg·cm²/s² ist Faktor 10000; abweichender Solver/Constraints erfordern eigene Kalibrierung.

| Ruhepose (5 s) | Min. Beckenhöhe | Max. Brustneigung | Max. Gelenkanker-Abstand |
|---|---:|---:|---:|
| Baseline 1 | 0,803 m | 133,5° | 0,008 m |
| Posture 0,6 | 0,813 m | 52,0° | 0,009 m |
| Posture 1 | 0,816 m | 41,3° | 0,009 m |
| Posture 1,5 | 0,853 m | 27,0° | 0,007 m |
| Posture 2 | 0,819 m | 22,0° | 0,011 m |

Gewählt 1,5 aufgrund geringerer Gelenkabweichung und höherer minimaler Beckenhöhe als Faktor 2. Nach 30 Sekunden: minimale Beckenhöhe 0,779 m, maximale Brustneigung 27,6°, Brustneigung am Ende 14,8°, maximaler Gelenkanker-Abstand 0,87 cm. Horizontaler Drift 0,677 m: Ziel (unter 0,15 m) nicht erfüllt. In allen vier neuen 5-s-Profilen und dem 30-s-Profil stürzt die Laufvariante; Fortbewegung bleibt ungelöst. 30-s-Test einmal ausgeführt, keine statistische Aussage. Alle gemessenen Körperpositionen/Velocities blieben endlich. Die externe Hilfe ist absichtlich nicht rein physikalisch aus Fußreaktionskräften abgeleitet.

C++: `bUsePostureProfile` standardmäßig aktiv (experimental), `PostureMultiplier` auf 1,5. Bei abgeschaltetem Profil ursprüngliche PD-Werte. Die Kräfte im Unreal-Prototyp sind im Bodenkontakt begrenzt und werden bei erkanntem Sturz/Schlaffmodus wie bisher abgeschaltet. UE-Tests weiterhin offen.
