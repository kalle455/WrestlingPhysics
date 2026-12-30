# Update 18 – Gehen, anhalten und wieder anlaufen

**Experimentell.** Der portable C++-Regler und die unabhängige Godot-Probe wurden ausgeführt. Windows-Starter, Unreal-Build, Chaos-Kontakte und Verhalten in Unreal sind ungetestet. Das Laufangriffssystem ist weiterhin getrennt. Es gibt noch keinen spielbaren Running Big Boot.

## Auf dem Windows-PC starten

1. UE 5.5 sowie Visual Studio 2022 mit „Spieleentwicklung mit C++“, MSVC und Windows SDK installieren. [Epic nennt für UE 5.5 mindestens VS 17.8](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.5).
2. Den vollständigen Projektstand in einen eigenen beschreibbaren Ordner entpacken. Eine offene Editorinstanz dieses Projekts schließen. Die Datei `Test-Stride.cmd` neben `WrestlingPhysics.uproject` doppelt anklicken. Der Starter sucht zunächst im Standardordner, dann in der Windows-Registrierung. Alternativ den Installationsordner `UE_5.5` auf die CMD-Datei ziehen. Sie installiert keine Software.
3. Der Starter baut das Editorziel für Win64 Development und startet die Engine-Karte `/Engine/Maps/Entry` mit `-game -WPStride -log`. Bei einem Buildfehler steht die Ausgabe unter `Saved/Logs/StrideBuild-*.txt`. Bei Startproblemen zuerst `Saved/Logs/WrestlingPhysics.log` prüfen. Falls die Engine-Karte nicht verfügbar ist, ein leeres Level ohne weiteren Boden anlegen, den Projekt-GameMode wählen und dieses Level mit denselben Argumenten starten.
4. Eine Figur auf der Testbahn erwarten. **W** oder linker Stick vorwärts startet den Gehtest. Loslassen bremst. **R** schaltet die Muskeln aus oder ein, **T** gibt den bisherigen Teststoß, **Rücktaste** setzt die Figur zurück. Nach einem erkannten Sturz ist ein Reset nötig. Der Testmodus ignoriert seitliche und rückwärtige Eingaben sowie Animationsziele. Der Start ohne `-WPStride` behält den bisherigen Zweikörpermodus bei.

### Noch in Unreal zu prüfen

- Erst 30 s ohne Bewegungseingabe testen. Auf einer ebenen, statischen Fläche müssen die Fußkapseln mit dem Boden kollidieren. Im Debugbild markieren die blauen Punkte nur die Bodensonden. Für den Regler muss zusätzlich ein Kollisionsimpuls eintreffen. Prüfen, ob bei ruhenden Kontakten kontinuierlich verwertbare Impulse ankommen und die Normale nach oben zeigt. Ein fehlender Lastwert darf keinen Schritt auslösen.
- In der Konsole bzw. im Log nach `WPStride` filtern. `landed=0/1` bedeutet links/rechts, `-1` steht bei einem Abbruch. `steps` zählt Vorwärtsschritte, `closing` Nachstellschritte. Beide Kontakte, Gelenkachsen, Kniesinn, Kraftvorzeichen und Rückkehr in den Stand überprüfen. Ein Schritt nach dem Loslassen darf noch fertig werden.
- Bei 30, 60 und 120 Renderbildern/s testen. Den Gehbefehl nach etwa 8 s lösen, 3 s warten und erneut 8 s gehen. Die Bahn reicht vom Startpunkt ungefähr 17 m nach vorne. Vor der Kante anhalten. Zwei Starts, Stopps, Unterbrechung durch Ragdoll, Reset während der Schwungphase, Ausfall der Bodensonden und Stöße aus allen vier Richtungen separat aufnehmen.
- Unreal wertet bisher pro Spiel-Frame in `TG_PrePhysics` aus. Die [Hit-Ereignisse](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/GameFramework/AActor/NotifyHit?application_version=5.5) der Füße werden für das vorige Frame aufsummiert und über dessen Dauer in eine mittlere Last umgerechnet. Das ist eine unkalibrierte Schätzung. Chaos-Substepping liefert dadurch noch keinen Regleraufruf pro Physikschritt. Bei mehr als 50 ms Framezeit wird der Schrittzustand verworfen. Vor Freigabe Ereignisbündelung, Einheiten, Stabilität und zeitliche Zuordnung mit echten Chaos-Daten prüfen.

## Aufbau des Reglers

`WPStride.h` nutzt Meter, Sekunden und Newton im festen Vorwärtsrahmen. Unter Last verlagert der Regler die Stützkraft. Nach mindestens 120 ms mit beiden Füßen belastet und mindestens 55 % gefiltertem Lastanteil auf dem Standbein beginnt eine 460-ms-Schwungbahn. Die räumliche Zwei-Segment-IK berechnet Hüfte und Knie. Die Arme pendeln gegenläufig. Kopf und Hals haben eigene Drehmomentgrenzen.

Eine Vorwärtslandung erfordert unter anderem mindestens 25 ms zusammenhängend ohne Kontakt bei mindestens 2 cm Sohlenfreiheit und 5 cm Vorwärtsweg in dieser Phase. Der andere Fuß muss dabei belastet sein. Die Landung muss mindestens 5 cm vor dem Standfuß liegen, nahe dem Ziel bleiben und mindestens 1/30 s mit mindestens 25 N und weniger als 0,45 m/s vertikaler Geschwindigkeit bestätigt werden. Ein einzelner Messwert reicht nicht. Ein nachgeholter Fuß beim Stopp wird gesondert gezählt.

