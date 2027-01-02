# Animation

The raiders are animated in **stop-motion**: a pose is held and changes 12 times per second, instead of moving smoothly. There is no skeleton. Each model is cut into parts, and C++ turns the parts around their joints.

## How an action is shown

1. `ABattleManager` carries out an action. The rules change at once.
2. It adds what should be seen to its `UBattleAnimator`, which plays it one step after another.
3. While something plays, the action buttons are disabled and no turn can start or end.
4. When it has ended, the next enemy takes its turn, or the player gets the buttons back.

A target's health bar and chips, its reaction, and the message change when the hit lands, not before. The same goes for VICTORY and DEFEAT, which wait for the last animation.

The animator is turned on in `ABattleManager::BeginPlay`. Tests that do not turn it on see every action at once.

## Clips

The poses are lists of numbers in `Battle/RaiderPose.cpp`. Change them there. Times are in frames of 1/12 second.

| Clip | Frames | Used for | What happens |
|---|---|---|---|
| Idle | Repeats | Whenever nothing else plays | Slow breathing |
| Hop | 6 per hex | Moving | Crouch, jump, land squashed. The unit follows its path hex by hex |
| Strike | 13, lands on 7 | Attacks and weapon skills without a projectile, on a unit next to it. Also throwing: the projectile leaves on 7 | Wind up, a two-frame swing with a smear, a lunge held for two frames (hit-stop), and back |
| Shoot | 14, lets go on 8 | Attacks and weapon skills with a projectile, such as the Longbow's | Lifts the bow, draws it, aims, and lets go |
| Cast | 12, lands on 6 | Damage spells | Holds the weapon out, then pushes it forward |
| Raise | 12, lands on 5 | Heals and buffs | Crouches, then lifts the weapon overhead |
| Hit | 6 | A unit that takes damage | Knocked back and white for two frames |
| Defeat | 10 | A unit at 0 health | White, falls over backwards, and disappears |

- A unit turns to where it hops or aims, and back to the camera when everything has ended. A unit that is hit turns to its attacker.
- Every hit that does damage shakes the camera for a few frames.

## Projectiles and effects

A weapon or skill can have a projectile and an impact model. Both are set in **Visuals** on its asset:

| Setting | Meaning |
|---|---|
| `Projectile` | Flies from the user to the target. The hit lands when it arrives. Empty: it lands in the clip's frame |
| `ProjectileArc` | How high it rises on the way, in cm. 0: a straight line |
| `Beam` | Appears when the hit lands, stretched from the user to the first target, and from there to each other one (6 frames). For a line skill, one beam goes to the end of the line. For lightning and rays |
| `bThrown` | The projectile is thrown by hand, with the Strike clip instead of Shoot, and tumbles through the air |
| `Impact` | Appears on each target when the hit lands. An area skill shows one, scaled to its radius, on the chosen hex |
| `ImpactMotion` | Burst: bursts open and shrinks (6 frames). Rise: rises around the unit (9 frames) |

| Weapon or skill | Projectile | Impact |
|---|---|---|
| Longbow | Arrow, in a low arc | - |
| Throwing Axes | Axe, thrown, in a low arc | - |
| Poison Flasks | Green flask, thrown, in a high arc | Green splashes |
| Aimed Shot | Golden arrow with a streak, in a straight line | - |
| Firebolt | Small flame | Fire burst |
| Fireball | Ball of fire, in a high arc | Fire burst over the whole area |
| Flame Cone | - | Fire burst on each hex of the cone |
| Frost Cone | - | Ice crystals on each hex of the cone |
| Chain Lightning | None. A flickering beam to the first enemy, and from there to the others | Sparks |
| Lightning Bolt | None. One flickering beam to the end of the line | Sparks on each enemy it hits |
| Frost Ray | None. A straight beam of ice | Ice crystals |
| Shockwave, Ground Slam | - | Rocks and dust around the user, over the whole area. Pushed units slide back (5 frames) while they show the Hit clip |
| Heavy Blow | - | Rocks and dust |
| Second Wind | - | White and green plus signs, rising |
| Shield Wall | - | A ring of shields, rising |
| Frost Armour | - | A ring of ice crystals, rising |
| Lightning Barrier | - | A cage of lightning with spikes, rising |

A projectile moves about 115 cm per frame, so a far target is hit later. Speeds and sizes per frame are in `Battle/BattleAnimator.cpp`.

`Tools/MakeEffectModels.py` writes the models to `Art/Effects/`. They are imported into `Content/Effects/`, and all use the unlit material `M_Effects`. After importing a changed model again, check that it still uses that material.

## Parts

`URaiderParts` is a data asset with the parts of one class: body (with the head), arms, legs and weapon. It also holds the size of the figure, where the weapon is held, the smear and the white flash material. The assets are `Content/Characters/DA_Parts_<Class>`. The **Class Parts** setting of the `ABattleManager` says which class uses which.

`Tools/MakeRaiderModels.py` writes the parts of each class to `Art/Raiders/SM_<Class>_Parts.glb`. After changing a model, run the script and import that file again into `Content/Characters/`. `Tools/MakeGoblinModels.py` does the same for the goblins, in `Art/Goblins/`. Each part has its joint at its own origin. The joints are in the script (`JOINTS`, `WEAPON_HAND`), in `Battle/RaiderRig.cpp`, and as **Weapon Hand** in the data assets, so change them together.

### Weapons

The weapon in the hand is the **Held Model** of the `UWeapon` that the unit holds. If that is empty, it is the weapon in `URaiderParts`. The place of the hand comes from the class, so a weapon fits every class that can use it.

- The four starting weapons use the weapon part of their class's model, such as `SM_Warrior_Weapon`.
- `Tools/MakeWeaponModels.py` makes the other 13 and writes them to `Art/Weapons/SM_Weapons.glb`, with the hand at the origin and a palette of their own. After changing one, run the script and import that file again into `Content/Characters/`.
- For a new weapon, add a model named after its `id` to that script. Once it is imported, `Tools/UpdateContent.py` sets **Held Model** if it is still empty.

## Not built yet

- Animations for the Cleric, which has no model
- A pose for a melee weapon that reaches further than 1 hex. There is no such weapon yet. It would use Shoot, the bow's pose, from a distance
- **(open)** Rendering style: clean as now, or low resolution like the PS1. It would change the whole battlefield
- Sound
