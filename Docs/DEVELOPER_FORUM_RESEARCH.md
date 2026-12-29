# Entwicklerforen und technische Referenzen

## Befunde und Anwendung
- [Epic Forum: Active Ragdoll / prozedurale Balance](https://forums.unrealengine.com/t/how-i-spent-weeks-fighting-ue5-physics-to-create-a-gta-4-rdr2-style-active-ragdoll-and-the-exact-blueprint-to-do-it/2851065) beschreibt als Community-Erfahrungsbericht durchgehende Simulation, Fußziele und IK als Zielgenerator für Gelenkmotoren. Für unser Projekt ist die Trennung von Fußzielplanung und physikalischer Ausführung relevant. Einzelne beschriebene API-Aufrufe oder Plugin-Verfügbarkeiten wurden nicht verifiziert; keine Blaupausen übernommen.
- [Epic Forum: Transition von Physical Animation zu Ragdoll](https://forums.unrealengine.com/t/how-to-smoothly-transition-physical-animation-into-ragdoll-v5-2/1237711): Community-Beitrag beschreibt die Regelung über Muskelstärke bei bereits simulierendem Körper. Unser Körper bleibt durchgehend physikalisch aktiv; direkte Motoren lassen sich im Schlaffmodus abschalten.
- [Epic Forum: Chaos Ragdoll Rigid Bodies not Falling Asleep](https://forums.unrealengine.com/t/chaos-ragdoll-rigid-bodies-not-falling-asleep-properly/2525665?page=2): Ein konkreter gemeldeter Konflikt zwischen Physical Animation Component und Solver-Konvergenz. Das ist kein allgemeingültiger Fehlernachweis für unseren Prototyp. Zusätzliche konkurrierende Regler vermeiden; später Chaos Visual Debugger verwenden und Problem reproduzieren.
- [Epic Forum: jittery ragdoll](https://forums.unrealengine.com/t/ragdoll-physics-jittery/526673) nennt Substepping als Lösungsansatz. [Offizielle UE-Dokumentation](https://dev.epicgames.com/documentation/unreal-engine/physics-sub-stepping-in-unreal-engine) bestätigt mögliche Stabilitätsvorteile kleinerer Physikschritte bei zusätzlicher CPU-Last. Projekt hat Substepping bereits eingeschaltet; eigene Regler laufen noch pro Renderframe. Ein späterer Fixed-Step-Regler benötigt eigene UE-Build- und Thread-Safety-Tests.
- [Epic Forum: Grabbing mit Active Ragdoll](https://forums.unrealengine.com/t/why-making-a-physics-based-game-on-ue-is-so-hard/1873113): Praxisproblem bei konkurrierenden Bewegungszielen und gehaltenem Objekt. Später Griffkraft begrenzen, Antrieb an den gehaltenen Körper anpassen und maximale Joint-Anchor-Distanz messen statt Gelenke unbeschränkt zu erzwingen.

## Konsequenzen
1. Erst Haltung stabilisieren, dann echte Schrittkontaktzustände entwickeln.
2. Position/Zielpose und Kräfte modular trennen; animierte Zielpose darf keine physikalischen Körper teleportieren.
3. Übermäßige konkurrierende Motoren vermeiden, Torque-Limits je Gelenk, Tests mit höhen-/winkel- und drift-basierten Messwerten.
4. Substeps und tatsächliche Chaos-Motoren per UE-Profil vergleichen. Community-Lösungen als Hypothesen behandeln, erst durch reproduzierbare Tests übernehmen.

Der aktuelle unabhängige Godot-Test unterstützt segmentierte Haltungsregelung. Er verifiziert nicht die Community-spezifischen Unreal-Lösungen.
