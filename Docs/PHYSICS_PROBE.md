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

## Update 07 – experimenteller Ortsregler (nur Godot)

Reproduktion: `godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 anchored 30 1500`.
Der vierte optionale Argumentwert ist der Ortsregler-Gain in N/m. Das Profil `anchored` ergänzt das Posture-Profil mit einer begrenzten horizontalen Rückstellkraft relativ zur Startposition, nur im Stand (bei der Laufvariante vor t=1 s) und bei Bodenkontakt. Keine Fußreaktionskraft, keine produktive Implementierung, keine Unreal-Ausführung. `baseline` und `posture` bleiben unberührt. Zusätzlich wird der maximale horizontale Abstand vom Start über die gesamte Laufzeit gemessen, nicht nur der Endwert.

| Gain (N/m) | Max. Drift | Max. Brustneigung | Min. Beckenhöhe | Max. Gelenkabstand |
|---:|---:|---:|---:|---:|
| 0 | 67,7 cm | 27,6° | 0,779 m | 0,87 cm |
| 300 | 59,3 cm | 56,9° | 0,732 m | 0,76 cm |
| 600 | 18,3 cm | 50,8° | 0,837 m | 0,75 cm |
| 1000 | 12,7 cm | 57,2° | 0,849 m | 0,76 cm |
| 1500 | 10,3 cm | 54,9° | 0,844 m | 0,86 cm |

Jeweils ein Lauf (30 s, 120 Hz); alle Körperpositionen und Geschwindigkeiten endlich. Alle Laufvarianten stürzten. Gain 0 reproduziert den vorherigen Drift. Die hohen Gains erfüllen zwar das Driftziel (unter 15 cm), verschlechtern jedoch die Brusthaltung deutlich gegenüber der Basis. **Nicht in UE übernehmen und nicht als stabilen Stand bewerten.** Nächstes Experiment: korrigierende Schritte aus Schwerpunktposition/-geschwindigkeit ableiten, anstatt den Oberkörper durch eine absolute Weltposition zurückzuziehen. Chaos/Unreal-Tests bleiben offen.

## Update 08 – erste prozedurale Schrittplanung (nur Godot)

Neue optionale Profile `stepping` und `stepping_shift`. Ein horizontaler Fangpunkt wird aus massengewichtetem Schwerpunkt und Geschwindigkeit (Näherung eines Pendels konstanter Höhe) gegenüber dem Segment zwischen den Fußpositionen berechnet. Bei Überschreitung der Schwelle wird ein Fußziel geplant und Reichweite/seitlicher Mindestabstand geprüft. Zeitparametrisierte Fußbahn mit 12 cm zusätzlicher Fußhebung über 0,38 s; Kraftbegrenzung 180 N, Gegenkraft am Becken, weichere Gelenkmotoren des Schwungbeins. Keine Positions-Teleportation. Das zweite Profil fügt eine 22-Physikschritte lange Lastverlagerungsphase, eine Kontaktverlust-Toleranz von sechs Physikframes und eine Rampe der Zielgeschwindigkeit hinzu. Es nutzt weiterhin künstliche Hilfskräfte am Oberkörper/Becken und den bisherigen geometrisch geschätzten Bodenkontakt, keine tatsächliche Kontaktimpulsmessung. Nach einer erkannten Landung versucht die bewegte Variante das andere Bein. Ereignislogs enthalten begonnene, abgeschlossene (Ende der Schrittzeit, Fußhöhenprüfung und Zielnähe unter 13 cm) und fehlgeschlagene Schritte. Ein abgeschlossener Schritt bedeutet nicht nachgewiesenen stabilen Gang.

Reproduktion (je 8 s, 120 Hz, jeweils ein Lauf der finalen Version, optionaler Parameter 5 = Stoßimpuls bei Stand nach 2 s in Ns, 6 = Geschwindigkeit m/s, 7 = Fangpunktschwelle m):

```sh
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 posture 8 0 40 1.8 0.11
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 stepping 8 0 40 1.8 0.08
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 stepping_shift 8 0 40 0.6 0.08
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 stepping_shift 8 0 0 0.6 0.08
```

| Profil | Stand Min. Becken | Stand Max. Brustwinkel | Stand Schritte beendet/begonnen | Gehversuch Schritte beendet/begonnen | Gehversuch Min. Becken |
|---|---:|---:|---:|---:|---:|
| Posture, Stoß | 0,849 m | 33,7° | 0/0 | 0/0 | 0,098 m |
| Stepping, Stoß | 0,848 m | 35,4° | 0/1 | 1/2 | 0,098 m |
| Stepping + Lastverlagerung, Stoß | 0,839 m | 36,2° | 0/1 | 0/2 | 0,099 m |
| Lastverlagerung, ohne Stoß | 0,853 m | 27,6° | 0/0 | 0/2 | 0,099 m |

Alle vier Gehversuche stürzten. Beim direkten Schrittprofil wurde der rechte Schritt zwischen Tick 122 und 168 anhand des vereinfachten Landekriteriums abgeschlossen; der linke begann Tick 180 und wurde beim Sturz Tick 190 abgebrochen. Keine Sequenz von zehn Schritten nachgewiesen. Die Lastverlagerung verbesserte die Gehfähigkeit nicht; dort ist die Zielgeschwindigkeit zudem niedriger und der Vergleich nicht isoliert. Im ungestörten Stand driftet das letzte Profil 29,3 cm in 8 s, daher weiterhin kein Stand-Gate bestanden. Alle Werte blieben endlich. Maximaler Gelenkabstand im Gehversuch: 1,35 cm bei direktem Schrittprofil beziehungsweise 0,86 cm bei Lastverlagerung. Keine Übernahme dieser Profile in produktives UE-C++. Nächster Fokus: tatsächliche Fußkontakte, kontrollierte Schwerpunktverschiebung und kinematisch sinnvolle Hüft-/Knieziele. Siehe LOCOMOTION_MILESTONES.md für die lokalen Abnahmetests.

