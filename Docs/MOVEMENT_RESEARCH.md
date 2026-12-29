# Referenzanalyse für das eigene Bewegungssystem

Recherchegrundlage: öffentlich zugängliche Trainingsbeschreibungen und Gameplay-Berichte. Es wurden Beschreibungen/Materialtexte ausgewertet; die genannten Videos wurden hier nicht vollständig abgespielt oder bildweise analysiert. Keine bestehenden Animationen, Charaktere, Moveset-Datensätze oder Spieloberflächen übernommen.

## Beobachtungen aus Pro-Wrestling-Training
- Trainingsprogramme behandeln Footwork, Ringposition, Richtungswechsel, Tempo/Bremsen, Fallen/Rollen, Aufstehen, Distanz und Timing gemeinsam. Bei Körperkontakt muss die Beinarbeit mit dem Oberkörper koordiniert werden.
- Seilarbeit lebt auch vom Timing und von Positionierung; eine reine automatische Rückprallkraft reicht für glaubwürdige Spielbewegung nicht.
- Wechsel zwischen Griffen und kontrollierten Haltepositionen sind eigenständige Übergänge.

Quellen:
- [Pure Pro Wrestling, Level 1 training curriculum](https://pureprowrestling.net/wp-content/uploads/2023/01/Adult-Training-Level-1.pdf)
- [WFPC, Pro Wrestling Training Program](https://wfpc.ca/pro-wrestling-training-program/)
- [Relentless School of Pro Wrestling, Running the Ropes (Videobeschreibung)](https://www.youtube.com/watch?v=iOfZvs4A7wQ)

## Referenz WWE-Spiele
- WWE 2K22 beschreibt reaktionsfähigere Steuerung, dynamische Bewegungsanimationen und präzisere Verbindungen bei Moves.
- WWE 2K25 beschreibt auf Xbox Wire fließende Wechsel zwischen Griffen und Kontern im Chain Wrestling. Diese Interaktion ist ein Qualitätsmaßstab, die Eingabe-/Minispielgestaltung wird nicht übernommen.

Quellen:
- [2K, WWE 2K22 Ringside Report](https://newsroom.2k.com/news/wwer-2k22-ringside-report-unveils-9-minutes-of-gameplay-footage-with-developer-commentary)
- [Xbox Wire, WWE 2K25 gameplay report](https://news.xbox.com/en-us/2025/03/06/wwe-2k25-the-island/)

## Anforderungen an WrestlingPhysics
1. Neutraler Stand: leicht gebeugte Knie, Fußabstand, kontrollierter Schwerpunkt, Oberkörper aufgerichtet und Kopf stabil.
2. Physikalischer Gang: Stützbein und Schwungbein getrennt, Schrittziel aus projiziertem Schwerpunkt und Geschwindigkeit, Fußkontakt, Standfuß-Haltung und Übergang in nächsten Schritt. Seitwärts, Rückwärts, Drehungen und Abbremsen folgen.
3. Reaktion: Nach Stoß Gewichtsverlagerung und kontrollierter Ausgleichsschritt; Übergang zu aktiver Sturzreaktion bei Verlust der Balance. Kein Positionssprung.
4. Greifen: Reichweite/Handkontakt → begrenzter temporärer Joint → Lastübertragung → bewusstes oder lastbedingtes Lösen. Griffwechsel und Konter sind eigene Zustandsübergänge.
5. Ring: Kollision und elastische Seile mit echten Kontaktpunkten. Aktiver Körper bereitet Richtungswechsel vor, Seilimpuls hängt von Geschwindigkeit und Kontakt ab. Ringkante/Turnbuckle erst nach Basisbalance.
6. Move-Ausführung: Zielposen, motorische Beschränkungen, Massentransfer und Kontaktpunkte als eigene Verfahren. Jede Bewegung bleibt unterbrechbar und abhängig von Körperposition.

## Testpriorität nach unabhängigem Physics Probe
Der erste externe Test zeigt, dass die derzeitige sinusförmige Laufpose und relativ schwache globale Drehmomentregelung allein keine aufrechte Ruhepose oder stabilen Schritte erreichen. Einfache Vervielfachung der gemeinsamen Drehmomentgrenze hat in Godot bei höheren Werten erhebliche Gelenkstreckung ausgelöst. Deshalb zuerst torso-spezifische Stabilisierung, belastungsabhängige Haltung, Schwerpunkt- und Fußzielregler untersuchen; keine Übertragung hoher globaler Gains in Chaos ohne eigene Kalibrierung.
