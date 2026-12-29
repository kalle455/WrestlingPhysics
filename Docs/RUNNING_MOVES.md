# Laufangriffe – WrestlingPhysics

Ziel: eigene, physikalische Wrestling-Moves aus tatsächlicher Bewegung. Kein Zurücksetzen der Position oder Geschwindigkeit, keine Animation, die Gegnerkörper festsetzt, keine erzwungene Hitanimation. Das Active Ragdoll reagiert auf tatsächliche Kollisionen.

## Erste drei vorbereitete Moves
| Move | Voraussetzung | Integration |
|---|---|---|
| Running Big Boot | Laufgeschwindigkeit, Standbein, freie Schwungseite | Laufphase → Standkontakt → animierte Zielpose über Gelenkmotoren → physikalischer Kontakt → Rücknahme/Balance |
| Running Clothesline | Laufgeschwindigkeit und stabile Stütze | Rumpf-/Armreferenz, tatsächliche Kollision, Weiterbewegung/Abbruch |
| Running Shoulder Block | Laufgeschwindigkeit und stabile Stütze | Rumpf-/Schulterreferenz, physikalischer Kontakt, Abfangen der Restbewegung |

Weitere geplante Moves: Running Dropkick und Flying Forearm (Gate D/E, Flug- und Landeregelung); Running Knee (Standbeinbalance); Spear (Kollision, Lagewechsel, Grapple-Übergang); laufender Bulldog (Greifsystem); Ringseil-Rückprall in einen Laufangriff (Seilphysik). Diese sind keine vorhandenen spielbaren Funktionen.

## Protokoll
`WPRunningMove::Controller` läuft bei 120 Hz in einem zukünftigen festen Physiktakt. Begin nur aus Idle, frischem gemessenem Standkontakt und mindestens 2 m/s Vorwärtsgeschwindigkeit. Phasen sind getrennt und geben lediglich einen Pose-Blend-Wert und eine Aktivitäts-/Kollisionsfreigabe aus. Kein Schaden, keine Zielposition eines Gegners und keine Physikkraft im Modell. Die Kollision selbst muss später durch Chaos bestätigt werden. Abbruch bei verlorenem frischem Kontakt, Sturz oder Limp; Reset vor erneutem Start. Kein dauerhaftes Halten der Figur in einer Pose nach Abbruch.

Big Boot wird als erster Laufangriff umgesetzt, sobald Lauf und Einbeinbalance stabil sind. Bei der späteren Posekalibrierung getrennt prüfen: Fußfreiheit, Gelenkgrenzen, Motorleistung, Momentum, Standbeinwechsel, Kontakt ohne Durchdringen, Erholung bei verfehltem Kontakt. Der Move-Input darf keinen künstlichen Geschwindigkeitssprung auslösen.

## Abnahme
- UE-Build und PIE, reale Kontaktmessung, feste Physikschritte.
- Ablehnung bei Stand, zu langsamem Lauf, fehlendem Kontakt und Ragdoll.
- Angriff aus echtem Lauf, sichtbarer freier Schwungfuß, kein Teleport.
- Treffer/Fehlschlag getrennt; nur tatsächliche physikalische Kollision zählt.
- Reaktion auf unterschiedliche Gegnergewichte, Sturz und Wiederaufstehen.
- Controller-/Tastaturbindung erst nach lokal geprüftem Adapter.

Stand: 792 portable Phase-/Abbruchtests bestanden. Keine UE-Laufzeitintegration oder fertige Move-Animation.