## Update 09 – tatsächliche Fußkontakte und vertikale Last (nur Godot)

`ContactFoot` liest über `RigidBody3D._integrate_forces` den Direct-State des Physiksolvers. Nur Kontakte zum RID des Testbodens zählen; Berührung eines anderen Körpersegments zählt nicht als Bodenkontakt. Aus dem Betrag der vertikalen Impulskomponente pro Physikschritt wird eine Lastschätzung in Newton summiert. Das ist keine direkte Messung einer anatomischen Fußsohlendruckverteilung. Je Fuß stehen maximal 16 Kontaktpunkte zur Verfügung; Sättigung wird protokolliert. Die zugrunde liegenden API-Methoden sind dokumentiert unter https://docs.godotengine.org/en/4.4/classes/class_physicsdirectbodystate3d.html und https://docs.godotengine.org/en/stable/classes/class_rigidbody3d.html . Ausgeführt wurde Godot 4.8, nicht Chaos.

Die optionale achte CLI-Einstellung bestimmt die Unterstützungserkennung: `height` (bisherige Standardprüfung), `contact` (gemeldeter Solver-Kontakt), `loaded` (Kontakt plus Lastschwelle, Standard 25 N), `filtered` (zwei Lastschritte zum Einschalten, drei Fehlerschritte zum Abschalten), `settled` (erste 24 Physikframes wie `height`, danach gefilterte Solver-Kontakte). Die neunte CLI-Einstellung ist die Lastschwelle in N. Filter-Grace gilt nur für die Regelung; die Landebedingung in kontaktbasierten Profilen fordert unmittelbar gemessenen Bodenkontakt. Die aufgezeichneten 30-Hz-Fußdaten je Fall enthalten [Höhentest, Solver-Kontakt, Lastschwelle erfüllt, vertikale Last N, Sample gültig, Regler-Unterstützung]. `contact_stats` zählt alle 120-Hz-Samples; `total_load_n` ist die Summe der beiden Fußlasten über alle Samples, geteilt durch Physikschritte ergibt sich die mittlere gesamte vertikale Fußlast. Die Kontaktinformationen beziehen sich jeweils auf den zuletzt gemeldeten Solver-Zustand, nicht Vorhersage des folgenden Schritts.

Reproduktion: `godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 posture 8 0 0 0.6 0.08 settled 25`; die achte Einstellung für die Vergleiche variieren, Dauer auf 30 erhöhen für den Langversuch. Für den Schrittvergleich: `1.5 stepping 8 0 40 1.8 0.08 settled 25` (nach den gleichen Godot-Optionen).

| Kontaktmodus, Ruhepose 8 s | Min. Becken | Max. Brustwinkel | Max./Enddrift (gerundet) | Schritte ohne Unterstützung bei Becken ≥ 0,55 m |
|---|---:|---:|---:|---:|
| height | 0,853 m | 27,6° | 29,3 cm | 3 |
| contact | 0,099 m | 86,8° | ca. 100 cm | 11 |
| loaded | 0,099 m | 85,3° | ca. 107 cm | 18 |
| filtered | 0,449 m | 53,8° | ca. 73 cm | 13 |
| settled | 0,853 m | 27,6° | 29,3 cm | 3 |

Die Tabelle verwendet gerundete Enddrift (bei den stabilen Fällen auch Maximaldrift). Der reine Kontakt- und Lastmodus stürzt; das verzögerte Startprofil reproduziert den alten ruhigen Stand, verbessert aber seine Positionsstabilität nicht. Beim Höhenmodus im 8-s-Stand: 16 von 1920 Fuß-Samples mit Höhe-positiv, jedoch ohne gemeldeten Bodenkontakt; keine umgekehrten Abweichungen. Mittlere gesamte vertikale Fußlast 935,8 N, plausibel für die nominale Masse von 96,5 kg bei 9,81 m/s². Kein Kontaktberichts-Limit erreicht. `settled` bei 30 s: Becken min. 0,779 m, Brustwinkel max. 27,6°, Drift max. 0,677 m, Gelenkanker-Abstand max. 0,87 cm. Das Stand-Gate bleibt wegen Drift nicht bestanden.

Schrittprofile (8 s, Stoß im Stand 40 Ns, Bewegungsziel 1,8 m/s): height und contact und filtered und settled jeweils 1 von 2 geplanten Schritten im Bewegungsfall beendet, loaded 0 von 3. Alle Bewegungsfälle stürzten. Kein erfolgreicher Ausgleichsschritt im gestoßenen Stand. Je Konfiguration ein Lauf; alle gemessenen Körperwerte endlich. Keine Unreal-Änderung, keine Unreal-Tests. Weiterer Schwerpunkt: Lastverteilung und tatsächliche Kontaktpunkte für kontrollierte Gewichtsverlagerung verwenden, danach Gelenkziele und langsamen Gang verbessern. Für Chaos ist eine eigene Kontakt-Erfassung im Physikschritt erforderlich; kein ungeprüfter Transfer der Godot-API oder der Schwellenwerte.

## Update 11 – sagittale Zwei-Gelenk-IK und begrenzte Ragdoll-Motorziele

