# Externes Bewegungs-Asset – Installation und Physikintegration

Status: **ausgewählt, noch nicht installiert**. Die Cloud-Umgebung besitzt keinen Unreal Editor und keinen Zugriff auf den lokalen Epic Games Launcher. Der Projekt-Descriptor enthält EngineAssociation 5.5 (lokal installierte Engine-Version noch prüfen).

## Empfohlen: Epic Games Game Animation Sample
- Offizielles kostenloses Beispielprojekt mit über 500 Animationen, Motion Matching, UE5-Mannequin-kompatiblen Animationen sowie Gehen, Rennen, Springen und Fallen.
- Fab: https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016?lang=de
- Epic-Dokumentation: https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine
- Das Sample ist ein separates Projekt mit einem kapselgesteuerten Bewegungssystem, **kein fertiges Active Ragdoll**. Die Animationen sollen die Zielpose liefern; die simulierten Körper und Gelenke bleiben die Autorität.
- Lizenz und Versionsauswahl beim Erwerb prüfen. Keine proprietären Roh-Assets in das öffentliche Repository hochladen; lokal vom autorisierten Fab-Konto beziehen. Der Fab-Eintrag weist eine No-AI-Kennzeichnung aus; das Paket nicht als KI-Trainings-/Generierungsdatensatz verwenden.

## Lokale Installation
1. Fab-Link im Browser öffnen, mit eigenem Epic-Konto anmelden, kostenlos der Bibliothek hinzufügen.
2. Epic Games Launcher > Unreal Engine > Bibliothek > Fab-Bibliothek. Game Animation Sample auswählen, **Projekt erstellen**. Eine mit UE 5.5 kompatible Paketversion wählen, wenn angeboten; andernfalls die Version separat abklären, nicht das bestehende UE-Projekt ungeprüft upgraden.
3. Sample in einem separaten Ordner erstellen, nicht in WrestlingPhysics oder dessen Repository. Beispiel: D:\\eigenes Game\\AnimationSample. Originalprojekt und Commit erhalten.
4. Sample starten und die Bewegung im Demo-Level testen. Stand/Idle, langsames Gehen, Laufen, Start/Stopp, Drehungen, Sprungstart, Flug, Landung und Fallen in der Content Browser Vorschau identifizieren.
5. Nur die benötigten Animationssequenzen samt Abhängigkeiten über Asset Actions > Migrate in den Content-Ordner von WrestlingPhysics übertragen. Asset Report prüfen und Kollisionen nicht überschreiben. Nicht alle Blueprint-, Map- und CharacterMovement-Systeme übernehmen.
6. In UE ein lokales IK Rig für das eigene Rig und ein Retargeter zum Mannequin einrichten. Restpose, Hüft-/Knieachsen, Maße und Root Motion kontrollieren. Retargetete Animationen lokal speichern und testen.

## Integrationsrichtung
- Referenzmesh ohne Kollision und ohne Root-Motion-Fortbewegung abspielen; aus dessen Knochenrotationen relative Gelenkziele ableiten.
- 20 bestehende physikalische Körper bleiben simuliert. Zielrotationen an die begrenzten gepaarten PD-Drehmomente übergeben; keine Positionstransfers an den physikalischen Körper.
- Foot contact und Gewichtsverlagerung wählen Phase und erlaubte Bewegung. Bei Sturz oder hoher Abweichung die Motorstärke absenken; kein erzwungenes Aufrichten durch Animation.
- Zunächst eine Idle- und Walk-Sequenz integrieren; danach Lauf- und Sprungphasen. Abnahmetests siehe LOCOMOTION_MILESTONES.md.
- Die eigene experimentelle IK bleibt bis zu Testergebnissen optional. UE-Kompilierung, Retargeting, Pose-Extraktion und Chaos-Laufzeit noch nicht ausgeführt.

## Alternative mit freier Rohdatenlizenz
Quaternius Universal Animation Library: https://quaternius.com/packs/universalanimationlibrary.html
Humanoid-Rig, multidirektionale Bewegungen und FBX/Engine-Exporte; CC0, ein Teil kostenlos, vollständige Version separat prüfen. Passende Universal Base Characters: https://quaternius.com/packs/universalbasecharacters.html
Alternative, falls portable FBX-Rohdaten oder eigene Charaktermodelle benötigt werden; nicht ohne Lizenz-/Downloadprüfung in das Repository aufnehmen.

## Update 13 – C++-Schnittstelle (experimentell)

- `AWPPhysicsFighter::SetAnimationJointTargets(const TMap<FName,FQuat>& Targets, float Weight)` nimmt kalibrierte, zum jeweiligen Eltern-Physikkörper relative Rotationen an. Schlüssel sind die physischen Teilnamen, keine beliebigen Skelettknochennamen. Rohrotationen eines Animationsskeletts dürfen nicht direkt übergeben werden; Restpose und lokale Achsen müssen abgeglichen werden.
- `ClearAnimationJointTargets()` löscht den Referenzsatz. Die Übergabe erfolgt auf dem Game Thread. Ungültige Quaternionen werden verworfen, Ziele normalisiert und relativ zur Ruhepose auf 45° bzw. 85° für Scharniere begrenzt. Die Scharniermotoren berücksichtigen nur ihre eigene Drehachse.
- `bUseAnimationReference` ist standardmäßig false. Die Referenz wird gewichtet in die bestehenden Motorziele eingeblendet, nur bei Bodenkontakt und ohne Sturz/Limp-Zustand. Nach 0,15 s ohne Aktualisierung verfällt sie; beim Reset wird sie gelöscht. Kein Schreiben von Körpertransforms, keine Root-Motion-Verschiebung.
- Lokal erforderlich: UE-Build und PIE; Restpose und einzelne Hüft-/Knie-Testwinkel mit bekannter Achse/korrektem Vorzeichen abgleichen. Danach Referenzmesh und Retargeter einrichten, Posen vor dem Physikregler aufbereiten, Motorantwort, Time-out, Reset, Sturz und Übergang zurück prüfen.
- Kein Animationsasset installiert, keine Pose-Extraktion implementiert und kein Retargeting durchgeführt. UE-Kompilierung und Chaos-Tests offen.
