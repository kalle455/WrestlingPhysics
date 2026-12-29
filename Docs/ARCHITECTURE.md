# Architektur und Meilensteine

## M0 — Grundstruktur (UNGETESTET)
WPPhysicsFighter erzeugt starre Körper und Constraints einmalig im BeginPlay. Es werden keine Bewegungsanimationen abgespielt.
Jede Frame-Aktualisierung läuft vor dem Physikschritt. Gelenkmotoren nehmen eine relative Zielorientierung und Winkelgeschwindigkeit als Eingabe, begrenzen das Drehmoment und applizieren Gegenkräfte. Prozedurale Laufpose ist ein erster Regelungsversuch. Chaos-Substepping ist konfiguriert; die eigenen Regler laufen noch nicht im Substep-Callback. Eine Abhängigkeit von Render-FPS ist möglich.

Die Beckenregelung bringt künstliches externes Drehmoment und horizontale Kraft ein; sie ist nur bei erkanntem Fußkontakt aktiv. Dadurch ist der Ansatz ein Hybrid und keine reine Fuß-Boden-Lokomotion. Fußsonden sind Raycasts, keine zuverlässige Messung der tatsächlichen Stützkraft. Drei kurze Sonden pro Fuß und ein Stützsegment aus den erkannten Kontakten approximieren die Stütze. Bei einseitigem Kontakt wird nur dieser Fuß berücksichtigt. Nach Sturz bleibt der Zustandsmerker gesetzt; automatische Erholung fehlt. Reset versetzt die Körper absichtlich zurück.

Knie und Ellbogen nutzen jetzt eine sagittale Twist-Achse mit gesperrtem Swing und versetztem Winkelmittelpunkt. Der angestrebte Flexionsbereich beträgt -5 bis 95 Grad; Vorzeichen und tatsächliche Referenzrahmen müssen in Chaos geprüft werden. Übrige Gelenke nutzen provisorische Swing-/Twist-Kegel. Finger fehlen. Kollisionskörper können im Startzustand teilweise überlappen; dies muss lokal geprüft und korrigiert werden. Massen und Reglerparameter sind Startwerte, nicht kalibriert.
Debug-Kapseln sind bewusst keine finalen Charaktermodelle.

## M1 — Körperstabilität (begonnen, UNGETESTET)
- Implementiert: einachsige Knie-/Ellbogengelenke, kontaktbasierte Schwerpunktregelung, radiale Stick-Totzone, zeitgefilterte Sturzerkennung und Fehlererkennung für nicht-finite Körperzustände. Motorabschaltung im Fehlerfall ist implementiert; sichere Wiederherstellung muss noch validiert werden.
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

## M1.2 – 20-Body-Humanoid (UNGETESTET in UE)
Die Körperstruktur umfasst jetzt drei Wirbelsäulensegmente, Hals, beide Schlüsselbeine und beide Hände als zusätzliche starre Bodies. 19 Constraints verbinden sie. Leichtere Gelenke erhalten niedrigere PD-Gewinne. Jede der 20 Kapseln ist einem eindeutigen Render-Knochen zugeordnet. Finger und Zehen bleiben abhängige Pose-Knochen; die Bewegung der Hände wird durch die Handkapseln getragen.