Produktiver C++-Entwurf: `WPLegIK.h` ist ein engine-unabhängiger analytischer Solver (Einheiten konsistent, in UE cm). Er begrenzt Kniebeugung auf 5–85° und Hüftwinkel auf ±45°; der projizierte Knöchelpunkt kann bei unerreichbaren Anfragen abweichen. Nominale Oberschenkel-/Unterschenkellänge 39/38 cm aus Gelenkankern; keine Skalierung der Knochen. `bUseLegIK` in AWPPhysicsFighter ist standardmäßig **false**. Bei aktiviertem Flag und Bewegungsinput, Bodennähe und nicht gefallenem Zustand werden sagittale IK-Winkel in die bestehenden rotationsbasierten PD-Motorziele eingeblendet. Fußziel ist nominal horizontal im Referenzrahmen; der Körper bleibt simuliert, keine Transform-Teleportation. Die alten Standziele bleiben unverändert. Kein echtes 3D-IK, kein Foot Locking und keine Integration in den lastabhängigen Schrittplaner aus Update 10. Die Fußbahn ist zunächst phasenbasiert; Bodenkontakt im UE-Code ist weiterhin eine Näherung. Die Grenzwerte sind experimentelle Designparameter, keine anatomische Norm.

### Isolierter C++-Test (ausgeführt)
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -I Source/WrestlingPhysics/Public Tools/LegIKTests/test_leg_ik.cpp -o /tmp/wp_ik_test && /tmp/wp_ik_test
```
6161 Zielpunkte, plus Randfälle (unerreichbar, ungültige Länge, NaN, Inf), bestanden. Maximaler numerischer Segmentlängenfehler 1,42e-14 cm. Geprüft werden Geometrie, Winkelgrenzen und Finite-Werte, nicht der Unreal-Adapter oder die Physik. UE-Kompilierung, Constraint-Vorzeichen, tatsächliche Gelenkrotationen und Boden-/Lastwechsel in Chaos müssen lokal separat geprüft werden.

### Externe Godot-Diagnose (ausgeführt, 8 s, 120 Hz)
```sh
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 posture 8 0 0 0.6 0.08 settled 25
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 ik_gait 8 0 0 0.6 0.08 settled 25
godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 ik_gait 8 0 0 1.8 0.08 settled 25
```
`ik_gait` implementiert dieselbe geometrische Formel in GDScript (m) mit den vorhandenen begrenzten Drehmomenten. Koordinatensystem und Zeitbasis sind anders; keine Ausführung des UE-Adapters. Die erste Variante mit IK im Stand verschlechterte die Brustneigung auf 44,4°. Daher ist die finale Variante nur bei Bewegungsinput aktiv.

| Profil | Stand Min. Becken | Stand Max. Brustwinkel | Gehversuch Min. Becken | Gehversuch Max. Brustwinkel | Gehversuch Max. Gelenkabstand |
|---|---:|---:|---:|---:|---:|
| Posture, 0,6 m/s | 0,853 m | 27,6° | 0,099 m | 89,8° | 0,73 cm |
| IK, 0,6 m/s | 0,853 m | 27,6° | 0,100 m | 91,9° | 1,62 cm |
| IK, 1,8 m/s | 0,853 m | 27,6° | 0,098 m | 92,8° | 0,75 cm |

Alle drei Gehversuche stürzten. Je ein Lauf; alle gemessenen Körperwerte endlich. Kein Stand-/Geh-Gate bestanden (Standdrift 29,3 cm in 8 s). Die IK bleibt in UE deaktiviert und ist kein bewiesener Stabilitätsgewinn. Nächster Schritt: IK-Ziele aus dem tatsächlichen kontakt-/lastabhängigen Schrittplan statt nur aus einer periodischen Fußbahn erzeugen; anschließend Haltung und Standbeinreaktionskräfte testen. Unreal-Laufzeittests bleiben offen.

## Update 12 – Schrittplan und Lastfreigabe steuern IK-Motoren

Neue opt-in Diagnoseprofile `stepping_ik` (22 Ticks Lastwechselzeit) und `stepping_ik_load` (gemessener Lastwechsel). Beide nutzen den Fangpunkt-/Fußplaner aus Update 08 und den sagittalen IK-Solver aus Update 11. Die geplante Welt-Fußmittenbahn wird über den aktuellen relativen Beckenrahmen in eine Knöchelanfrage umgerechnet. Während aktiver Schwungphase werden nur die begrenzten, gepaarten Gelenkdrehmomente angesteuert, **keine direkte Schwungfuß-Hilfskraft** wie im Vergleichsprofil. Die übrigen externen Becken-/Oberkörperhilfen bleiben bestehen; kein vollständig muskelgetriebenes Modell. Fußzielrotation kompensiert näherungsweise die Beckenrotation. Seitlicher Zielversatz wird gemessen, aber von der sagittalen IK nicht gelöst. Die Lastfreigabe wartet auf mindestens 50 % des nominalen Körpergewichts als gemeldete Gesamtfußlast und sechs aufeinanderfolgende Ticks mit ausreichendem Standbeinanteil. Der zehnte optionale CLI-Wert `transfer_ratio` erlaubt 0,5–0,95 (Default unverändert 0,8). Kein Absenken als endgültige Lösung.

```sh
# Beispiel: 60 % Lastschwelle, ansonsten identische Einstellungen
 godot --headless --path Tools/PhysicsProbe --script probe.gd --fixed-fps 120 --audio-driver Dummy -- 1.5 stepping_ik_load 8 0 40 0.6 0.08 settled 25 0.6
