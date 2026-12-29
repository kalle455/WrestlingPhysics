# Architektur und Meilensteine

## M0 — aktuelle Struktur (UNGETESTET)
WPPhysicsFighter erzeugt starre Körper und Constraints einmalig im BeginPlay. Es werden keine Bewegungsanimationen abgespielt.
Jede Frame-Aktualisierung läuft vor dem Physikschritt. Gelenkmotoren nehmen eine relative Zielorientierung und Winkelgeschwindigkeit als Eingabe, begrenzen das Drehmoment und applizieren Gegenkräfte. Prozedurale Laufpose ist ein erster Regelungsversuch. Chaos-Substepping ist konfiguriert; die eigenen Regler laufen noch nicht im Substep-Callback. Eine Abhängigkeit von Render-FPS ist möglich.

Die Beckenregelung bringt künstliches externes Drehmoment und horizontale Kraft ein; sie ist nur bei erkanntem Fußkontakt aktiv. Dadurch ist der Ansatz ein Hybrid und keine reine Fuß-Boden-Lokomotion. Fußsonden sind Raycasts, keine zuverlässige Messung der tatsächlichen Stützkraft. Schwerpunktprojektion und Unterstützungsfläche sind erst näherungsweise umgesetzt. Nach Sturz bleibt der Zustandsmerker gesetzt; automatische Erholung fehlt. Reset versetzt die Körper absichtlich zurück.

Anatomische Grenzen sind provisorische, symmetrische Swing-/Twist-Kegel. Knie und Ellbogen sind noch keine anatomisch korrekten Scharniere, Finger fehlen. Kollisionskörper können im Startzustand teilweise überlappen; dies muss lokal geprüft und korrigiert werden. Massen und Reglerparameter sind Startwerte, nicht kalibriert.
Debug-Kapseln sind bewusst keine finalen Charaktermodelle.

## M1 — Körperstabilität (höchste Priorität)
- Gelenkkoordinatensysteme und anatomische Knie-/Ellbogenlimits lokal prüfen. Selbstkollision kontrolliert konfigurieren.
- Ruhestellung stabilisieren; Gewinne für jedes Gelenk separat abstimmen und protokollieren.
- Kontaktkräfte, tatsächliche Stützfläche, Schwerpunktprojektion und Winkelgeschwindigkeiten erfassen.
- Physikregelung in geeigneten Chaos-Fixed-Step/Async-Callback verlagern und reproduzierbar prüfen.
- Fehlerzustand bei nicht-finiten Transformen erkennen; Verletzungen der Gelenklimits zählen und grafisch anzeigen.

## M2 — Fortbewegung
- Stütz-/Schwungbein-Zustandsmaschine, adaptive Fußplatzierung und standbezogene Kräfte.
- Schrittziele und IK als Zielgenerator, physikalische Motoren als Ausführung.
- Übergänge Stehen/Gehen/Rennen/Stolpern/Liegen/Aufstehen.
- Externe Beckenhilfe schrittweise reduzieren; keine Positions-Teleports während normaler Bewegung.

## M3 — Zwei Körper und Wrestling
- Greifen: temporäre Constraint-Verbindung mit begrenzter Last, Kraft und Freigabe.
- Kräfte an Kontaktpunkten statt pauschaler Trefferanimationen.
- Heben/Werfen mit Gewichtsverlagerung und physikalischem Schwerpunkt.
- Trefferreaktionen, Konter und Original-Moves auf Basis dieser Methoden.

## M4 — Ring
Elastische, kollidierende Ringseile (segmentierte Constraints), Turnbuckles, Ringkante, betreten/verlassen.
Später fünf Kämpferklassen, Gegner-KI, Spielregeln und Karriere. Keine aus bestehenden Spielen kopierten Assets oder Moveset-Datenbanken.