Die Kräfte zwischen Fuß und Becken sind paarweise entgegengesetzt, können aber durch ihre Angriffspunkte Momente erzeugen. Zusätzlich wirken bei Bodenkontakt bis zu 650 N externer horizontaler Antrieb und je bis zu 175 Nm Aufrichthilfe an Becken und Brust. Es gibt keine laufende Positionsfixierung. Die Geschwindigkeit ist im Experiment auf 0,55 m/s Sollwert begrenzt. Die Standfläche ist eben, die Blickrichtung fest.

## Messungen im unabhängigen Modell

Godot 4.8, GodotPhysics3D, 20 Körper, 19 Gelenke, feste 120 Hz. Der Gehauftrag beginnt bei Sekunde 1. Die X-Position wird ab dem Startpunkt gemessen, das mittlere Tempo nur während des Gehauftrags. Jede Zeile beschreibt einen einzelnen reproduzierbaren Versuch.

| Versuch | Schritte | Abbrüche | Endposition X | Mittleres Tempo | Größte Standfußbewegung |
|---|---:|---:|---:|---:|---:|
| 30 s, Soll 0,55 m/s | 47 | 0 | 15,20 m | 0,524 m/s | 3,93 cm |
| 13 s, Soll 0,35 m/s | 18 | 0 | 3,72 m | 0,311 m/s | 2,92 cm |
| 13 s, Soll 0,15 m/s | 18 | 0 | 2,23 m | 0,187 m/s | 3,96 cm |
| 26 s mit zwei Stopps | 26 + 2 Nachstellschritte | 0 | 8,53 m | – | 3,93 cm |

- Im 30-s-Gehversuch lagen die Spitzen der Sohlenfreiheit je Schritt zwischen 8,06 und 9,00 cm. Die mittlere Kopfneigung gegen die Vertikale betrug 9,61° bei 30 Hz Abtastrate. Die erste Variante ohne gesonderte Halsregelung erreichte 46 Schritte mit rund 38° mittlerer Neigung und bis zu 3,28 cm Standfußbewegung. Die neue Abstimmung verbessert die Haltung, erhöht aber den Schlupf.
- Im parallelen 30-s-Standversuch ohne Stoß blieb das Becken über 85 cm. Die größte Brustneigung betrug 4,84°, die horizontale Abweichung maximal 7,1 cm. Im Stoppversuch läuft eine **separate** Standfigur mit 40 Ns Bruststoß nach 2 s. Die gehende Figur erhält keinen Stoß.
- Beim Loslassen nach 9 und 20 s verschob sich das Becken bis zum Ende der jeweiligen Pause um 25,3 bzw. 36,7 cm vorwärts. Ab 1,5 s nach Loslassen driftete es noch 2,4 bzw. 4,1 cm zurück. Die Geschwindigkeitsabweichung bei kleinen Eingaben, der Schlupf und die Bremswege bleiben offen.
- Das Modell ersetzt keine Unreal-Prüfung. Es benutzt vereinfachte Gelenkgrenzen, eine ebene Fläche, eigene Kollisionsimpulse und andere Löserparameter. Keine Freigabe für Rennen, Sprung, Treffer oder eines der Unreal-Gates.

## Tests reproduzieren

Linux, Python 3, g++ mit C++17 und Godot 4.8 im Suchpfad. Aus dem Projektstamm in Bash ausführen. Die temporären Ordner halten Binärdateien und Messdaten aus dem Projekt heraus.

```bash
set -eu
out=$(mktemp -d)
for source in Tools/LegIKTests/*.cpp; do
    exe="$out/$(basename "$source" .cpp)"
    g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all \
        -I Source/WrestlingPhysics/Public "$source" -o "$exe"
    "$exe"
done
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -I Source/WrestlingPhysics/Public \
    Tools/PhysicsProbe/stride_driver.cpp -o "$out/stride_driver"
run_stride() {
    dest="$out/$1"
    mkdir "$dest"
    cp Tools/PhysicsProbe/{probe.gd,stride_probe.gd,layout.json,project.godot} "$out/stride_driver" "$dest/"
    godot --headless --path "$dest" --script stride_probe.gd --fixed-fps 120 \
        -- 1 "$2" "$3" 0 "$4" "$5" 0.08 settled 25 > "$dest/run.log" 2>&1
    python3 Tools/PhysicsProbe/check_stride.py "$dest"
}
run_stride walking stride 30 0 .55
run_stride stopping stop 26 40 .55
run_stride medium stride 13 20 .35
run_stride slow stride 13 0 .15
echo "$out"
```

Der Treiber überträgt Messungen und Steuerwerte pro Takt über lokale Prozess-Pipes. Die 120-Hz-Datei `stride.csv` ist für die unabhängige Prüfung der Schrittfolge maßgeblich. Die Zähler früherer Profile in `probe_result.json` sind für diesen Regler nur teilweise belegt. Die Körperdaten darin werden mit 30 Hz aufgezeichnet. `check_stride.py` prüft die Messwerte für beide Füße erneut und bricht bei unvollständiger Schrittfolge, Abbrüchen oder instabilem Stand ab. Die acht portablen C++-Testprogramme und die vier beschriebenen Proben bestanden. Die künstlichen Eingabefolgen mit 30, 60 und 120 Hz im C++-Test prüfen nur die Zustandslogik.