```
Alle folgenden Läufe: 8 s, 120 Hz, 40 Ns Stoß im Stand nach 2 s, Gehziel 0,6 m/s, `settled` Fußkontakt. Die ersten Werte der Schrittspalten sind beendet/begonnen. `load_releases` zählt tatsächliche Freigaben; bei zeitgesteuerten Profilen nicht anwendbar. `ik_mean_tracking_error_m` ist Mittelwert der Abstandsmessungen zwischen Ist-Fußmitte und Sollbahn während gültiger IK-Frames; bei 0 Samples bedeutet 0 kein Messwert. `ik_frames` enthält pro 30-Hz-Fall den geplanten Fußnamen und die relativ zum Szenenursprung gespeicherte Fußmittenposition [x,z,y] oder null.

| Profil | Stand: Schritte | Gang: Schritte | Gang: Lastfreigaben | Gang: IK-Samples | Gang: mittl. Bahnfehler | Gang: max. Gelenkabstand |
|---|---:|---:|---:|---:|---:|---:|
| stepping_shift | 0/1 | 0/2 | – | 0 | – | 0,73 cm |
| stepping_load 80 % | 0/2 | 0/2 | 0 | 0 | – | 0,85 cm |
| stepping_ik (Zeit) | 0/1 | 1/5 | – | 184 | 21,0 cm | 1,03 cm |
| stepping_ik_load 80 % | 0/2 | 0/2 | 0 | 0 | – | 0,85 cm |
| stepping_ik_load 70 % | 0/2 | 0/2 | 0 | 0 | – | 0,85 cm |
| stepping_ik_load 60 % | 0/1 | 0/2 | 1 | 45 | 17,7 cm | 0,93 cm |
| stepping_load 60 % | 0/1 | 0/2 | 1 | 0 | – | 0,77 cm |

Alle sieben Gangversuche stürzten (min. Becken ca. 0,099 m); keine Fortbewegungs-Gates bestanden. Im Stand blieben die Figuren aufrecht (min. Becken 0,830–0,846 m), doch kein Ausgleichsschritt konnte vollständig abgeschlossen werden. Alle gemessenen Körperwerte endlich. Bei 80/70 % erreichte der Standbeinanteil kurzzeitig 100 %, aber keine sechs aufeinanderfolgenden gültigen Samples. Bei 60 % wurde in Stand- und Bewegungsfall je ein Schwung ausgelöst; keine Landung. Im zeitgesteuerten IK-Lauf wurde der erste rechte Schritt abgeschlossen und vier linke Versuche folgten, bis zum Sturz. Der seitliche maximale Zielversatz im Beckenrahmen beträgt 25,9 cm (Zeit) bzw. 46,4 cm (60 %-Last). Sagittale IK kann diese seitliche Aufgabe nicht lösen. Keine neuen UE-C++-Änderungen in diesem Update; `bUseLegIK` bleibt deaktiviert. Nächstes Experiment: räumliche Zwei-Gelenk-IK mit Knieführung, seitlicher Reichweitengrenze und Unterstützung durch die tatsächlichen Standfußkontakte. Dann kontrollierte Rücknahme der externen Hilfen. Unreal-Tests weiter offen.

## Update 13 – räumliche Bein-IK und Animationsreferenz

`WPLegIK::SolveSpatial` dreht die sagittale Zweigelenkebene um die Vorwärtsachse (max. ±25°); Hüftflexion ±45°, Kniebeugung 5–85°. Das Knie bleibt ein Scharnier. Keine frei rotierende Knieachse. Der mathematische Test (C++17, UBSan, -Wall -Wextra -Werror -pedantic) prüfte 20.181 Ziele einschließlich Spiegelung, Begrenzungen und ungültiger Eingaben; bestanden, maximaler Segmentlängenfehler 2,13e-14 cm.

`bUseSpatialLegIK` bleibt standardmäßig deaktiviert und benötigt `bUseLegIK`. Die UE-Option berücksichtigt den gemessenen lateralen Knöchelversatz; die Schrittphase ist weiterhin zeitbasiert. Die Animation-Ragdoll-Schnittstelle ist separat optional (siehe ANIMATION_ASSET_SETUP.md).

Godot-Diagnose, je 8 s, 120 Hz, identische Startbedingungen; externe Becken-/Rumpfhilfen bleiben vorhanden. Lastvarianten mit 60 % Standbeinlast-Schwelle.

| Profil | Stand: min. Becken | Gang: max. Rumpfneigung | Gang: Schritte | Gang: IK-Samples | Gang: mittl. tatsächlicher Fußbahnfehler | Gang: max. geometrischer lateraler Restfehler | Gang: max. Gelenkabstand |
|---|---:|---:|---:|---:|---:|---:|---:|
| stepping_ik | 0,830 m | 89,2° | 1/5 | 184 | 21,0 cm | 25,9 cm | 1,03 cm |
| stepping_spatial | 0,828 m | 91,3° | 1/4 | 184 | 21,5 cm | 3,7 cm | 1,28 cm |
| stepping_ik_load | 0,831 m | 91,9° | 0/2 | 45 | 17,7 cm | 46,4 cm | 0,93 cm |
| stepping_spatial_load | 0,827 m | 91,3° | 0/2 | 45 | 16,4 cm | 23,2 cm | 0,85 cm |

Der geometrische Restfehler ist nicht der reale Bahnfehler. Alle Gangversuche stürzten (min. Becken 0,099 m); kein Stand- oder Gang-Gate bestanden. Verbesserte geometrische Reichweite allein stabilisiert den Gang nicht. Nächste Priorität: Standbeinregelung, Fußkräfte, Landung und Schrittfreigabe anhand realer Kontakte; externe Hilfen erst bei stabileren Versuchen verringern.

UE-C++-Kompilierung, Chaos-Laufzeit und Animations-Retargeting sind weiterhin **ungetestet**. Die Godot-Ergebnisse gelten nicht als Unreal-Abnahme.

## Update 14 – Standbein und Landung (experimentell)

Neues optionales Profil `stepping_stance`: Lastfreigabe weiterhin über sechs aufeinanderfolgende Messungen (mind. halbes Körpergewicht, konfigurierter Standbeinanteil); zusätzlich horizontaler Fangpunktabstand < 20 cm zum Standfuß. Nach Freigabe: räumliche Standbein-IK mit 15 % Zielblend und 1,5 cm zusätzlicher Streckreserve, Schwerpunktgeschwindigkeit statt Beckenvelocity für begrenzte externe Balancehilfe, reduzierte Vorwärtsgeschwindigkeit. Im letzten Drittel des Schwungs begrenzte vertikale, gleich/entgegengesetzte Fuß-Becken-Dämpfung (45 N/(m/s), max. 90 N). Landung benötigt vier aufeinanderfolgende Samples mit bestätigtem Kontakt, < 13 cm horizontalem Zielfehler und |v_y| < 0,35 m/s; max. 24 weitere Ticks Wartezeit. Keine Teleports; vorhandene externe Rumpf-/Beckenhilfen bleiben.

Vergleich mit unverändertem `stepping_spatial_load`: Godot 4.8, 120 Hz, Motorfaktor 1,5, Geschwindigkeit 0,6 m/s, Schrittschwelle 0,08 m, Kontaktmodus settled, Lastgrenze 25 N, Lastanteil 60 %. 8 s mit Brustimpuls 40 Ns nach 2 s im Standfall; 30 s ohne diesen Impuls. Gehfall beginnt nach 1 s. Jeweils dieselben Einstellungen innerhalb eines Vergleichs.

| Dauer / Profil | Stand: min. Becken | Stand: max. Brustneigung | Stand: max. Drift | Stand: bestätigte Landungen / gestartete Schritte | Gang: min. Becken | Gang: bestätigte Landungen / gestartete Schritte |
|---|---:|---:|---:|---:|---:|---:|
| 8 s Basis | 0,827 m | 30,4° | 0,309 m | 0/1 | 0,099 m | 0/2 |
| 8 s neu | 0,829 m | 31,1° | 0,298 m | 0/1 | 0,099 m | 0/2 |
| 30 s Basis | 0,169 m | 93,0° | 0,648 m | 0/9 | 0,099 m | 0/2 |
| 30 s neu | 0,683 m | 59,9° | 0,658 m | 0/17 | 0,099 m | 0/2 |

30-s-Neuprofil: 11 Lastfreigaben, 11 Landungsversuche, 133 Dämpfungsticks, 759 Standbein-IK-Ticks im Standfall, keine bestätigte Landung. Im Gangfall blockierten beide Transfer-Versuche; auch ein 50-%-Versuch über 8 s änderte das nicht. Alle gemessenen Körperwerte endlich. Keine Gates A–C bestanden. Stärkere dauerhaft aktive Standbein-IK (45 % und später 15 %) wurde verworfen, da die Figur im 8-s-Standtest stürzte. Die ausgewählte 15-%-Variante ist nur nach Schrittfreigabe aktiv.

UE: `bUseStanceFeedback=false` als separater Opt-in-Prototyp bei einseitigem Raycast-Support: Standbein-IK, COM-Geschwindigkeitsfeedback und begrenzte paarweise Dämpfung des bodennahen abwärts bewegten freien Fußes. Raycast ist keine Messung der Normalkraft; Lastfreigabe und Landungsautomat aus dem Godot-Test sind **nicht** in Chaos integriert. Kein UE-Build/PIE ausgeführt. Lokale Tests: A/B mit/ohne Flag, Gelenkachsen, gegensinnige Kräfte, wirkliche Kontakte und Normalkräfte, Drift, Sturz und Wiederanlauf. Animation-Referenz und Standbeinfeedback zunächst separat testen.

Portabler Test:
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -I Source/WrestlingPhysics/Public Tools/LegIKTests/test_stance_control.cpp -o /tmp/wp_stance_test
/tmp/wp_stance_test
```
120.801 Dämpfungssamples plus Grenzfälle bestanden; Kraftgrenzen, Dissipation relativer Bewegungsenergie und Freigabegrenzen geprüft. Die C++-Transferfunktion ist eine vorbereitete reine Berechnung, noch ohne UE-Messadapter. Die Godot-Version bildet ihre Freigabebedingungen separat ab.

