# Humanoides Skelett (M1, Rig-Entwurf)
Originales Rig aus Blender 4.3.2, Körperhöhe ca. 180 cm, T-Pose, 74 Knochen. Der FBX-Rückimport in Blender wurde verifiziert (74 Knochen, 73 gewichtete Gruppen, 6278 Ausgangsvertices). Unreal-Import und Physics Asset noch offen.

- Becken, drei Wirbelsäulensegmente, Nacken, Kopf und Kiefer.
- Pro Seite Schlüsselbein, Ober-/Unterarm, Hand, fünf dreigliedrige Finger.
- Pro Seite Oberschenkel, Unterschenkel, Fuß, Fußballen und fünf zweigliedrige Zehen.
- Ein Root-Knochen ohne Hautgewicht. Segmentierte geometrische Proxy-Haut mit eindeutigen Gewichten; Gelenkdeformation noch nicht weich.
- Vorbild: menschliche Anatomie. Das Rig vereinfacht insbesondere Wirbelsäule, Schulterblätter und Handwurzel; es hat nicht sämtliche 206 Knochen eines Erwachsenen.

## Dateien
- Art/Rig/WP_Humanoid.fbx: Armature und Mesh.
- Art/Rig/WP_Humanoid.bones.json: nachvollziehbare Knochenhierarchie und Positionen (Meter, Z oben).
- Tools/generate_humanoid_rig.py: reproduzierbarer Generator. Er erstellt auch eine editierbare .blend-Datei.
  Blender aus dem Repository-Ordner aufrufen:
  `blender -b --factory-startup --python Tools/generate_humanoid_rig.py -- Art/Rig`

## Unreal-Integration (noch ausstehend)
1. FBX als Skeletal Mesh mit neuem Skeleton importieren. Maßstab, Ausrichtung, 74 Knochen und die T-Pose im Editor prüfen.
2. Physics Asset erstellen. Hauptkörper zunächst nach dem vorhandenen 13-Body-Prototyp auf Becken, Brust, Kopf, Ober-/Unterarmen, Oberschenkeln, Waden und Füßen abbilden. Alle anderen Knochen erhalten zunächst die zugehörigen Pose-Transformationen.
3. Zusätzliche Wirbel, Schlüsselbeine und Hände als eigene Physikkörper aufnehmen und Gelenke einzeln abstimmen. Finger/Zehen bleiben zunächst animierbar; physikalische Handkontakte bei Bedarf separat messen. 74 dynamische Körper pro Kämpfer als optionales späteres Experiment behandeln.
4. Debug-Anatomie und Limits im Physics Asset Editor testen, insbesondere Knie/Ellbogen, Hüfte, Schulter und Hals. Die bestehenden PD-Motoren nur nach Redesign der Bindung an das Skeletal Mesh übernehmen.
5. Tests der ursprünglichen Capsule-Sandbox und der Skeletal-Mesh-Variante getrennt dokumentieren.

Die aktuelle C++-Sandbox benutzt weiterhin prozedurale Kollisionskapseln. Das FBX ist ein separater Rig-Entwurf, kein bereits aktives Chaos-Ragdoll-Asset.

## M1.1 – Render-Bindung (C++ implementiert, UE-Test offen)
UWPPhysicsRigBridge bindet 20 Physikkapseln an Becken, drei Wirbelsäulensegmente, Hals, Kopf, Schlüsselbeine, Ober-/Unterarme, Hände, Oberschenkel, Waden und Füße. Die Komponente aktualisiert die Knochen nach dem Physikschritt (TG_PostPhysics) und berechnet die lokalen Transformationen elternorientiert. Ungebundene Knochen erben die Bewegung ihrer Vorfahren. Das Mesh hat keine eigene Kollision; die Capsule-Sandbox bleibt die alleinige Physikquelle. Diese Bindung ist ein Zwischenschritt zu einem vollständigen Physics Asset.

Importiere Art/Rig/WP_Humanoid.fbx als Skeletal Mesh nach /Game/WrestlingPhysics/Rig/WP_Humanoid. Der Assetname muss WP_Humanoid sein. Wenn ein anderes Importziel verwendet wird, kann die HumanoidMesh-Eigenschaft im Fighter-Blueprint gesetzt werden. Ohne Asset funktionieren die Debug-Kapseln weiterhin. Die Achsen, Knochenlängen, Bindepositionen und Render-Bounds müssen im Editor überprüft werden. Finger und Zehen erhalten noch keine unabhängige physikalische Bewegung; die Hände haben eigene Kollisionskörper.
