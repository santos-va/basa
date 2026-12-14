# Sproot's braids and CRT expression

The orange helmet and metallic root sockets belong to the imported character mesh. FSprootSecondaryMotion renders the deforming parts in two movable instance groups owned by the character actor. Use a metallic material for the braids and a phosphor material for the expression.

## Integration

- Initialize(actor, cylinder, cableMaterial, glowMaterial, headOriginCm, headUnitCm, rightSign) constructs batches, resets previous motion and calibrates the seven nodes of each of the 24 leads. The cylinder is the engine BasicShapes cylinder (100 cm diameter and height). Offsets are measured in world-sized centimetres relative to the actor's pivot before yaw. Head unit scales helmet-authoring metres. The mirrored FBX basis uses rightSign = -1.
- Call Update(dt, mood) after committing the character transform each visual frame. Use frame delta in seconds and mood 0 for attentive, 1 for alert or 2 for pleased. Blinks run separately from the smoothed brow and mouth curves.
- The 120 Hz position-based solver carries world-space momentum across movement. Three upper nodes follow the helmet, four flexible links react to gravity and spring stiffness. Five length-constraint passes and a rectangular helmet collider limit stretching and face penetration. A long discontinuity or a hidden character resets the previous pose. Hair-to-hair and shoulder collisions are omitted at this scale.
- The batches use 168 cable instances and 11 facial instances. Initialization without valid geometry or materials produces no instances. The owner releases instance components on destruction. Reinitialization destroys old batches. No game state is changed by the cosmetic simulation.
- Run the Unreal automation test Basa.Characters.CableInertia in the editor. It verifies pinned roots, free-end lag, settling, length constraints and finite positions. For a play test, turn, stop, hide in a locker and reappear; look for rebound, stable settling and immediate reset on reappearance.

The visual study uses a baked four-second Blender head turn. Its static export excludes the objects named Live cable and Live face because the Unreal simulation supplies their positions each frame. See the [game wiki](../../wiki/README.md).

## Verification

On 2026-12-14, the Linux UE 5.8 editor target compiled and the headless Basa.Characters.CableInertia automation completed successfully. Its 35-degree turn and simultaneous translation induced 30.965 cm maximum tip lag, decreasing to 5.918 cm after two seconds; maximum segment length error was 0.245 cm. This checks the solver independently of frame rendering. The corresponding baked Blender check found 24 roots pinned within 0.000001 m of the attachment points in helmet space and measured 0.02174 m maximum free-end displacement at frame 49.