Nächster Fokus: Ursache der blockierten Lastfreigabe isolieren (Fangpunkt und Standfußausrichtung separat aufzeichnen), kontrollierte Doppelstützphase und verlässliche Landungen vor fortlaufendem Gehen. 

## Update 15 – Fangpunktdiagnose, geglättete Lastfreigabe und erste bestätigte Landung

Das bestehende Profil `stepping_stance` bleibt unverändert in seiner Regelung. Neu sind pro Transfer-Sample die Kontakt-, Last-, Anteil- und Fangpunktbedingungen (sowie a posteriori die längste gültige Serie). Die Diagnoseausgabe enthält `transfer_diagnostics` und `transfer_trace` mit Tick, Swing-Seite, Roh-Standbeinlast, Roh-Gesamtlast, Mittelpunktabstand, Abstand zur projizierten Kapsel, Kontakt-/Last-/Anteil-/Fangpunktstatus und geglätteten Kräften. Der projizierte Fuß ist nur eine geometrische Annäherung (Kapselachse 8 cm Halbsegment, 7 cm Radius), kein tatsächliches Stützpolygon und kein Druckmittelpunkt.

Neue optionale Profile:
- `stepping_capture`: Fangpunkt maximal 8 cm außerhalb der projizierten Fußkapsel, 108 statt 72 Ticks Transfer-Timeout, COM-Geschwindigkeitsdämpfung während der Doppelstützphase und Neubestimmung eines begrenzten Schwungfußziels bei Freigabe.
- `stepping_capture_filtered`: zusätzlich geglättete gemessene Stand-/Gesamtlast (EMA alpha 0,2 pro Tick bei 120 Hz, Reset bei neuer Transferphase bzw. fehlendem Kontakt). Rohkontakt und min. 25 N Roh-Standbeinlast bleiben für jeden Freigabetick verpflichtend (bei Standard-Lastschwelle). Sechs plausible aufeinanderfolgende Ticks weiterhin erforderlich. Landung unverändert streng wie Update 14.

