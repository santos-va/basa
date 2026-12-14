# BASA | recording room and street art

Open NightStudio.blend. The saved camera shows the studio cutaway. Characters.png is a closer view of Migill and Sproot, and Sprut.png frames Sproot's wardrobe and display. Play frames 1–96 to inspect the helmet turn, face changes and cable response. The two sleeves, two trouser hems, four gloved palms and four pairs of shoe uppers and outsoles are individually editable under the Sproot root. Street pieces are parked outside the studio camera frustum in collection 07.

## Rebuild

Run Blender in background mode with `--python-exit-code 1 -P build.py`. Add `-- --assets-only` to skip rendering. This creates a fresh scene in memory, saves NightStudio.blend next to the script and normally writes the three PNG previews. Existing files of these names are replaced. All sources are authored geometry or procedural materials. The four reference images inform shape, viewpoint, fabrics and lighting.

## Source and export contract

- build.py initializes materials, camera, light and characters, then runs the room, character and street builders. Meshes and curves use Blender local metres with +Z up. Its collection helpers link the generated parts and parent the two cast hierarchies. It uses bpy, mathutils and Python's standard library. Blender write or render errors may leave partial output.
- rap_room.py exposes build_room(api). It consumes the scene's constructors and materials and links stationary objects into collection 06. The monitor wall contains fifteen individual pictures built from emissive geometry, with spectrum, wave, tape and oscilloscope views. The vocal mic, filter, sampler, nearfields, record and marquee are editable meshes or curves.
- character_details.py sculpts the swept hair, refines facial planes and builds Sproot's facial display and cable study. detail_migill and detail_sproot consume scene constructors. bake_cables stores a 96-frame test for inspection independently of the live game. Per-frame physics and expression changes in Unreal are owned by the game runtime.
- street_kit.py exposes build_street(api). It consumes the same constructor dictionary and adds a two-storey record shop and three adult pedestrian designs with local roots in collection 07. Different outfits, headphones, a record sleeve and a shoulder bag distinguish the pedestrians. These are static meshes.
- The Unreal exporter Art/export_studio.py consumes the hierarchy and collection names, vertex colours and material finishes. Keep the root names stable. After edits, reopen the saved scene, verify both characters, all three cameras and the four street roots, then re-export and inspect an in-game frame. Blender lighting and a game-rendered shot have different acceptance checks.
