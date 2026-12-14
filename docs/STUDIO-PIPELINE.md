# Night studio in the playable courtyard

The Linux game spawns the cutaway recording room at the west side of the start street. Its three décor collections become one static mesh. The back wall faces the courtyard. Repeating two-storey façades enclose the sides and far road. Four patrol NPCs reuse the existing detection routes while four talking guests stand near the activity tables. The station retains the drone patrols. The studio, façade and guest meshes use their authored scale. Migill is 182 cm tall and Sproot uses the uniform factor 166/269.72. His steel cable and display geometry are animated separately at runtime.

The play camera follows both heroes in an orthographic shot pitched down by 33 degrees and rotated nine degrees off the street axis. It widens as the two move apart. Tab/View opens the existing full-arena tactical view.

## Export and import

From the repository root, build the local scene once using Blender 5.3 or later and run the exporter on its saved scene. The normal launcher handles initial generation and import. To refresh after an art change, run the explicit commands below, then launch using tools/unreal/start.sh. An installation with restricted snap startup can use the installed Blender executable directly via BLENDER_BIN.

```bash
blender -b --python-exit-code 1 -P Art/NightStudio/build.py -- --assets-only
blender -b Art/NightStudio/NightStudio.blend --python-exit-code 1 -P Art/export_studio.py -- "$PWD/Art/Generated"
./tools/unreal/start.sh
```

Art/export_studio.py evaluates the character roots, selected environment collections and four street roots. Its export function triangulates meshes and curves, writes evaluated corner normals, dominant-axis UV0 coordinates and per-corner linear vertex colors, and groups materials into painted, fabric, metal and emissive slots. It recenters meshes in metres and emits FBX and a bounds/triangle manifest. The fixed Sproot pivot is the coordinate basis for the runtime physics. Procedural micro-bump patterns in Blender are approximated in Unreal by roughness/metallic presets. Outputs use original local project geometry. Missing character roots or empty geometry stop the export.

tools/unreal/import_studio.py runs inside Unreal's Python commandlet. It checks each FBX against its last successful SHA-256 import, creates the UE finish materials on first use and assigns them by imported slot name. Missing meshes or unknown material slots fail the import. Generated content goes into /Game/Basa/Studio and is included by the existing always-cook directory policy. Saved/StudioImport.json is a local cache.

BasaScene.cpp builds the runtime scene, swapping the detailed models into the existing player and patrol actor slots. It positions the exercise deck and four station tables in map coordinates, adds the studio and façades, and updates guest headings, camera framing and Sproot's secondary motion each frame. A missing optional mesh falls back to the original kit or omits decorative scenery. No additional blocking boxes are introduced for scenery; the round retains its canonical navigable layout. The package can be recreated with the BuildCookRun command in UNREAL.md.

Verification includes commandlet import, Editor compilation, Linux cook/build and launch with Vulkan. Review actual screenshots for character readability at different camera distances. Physical pad feel and performance require hands-on play.

## Local evidence (14 December 2026)

UE 5.8.0's FBX commandlet saved seven static meshes with named finish slots. An early import without UV0 reported degenerate tangents. The exporter now writes dominant-axis coordinates and filters collapsed triangles. Reimport completed without tangent or near-zero binormal diagnostics. Editor and Linux Development game targets compiled on the RTX 5060 Ti host. In the packaged game the warm street light, monitor wall and both player faces were inspected in Vulkan. Keyboard smoke testing covered entering the balance challenge, opening the tactical map and walking into the cutaway room. The device registry identified a PS5 controller. Physical trigger travel was not measured.

The reproducible command and expected files are above. Local logs and screenshots are retained under work, including studio-uv-import.log for mesh validation and studio-capture/start.png, studio-capture/studio.png and studio-capture/map.png for the playable views.