Godot 4.8, 120 Hz, Motorfaktor 1,5, step trigger 0,08 m, settled, Lastgrenze 25 N. Standfall 8 s mit Brustimpuls 40 Ns nach 2 s. Gangfall ab 1 s. Die Gehgeschwindigkeit ist ein Sollwert, keine behauptete tatsächlich erreichte Geschwindigkeit.

| Profil / Sollwert / Lastanteil | Stand: min. Becken | Stand: Landungen/Starts | Gang: min. Becken | Gang: Landungen/Starts |
|---|---:|---:|---:|---:|
| stance / 0,6 / 60 % | 0,829 m | 0/1 | 0,099 m | 0/2 |
| capture / 0,6 / 60 % | 0,849 m | 0/1 | 0,099 m | 0/1 |
| capture_filtered / 0,6 / 60 % | 0,836 m | 1/1 | 0,099 m | 0/1 |
| capture_filtered / 0,6 / 55 % | 0,835 m | 1/1 | 0,099 m | 0/2 |
| capture_filtered / 0,3 / 60 % | 0,836 m | 1/1 | 0,159 m | 0/2 |
| capture_filtered / 0,3 / 55 % | 0,835 m | 1/1 | 0,151 m | 0/2 |
| stance / 0,15 / 55 % | 0,829 m | 0/1 | 0,116 m | 0/2 |
| capture_filtered / 0,15 / 55 % | 0,835 m | 1/1 | 0,657 m | 1/7 |

Bei 0,6 m/s und 60 % war die längste gültige Rohserie beim alten Gehprofil drei Ticks (28/144 insgesamt, Fangpunkt 88/144, Kontakt 144/144, Gewicht 125/144, Anteil 83/144). Mit projizierter Fußkapsel und neuer Transferregelung war der Fangpunkt 108/108 gültig, aber die übrigen Bedingungen nur für maximal zwei Ticks gleichzeitig. Filterprofil ermöglicht eine bestätigte Ausgleichslandung (Tick 314 bei 60 %, Tick 303 bei 55 %); im sehr langsamen Gehfall erste bestätigte Landung bei Tick 277 (2,31 s), vier Freigaben, sieben Versuche. Kein Nachweis eines vollständigen alternierenden Schrittzyklus. Brustneigung 56,8°, max. Drift 0,580 m im 8-s-Gehfall bei 0,15 m/s/55 %.

30-s-Test ohne Standimpuls: Filterprofil bei 0,6/60 % min. Becken im Stand 0,624 m, im Gang 0,099 m, keine Landung. Bei 0,15/55 % Stand 0,668 m, 73,0° Brustneigung, Drift 0,642 m; Gang 0,099 m, 1/10 Landungen, Sturz. Kein Gate A–C erreicht. Externe Balancehilfen aktiv. Neue Profile sind keine endgültige Bewegungssteuerung.

Portabler C++-Test `Tools/LegIKTests/test_transfer_filter.cpp`: 63.630 Filter-Samples plus Grenzfälle (verlorener Kontakt, ungültige Werte, Last- und Fangpunktgrenzen, Dwell) mit C++17 und UBSan bestanden. `TransferFilter` ist für 120 Hz ausgelegt, nicht an Unreal-Tick gebunden. UE ergänzt ausschließlich optionalen Debug-Fangpunkt (`bDrawCaptureDebug=false`, Magenta-Markierung auf Basis massengewichteter Geschwindigkeit und Raycast-Höhe). Keine Änderung der UE-Motorkräfte. Keine gemessene Chaos-Last, keine Filterintegration, kein UE-Build/PIE. Lokal Debug-Koordinaten, Einheiten, Support-Höhe und tatsächliche Kontaktimpulse prüfen; erst danach Filter im festen Physiktakt anbinden.

Nächster Fokus: zweiter (linker) Schritt, getrennte Landungsfehler (Bodenkontakt, Zielabstand, Vertikalgeschwindigkeit), adaptive Fußziele und reproduzierbare Schrittfolge ohne externe Kraftverstärkung.

## Update 16 – adaptive Fußziele und strengere Abhebe-Diagnose

