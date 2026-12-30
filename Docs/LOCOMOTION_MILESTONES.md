# Priorität: menschliche Fortbewegung (vor Wrestling-Moves)

Ziel: Ein eigenständiger, physikalisch simulierter Humanoid, der sich wie ein Mensch bewegen kann. Keine Übernahme von Animationen, Figuren oder Assets bestehender Spiele. Die sichtbare Figur folgt dem simulierten Skelett. Die folgenden messbaren Schwellen sind vorgeschlagene erste Entwicklungs-Gates, keine erreichten Ergebnisse oder biomechanische Normwerte.

| Gate | Mindesttest in Unreal/Chaos (noch **offen**) |
|---|---|
| A – Stand | 30 s ohne Eingabe: Becken über 0,7 m, Brustneigung unter 30°, horizontaler Drift unter 15 cm; kein Teleport, kein Fixieren im Raum. |
| B – Balance | Kleine kontrollierte Stöße aus vier Richtungen; Kontaktwechsel und Ausgleichsschritte, anschließend wieder stabil stehen; stärkere Stöße dürfen zum Sturz führen. |
| C – Gehen | Mindestens 10 aufeinanderfolgende wechselnde Schritte, geradeaus bei 0,5–1,5 m/s, kontrollierter Start/Stopp, kein Sturz. Danach Kurven, seitliche und rückwärtige Schritte. |
| D – Rennen | Kontrollierte Beschleunigung vom Gehen auf 2–3 m/s, zyklische Stand-/Schwung-/Flugphasen, Abbremsen ohne unkontrollierten Fall. |
| E – Springen | Beidbeiniger Absprung nach aktiver Knie-/Hüftbeugung, beide Füße lösen sich vom Boden, Schwerpunkt folgt Flugbahn, Landung mit gebeugten Knien, Stand innerhalb von 2 s. Kein zweiter Absprung ohne neuen Bodenkontakt. |
| F – Integration | Wechsel Stand ↔ Gehen ↔ Rennen ↔ Springen ↔ Ragdoll; Eingabe Tastatur/Controller, keine Capsule-Teleportation, keine unendlichen Kräfte. Bei Verlust des Gleichgewichts muss der Körper tatsächlich stürzen dürfen. |

## Benötigte Reihenfolge
1. Kontaktzustand aus tatsächlichen Bodenberührungen/Normalkräften, statt nur der Fußhöhe schätzen.
2. Schwerpunkt (massen- und geschwindigkeitsgewichtet), Stützpolygon und Lage des vorhergesagten Fangpunkts; Standbein belasten, bevor das Schwungbein frei wird.
3. Schrittplanung mit begrenzter Reichweite, wechselnder Beinwahl und Zielvalidierung auf Boden.
4. Gelenkziele für Hüfte, Knie und Knöchel (Knie beugen in der korrekten Ebene), Fußbahn und Landedämpfung. Aktueller Diagnose-Fußkraftregler ist keine finale Muskelsteuerung.
5. Regelung der Fortbewegungsgeschwindigkeit und Richtungen; erst langsames Gehen, dann längere/raschere Schritte.
6. Sprungvorbereitung, Absprungkraft ausschließlich bei echtem Bodenkontakt, ballistische Flugphase, Landereaktion.
7. Physikalische Grapples, Ringseile und weitere Wrestling-Funktionen erst auf dieser Grundlage.

## Lokale Prüfung
- Unreal-Projekt in installierter UE-Version öffnen, kompilieren, Testmap/Physics Asset einrichten und jeden Gate-Test separat aufzeichnen.
- Testmatrizen bei 30/60/120 Render-fps mit festem Physikschritt bzw. Substepping vergleichen; feste Startpose und Bodenmaterial.
- Loggen: COM, Beckenhöhe, Brustrotation, tatsächliche Fußkontakte, Kraft-/Drehmomentgrenzen, Abstand von Constraint-Ankern, Fußschlupf, Schrittfolge, Flug- und Landedauer. Grenzwerte zunächst auf dem eigenen Rig kalibrieren.
- Godot-Diagnose dient nur als frühe Konzeptprüfung. Sie hat andere Gelenk-/Kontaktmechanik, vereinfachte Kontaktabschätzung und externe Hilfskräfte; Ergebnisse gelten nicht als UE-Tests.

### Update 14 – Zwischenstand
Optionale Standbeinregelung und Landedämpfung hinzugefügt; siehe PHYSICS_PROBE.md. Im unabhängigen 30-s-Test verbesserte sich die minimale Beckenhöhe von 0,169 auf 0,683 m, aber Brustneigung (59,9°) und Drift (0,658 m) verfehlen Gate A; keine bestätigten Landungen und keine erfolgreichen Gehschritte. Alle Unreal-Gates bleiben offen. Vor Freigabe des UE-Flags reale Kontakt-/Lastdaten, Einzelgelenke und Übergänge prüfen.

### Update 15 – Zwischenstand
Erste bestätigte Ausgleichslandung nach Stoß und erste bestätigte Landung im sehr langsamen Gehversuch (0,15 m/s Sollwert, 55 % Lastanteil) in Godot; nachfolgende Schritte scheitern, 30-s-Gehfall stürzt. Keine Unreal-Gates erreicht. Transfer-Filter als getestete C++-Vorbereitung und optionaler UE-Debug-Fangpunkt vorhanden; Chaos-Kontaktadapter und eigentliche Motorsteuerung weiterhin offen. Details: PHYSICS_PROBE.md.

### Update 16 – Zwischenstand
Kurzschrittprofil erreicht drei abwechselnde Landeposen in 8 s und sechs in 30 s; keine davon erfüllt die zusätzliche Abhebe-/Verschiebungsdiagnose. Auch die Landeposen aus Update 15 waren keine nachgewiesenen vollständigen Schritte. Direkter Abhebeversuch verschlechtert Stabilität. Fokus auf echte Entlastung und Fußhebung, danach Schrittfolge; sämtliche Unreal-Gates bleiben offen. Siehe PHYSICS_PROBE.md.

### Update 17 – Zwischenstand
Isolierte Gelenkkalibrierung mit fixiertem Becken: 75,8° Istkniebeugung bei 80° Ziel, 14,6 cm maximale Bodenfreiheit (vorher 8,0 cm). Freie Ganzkörperprofile bleiben instabil; keine bestätigten echten Gehschritte. Optionale Knie-Debugmessung für Chaos vorbereitet. Nutzerpriorität: Big Boot aus vollem Lauf; gemeinsamer Zustandsautomat für drei Laufangriffe vorbereitet, siehe RUNNING_MOVES.md. Erst Gate C/D und stabile Kontaktmessung, danach spielbare Move-Aktivierung.

### Update 18 – Gehen mit Lastwechsel
Der neue C++-Regler führt im unabhängigen Godot-Test 47 wechselnde Schritte über 15,20 m ohne Abbruch aus. In der separaten Standprobe beträgt die maximale horizontale Abweichung 7,1 cm in 30 s. Das sind Ergebnisse mit externer Balancehilfe. Die Unreal-Gates bleiben offen. Über `Test-Stride.cmd` lässt sich der experimentelle Geradeaustest getrennt von der bisherigen Sandbox starten. [Messwerte, Einschränkungen und lokale Prüfung](STRIDE_TEST.md). Vor dem Running Big Boot müssen insbesondere Standfußschlupf, Chaos-Kontakte, Bremsweg und der Übergang zum Rennen geprüft werden.