Ergänzt: getrennte Landungsbedingungen (Kontakt, horizontaler Zielabstand, Vertikalgeschwindigkeit, alle gleichzeitig), Rohdaten in `landing_trace`, Landepose-Serien in `landing_motion` (Tick, Seite, Ticks ohne Roh-Bodenkontakt, horizontale Verschiebung seit Freigabe). Die bisherige Landebestätigung allein beweist keinen echten Schritt. Zusätzlich wird `airborne_landings` nur bei mindestens zwei Messungen ohne Roh-Bodenkontakt und mindestens 5 cm horizontaler Bewegung gezählt; die beiden kontaktfreien Ticks müssen nicht zusammenhängend sein, also auch dieses Maß ist noch kein vollständiges Gang-Gate. **Nachprüfung Update 15:** die früher bestätigte rechte Landepose im sehr langsamen Gehversuch hatte 0 kontaktfreie Ticks und 3,27 cm Verschiebung. Die Ausgleichslandepose hatte ebenfalls 0 kontaktfreie Ticks und 2,40 cm Verschiebung. Beide waren keine vollständigen Abhebe-/Landeschritte.

Optionale neue Profile (Godot):
- `stepping_adaptive`: begrenztes pelvis-/capture-basiertes Fußziel, bis 65 % der Schwungphase maximal 3 mm/Tick nachgeführt; danach fix. 30 cm horizontale Reichweite, mind. 10 cm nomineller Seitenabstand bei neuer Zielwahl; ungültige neue Ziele werden nicht übernommen. 8 cm Schwungbogen, max. 36 zusätzliche Landeticks.
- `stepping_adaptive_assist`: zusätzlich gegensinnige Fuß-/Becken-Schwungkraft max. 90 N, Diagnosehilfe, keine echte Muskelmodellierung.
- `stepping_microstep`: erste Landung unverändert; ab folgender Freigabe kleineres Ziel vom gemessenen freien Fuß aus, 9 cm Vorwärtsvorschlag, max. 14 cm horizontale Zieländerung und 10 cm nominaler Seitenabstand. Keine Veränderung der bisherigen Landegate-Schwellen.
- `stepping_microstep_assist`: zusätzliche 90-N-Paarkraft erst nach erster Landepose.
- `stepping_lift_probe`: Kurzschrittprofil mit separater begrenzter vertikaler Fuß-Becken-Paarkraft (max. 180 N) bei gemessenem Standfußkontakt und während der ersten 65 % der Schwungphase. Verworfen für produktive Nutzung, da Stand und Gang schlechter werden.

Vergleich: Godot 4.8, 120 Hz, Motorfaktor 1,5, Geschwindigkeit 0,15 m/s Sollwert, 55 % Lastanteil, settled, 25 N Lastschwelle, Schritt-Schwelle 0,08 m. 8 s, Standfall 40 Ns Stoß nach 2 s; Gehfall ab 1 s. Alle Versuchskörper bleiben physikalisch simuliert, externe Balancehilfen bestehen.

| Profil | Gang: min. Becken | Landeposen/Starts | Abgehoben + versetzt | Mittl. Fußbahnfehler | Maximale horizontale Landeabweichung |
|---|---:|---:|---:|---:|---:|
| capture_filtered (Update 15) | 0,657 m | 1/7 | 0 | 28,5 cm | 51,0 cm |
| adaptive | 0,182 m | 0/2 | 0 | 17,1 cm | 22,8 cm |
| adaptive_assist | 0,179 m | 0/2 | 0 | 16,6 cm | 21,8 cm |
| microstep | 0,657 m | 3/7 | 0 | 10,1 cm | 13,2 cm |
| microstep_assist | 0,657 m | 3/8 | 0 | 10,2 cm | 13,2 cm |
| lift_probe | 0,126 m | 0/1 | 0 | 13,8 cm | 16,7 cm |

Kurzschritte: rechte, linke, rechte Landepose bei Tick 277, 625, 772, jeweils 0, 1, 0 kontaktfreie Ticks und 3,27 / 1,33 / 6,92 cm horizontale Verschiebung. Bodenkontakt 17/17 bei Landewartezeit, Zielabstand 12/17 gegenüber 4/81 bei Basis, Geschwindigkeit 17/17. Die Fehlerwerte sind nicht gepaarte gleiche Zieltrajektorien; neue Ziele sind absichtlich kleiner. Standfall unverändert eine Landepose, keine Abhebe-Landung. Der Hebeversuch war aktiv (28 Kraftticks im Gehfall, max. 177 N) und verschlechterte die Stabilität.

30-s-Versuche ohne Standstoß: `microstep` sechs abwechselnde Landeposen / 13 Starts, null Abhebe-Landungen, Becken min. 0,099 m, Sturz; Stand min. 0,668 m. `lift_probe` keine Landepose im Gehfall, Becken min. 0,125 m, Stand min. 0,177 m. Keine Gates A–C erreicht. Keine neue UE-Laufzeitlogik. 

C++-Vorbereitung `WPFootPlacement.h` (SI, engine-unabhängig) mit gespiegelter begrenzter Zielwahl, kurzem Folgeziel, maximaler Nachführungsrate, Kontakt-/Verschiebungsdiagnose und vier-Tick-Landegate. `test_foot_placement.cpp`: 20.402 gespiegelte Eingaben plus Grenzfälle mit C++17 und UBSan bestanden. Noch kein Chaos-Adapter; die GDScript-Profile bilden die Konzepte separat ab. Konkrete nächste Aufgabe: Fußhebung als isolierten Einbeinversuch messen (Ausgangslast, Kniebeuge- und Hüftachsen, tatsächliche Gelenkreaktion, Bodenfreiheit), ohne Zielabstands-Gate als erfolgreichen Gang zu interpretieren. UE-Build und PIE bleiben offen.

## Update 17 – isolierte Kniekalibrierung und Laufangriffs-Vorbereitung

Die bisherigen Godot-Kniegelenke waren symmetrisch auf ±50° begrenzt, obwohl der IK-Solver bis 85° Flexion anfordert. Neues reproduzierbares `leg_probe.gd` verwendet dieselben Beinsegmentmaße/Massen, aber eine **fixierte Beckenaufnahme**, ein Bein und einen ebenen Boden; drei unabhängige Fälle. Hip/Knee/Ankle-Torques begrenzt, keine Positionssprünge. Testdauer 8 s, 120 Hz, Zielplateaus 0/30/60/80/30/0°. Das ist keine Einbeinbalance oder Gehprüfung. Die drei Füße hatten in allen 30 aufgezeichneten 30-Hz-Samples der ersten und letzten Sekunde Bodenkontakt.

```sh
godot --headless --path Tools/PhysicsProbe --script leg_probe.gd --fixed-fps 120
```

| Godot-Scharnierparameter | Istwinkel bei 80° Ziel | Max. gemessene Kniebeuge | Max. geometrische Bodenfreiheit | Max. Constraint-Ankerabstand |
|---|---:|---:|---:|---:|
| -50° / +50° (alt) | 50,2° | 50,7° | 8,0 cm | 0,45 mm |
| -85° / +5° (falsches Vorzeichen) | 5,1° | 5,3° | 8,7 cm | 0,29 mm |
| -5° / +85° (kalibriert) | 75,8° | 75,9° | 14,6 cm | 0,06 mm |

Kalibriertes Einzelbein am 80°-Plateau: 14,5 cm Bodenfreiheit, kein Rohkontakt; am Ende wieder Kontakt und 0,28° Flexion. Die Messung bestätigt das Vorzeichen ausschließlich für GodotPhysics3D. Die falsche Konvention bewegt trotzdem die Hüfte und kann daher eine Fußhebung ohne entsprechende Kniebeugung erzeugen.

Ganzkörper: optionale Profile `stepping_anatomical` (Knie -5°/+85°), `stepping_anatomical_ankle` (zusätzlich direkte horizontale Schwungfußorientierung), `stepping_anatomical70` / `stepping_anatomical60` (Obergrenzen 70°/60°, Solverziel 65°/55°). Alle erben Kurzschrittregelung; bestehende Profile unverändert. Neu: signierte projizierte Kniebeugemessung, Anzahl/längste Serie kontaktfreier Ticks und maximal geschätzte Bodenfreiheit pro Landepose. 8 s, Motor 1,5, Geh-Soll 0,15 m/s, 55 % Standbeinanteil, settled, 25 N, Schwelle 0,08 m, Standstoß 40 Ns nach 2 s.

| Profil | Gang: min. Becken | Gang: max. Brustneigung | Gang: Landeposen/Starts | Abhebe-/Verschiebungsindikator | Max. Knie (Schwung) |
|---|---:|---:|---:|---:|---:|
| microstep (Basis) | 0,657 m | 56,8° | 3/7 | 0 | 51,7° |
| anatomical | 0,099 m | 88,7° | 2/5 | 1 | 85,4° |
| anatomical_ankle | 0,100 m | 84,2° | 1/5 | 0 | 81,6° |
| anatomical70 | 0,541 m | 56,6° | 1/6 | 0 | 70,5° |
| anatomical60 | 0,631 m | 52,0° | 3/7 | 0 | 60,4° |

Der Indikator bei anatomical ist **kein nachgewiesener Abhebe-Schritt**: linke Landepose Tick 687, 5,45 cm horizontal, zwei nicht aufeinanderfolgende Rohkontakt-Ausfälle, max. zusammenhängend ein Tick, max. geometrische Bodenfreiheit 0. Die stärkere Flexion führt zum Sturz; auch 0,10 m/s und 60 % Lastschwelle lösen das Problem nicht. 30-s-anatomical ohne Standstoß: Stand und Gang min. Becken 0,099 m; Gang 2/5 Landeposen, kein belastbarer Abhebe-Schritt. Keine Gates A–C erreicht. 60°-Variante ist ein begrenzter Vergleich, kein Standardwechsel.

UE: optionales `bDrawKneeDebug=false` zeigt gemessene Flexion und seitlichen Anteil in Thigh-Restkoordinaten. `WPKneeCalibration.h` reine Rechnung, 34.441 gespiegelte Winkel-Samples und Grenzfälle C++17/UBSan bestanden. Chaos-Scharnierparameter werden **nicht** aus Godot übernommen; existing UE-Drehachsen, Parent-Offset, Vorzeichen und tatsächliche Grenzwinkel erst lokal mit Fixture abgleichen. UE-Kompilierung / PIE offen. 

Laufangriffe: separater C++-Zustandsautomat `WPRunningMove.h` als Vorbereitung, Big Boot / Clothesline / Shoulder Block, Eintritt ab 2 m/s gemessener Vorwärtsgeschwindigkeit und frischem Standfußkontakt, Phasen Vorbereitung/Aktiv/Erholung, sofortige Freigabeunterbrechung bei fehlendem Kontakt, Sturz oder Limp. 792 Phasen-/Abbruchtests bestanden. Keine Motorziele, Hitboxen, Schadens-/Kollisionsimpulse oder Inputbindung in UE. Das Modell ist **kein spielbarer Move**. Siehe RUNNING_MOVES.md.
