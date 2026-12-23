# How GRIDLOCK '02 is put together

About 100,000 lines of C++17 in some 200 `.cpp` files under `src/`. No engine, no asset files besides typefaces and shaders: streets, cars, people, sounds and
music are made by code at start-up. A module is a header with types, constants and declarations and a `.cpp` with the code; a few big structs have their
methods spread over several `.cpp` files by theme (`Kit`, `CarBuild`, `Life`, `Player`, `Skater`, `BikeSim`, `Traffic`, `Police`, `Hud` ...). Every file
says in its first line what it is for.

## Layers

A header only includes headers of modules above it in this list (one exception below); a `.cpp` may include anything. That keeps the include graph free of cycles.

1. `platform/` the operating system: window and input (SDL3), painter for lettering, OpenGL functions, sound output, save folder. Knows nothing of the game.
   The only place where `windows.h` may be included.
2. `core/` numbers, vectors, dice (`Rng`), the names of the keys.
3. `render/` materials, mesh builder `MB`, culling, the renderer `R`, `render/paint` for sign atlases, `render/fx` for smoke, sparks and tyre marks.
4. `map/` where everything lies: streets, lanes, blocks, New Jersey. Numbers only, no geometry.
5. `world/` turns the map into meshes and solids. `Kit` builds, one tile at a time and on worker threads; `World W` keeps the tiles around the player
   loaded and answers every question about ground, walls, rails and props. `world/events` is the bus of "what just happened" (shots, crashes, horns).
6. `people/`, `vehicles/` skeletons, looks, poses; car and motorcycle bodies, the pool `Garage cars`; `game/snapshot` holds `Snap`, one instant of the world.
7. `audio/` everything is synthesised. `Ears` looks at a `Snap` and tells the mixer what can be heard.
8. `physics/` soft-body crashes, driving, two wheels.
9. `ai/`, `traffic/`, `police/`, `people/life*` who else is out there, and what they do.
10. `skate/`, `player/` the player in every mode (`PM_FOOT`, `PM_CAR`, `PM_BOARD` ...) and the live cameras.
11. `replay/`, `places/`, `missions/` replays, pickups and shops, the story and the side jobs.
12. `ui/`, `save/` HUD, city plan, menus; what is kept between sessions.
13. `weapons/`, `zombies/`, `destruction/`, `night/` what zombie time adds; `game/` ticks and draws them.
14. `game/`, `tools/` the loop, the window, the program's beginning; `tools/bench` plays the game from a script.

Two headers of 13 are tables and data that lower layers read: `weapons/arsenal.h` (by `game/snapshot.h`) and `destruction/skin.h` (by `world/world.h`).

**Simulation and picture are separate.** The simulation runs in fixed ticks (120 a second) and writes a `Snap`; drawing, sound and replays only read `Snap`s
(two of them mixed). Whatever is to be seen has to go through `Snap`, or replays will not show it.

**Globals** such as `W`, `R`, `cars`, `hero`, `player`, `life`, `traffic`, `police`, `missions`, `gEnv` are C++17 `inline` variables in their headers. One that
is set up by code at start-up may only use globals from headers it includes; that is what keeps the order of initialisation right. Big constant tables are
`extern const` in the header and defined in the `.cpp`.

## Modules

| Where | What is in it |
| --- | --- |
| `core/` | `math`, `random`, `keys` |
| `render/` | `mesh` (materials `M_*`, `MB`), `shaders` + `program`, `culling`, `cook` (sorting meshes), `gpu_mesh`, `view` (`View`, `Env gEnv`), `sky`, `renderer` + `renderer_light` + `renderer_frame`, `paint`, `fx` |
| `map/` | `layout`, `jersey`, `blocks`, `roads` |
| `world/` | `solids` (`Solid`, `Rail`, surfaces `SF_*`), `props` (`PR_*`), `kit`, `world`, `events` |
| `world/street/` | `prop_meshes`, `furniture`, `clutter`, `fixtures`, `parked_cars`, `corners`, `sidewalks` |
| `world/buildings/` | `facades`, `ground_floors`, `roofs_and_lots` |
| `world/city/` | `old_block`, `party_block` (the start area), `block_plan` (which building on which lot), `prints` |
| `world/landmarks/` | west: `west_parts`, `west_prints`, `times_square`, `herald_square`, `bus_terminal`, `library_park`, `convention`; east (`Kit::East`): `east_parts`, `east_prints`, `meridian_center`, `cathedral`, `grand_terminal`, `towers`, `the_circle` |
| `world/park/`, `world/river/`, `world/jersey/` | Central Park; bridge, piers, East River; `land`, `town`, `places`, `shore` |
| `people/` | `skeleton`, `body_parts`, `skinning`, `gait`, `looks`, `poses`, `skater_pose`, `npc_pose`, `ragdoll`, `lines` (what they say), `walk_net`, `carry`, `life` + `life_moods` + `life_person` + `life_crowd` |
| `vehicles/` | `specs` (table `VEH`), `vehicle`, `garage`, `car_skin`, `car_build`, `car_trim`, `car_models`, `car_models_big`, `wheels`, `car_art`, `car_signs`, `car_draw`, `car_solid`, `bike_build`, `bike_art`, `riders` |
| `audio/` | `synth` (names `SX_*`), `foley` (one-shots), `noises`, `tape`, `mouth`, `engines`, `horns`, `sirens`, `studio`, `band`, `band_late`, `radio`, `mixer`, `mixer_places`, `audio`, `ears` |
| `physics/` | `hulls`, `contacts`, `bending`, `debris`, `impulses`, `driving`, `damage`, `vehicle_step`, `bike`, `bike_ride`, `bike_air` |
| `ai/`, `traffic/` | `streets`, `pilot`; `traffic`, `road_survey`, `spawning`, `driving`, `decisions`, `drawing` |
| `police/` | `police` (what they are), `people` (on foot), `law` (what they know, cars), `helicopter` |
| `skate/`, `player/` | `skater`, `grind`, `skater_step`, `skater_pose`; `player`, `on_foot`, `fighting`, `getting_in`, `player_step`, `chase_cam`, `mode_cam`, `stunts` |
| `replay/`, `places/` | `recorder`, `replay`, `replay_edit`, `moments`; `harbor`, `beacons`, `where` (where pickups lie), `places` |
| `missions/` | `cast`, `missions` (table `DEF`, machinery), `story`, `side_jobs` |
| `ui/`, `save/` | `canvas`, `ink`, `ink_draw`, `dash`, `key_sheet`, `hud`, `hud_tricks`, `chart`, `chart_views`, `tally`, `front`; `save_data`, `saves`, `bridge` |
| `game/`, `tools/` | `snapshot`, `game`, `window`, `start`; `script`, `bench` |
| `audio/`, added | `weapon_sounds`, `zombie_voices`, `breakage`, `night_sounds` |

### Zombie time

| File | What is in it |
| --- | --- |
| `weapons/arsenal` | table `WEAPON` (class, rank, price, numbers), upgrades, who owns what |
| `weapons/firing`, `hold`, `models`, `sights` | choosing, aiming, shooting, throwing; how the body holds it; meshes; cross hairs and ammunition |
| `weapons/projectiles`, `blast` | `Shots`: what flies, burns, sticks (fixed pools); one explosion for everything |
| `zombies/zombies`, `horde` | what the rest of the game may ask (`zombies.h`); what this folder shares among itself |
| `zombies/kinds`, `spawn`, `brain`, `nav` | table `ZOMS`; where they come from; what they do; the way to the player |
| `zombies/body`, `pose`, `harm`, `record` | skinned meshes; movement; wounds, limbs, corpses; the tape for replays |
| `destruction/destruction` | the one door: `hit`, `blast`, `crash`, `build`, `surface`, `mend` |
| `destruction/skin`, `damage` | what a bullet met (brick, glass, wood ...); the list of holes in the city |
| `destruction/fixtures`, `works`, `rubble` | street furniture and trees; barricades, barrels and other things of many parts; what breaks off |
| `night/night`, `progress` | when it comes, how it runs, when it ends; rank, wounds, bites, medkits |
| `night/atmosphere`, `words`, `night_hud` | sky, picture, signs; everything said and written; clock, kills, card at dawn |
| `night/stands`, `clinics`, `depots`, `shop_pages`, `errands`, `commands` | booths and counters; small tasks in the dark; script commands |

`Night::phase` goes `NP_DAY`, `NP_DUSK`, `NP_HUNT`, `NP_FRENZY`, `NP_DAWN`. `on()` is dusk to frenzy, `hunting()` the last two of those.

**Recording.** Replays read `Snap`s, but hordes and debris are too big for them. They keep tapes of their own, looked up at the time of the picture:
`ZomTape` (`zombies/horde.h`, 30 frames a second for 34 s, bodies and skeletons in rings), `Shots::tape` (`weapons/projectiles.h`, 900 frames, one every 4th tick)
and `Trace` (`destruction/rubble.h`, one ring for all moving pieces, each mark linked to the one before of the same piece). Anything new that moves and is not in `Snap` needs one.

**Damage field.** The houses are baked, so nothing is cut out of them. `DamageField` (`destruction/damage.h`) is a list of up to 4096 marks on surfaces
(`DK_CHIP`, `DK_CRATER`, `DK_SCORCH`, `DK_BREACH`, `DK_GLASS`); the nearest 512 go to the graphics card in textures and `assets/shaders/damage.glsl` carves them.
Each mark carries `born`, `gone` and `mend` times, so a replay shows a wall whole until the shot.

## Adding things

**A weapon.** A `WP_*` before `WP_N` in `enum Weapon` (`game/snapshot.h`) and its row in `WEAPON` (`weapons/arsenal.cpp`), same order: rank, price and numbers
sell it in the depots. Append at the end: saves know weapons by number, `Hero::kept` is 32 bits and `ITEM_WEAPON` (`weapons/arsenal.h`) has room up to 31.
Mesh: `weapons/models.cpp`. Pose: a `WeaponHold` in `weapons/hold.cpp`. Behaviour: a `WeaponShot` in `weapons/firing.cpp` (flying things in
`projectiles`). Sound: `SX_*` in `audio/synth.h`, rendered in `audio/weapon_sounds.cpp`. A blade or club must also be counted by `isMelee`. Grep for a weapon
like it, say `WP_RIFLE`, to see every place.

**A zombie kind.** A `ZK_*` before `ZK_N` (`zombies/zombies.h`) and its row in `ZOMS` (`zombies/kinds.cpp`): speed, health, bite, from which `heat` and what share.
Its body in `zomBodyFor` (a new look is a `ZY_*` in `zombies/body`). Behaviour in `brain.cpp`, movement in `pose.cpp`, special arrivals in `spawn.cpp`.
Check it with `zombies parade` and in `tests/scripts/zombies.txt`.

**Something breakable.** Houses and the street already break: `destruction/skin` tells what a surface is made of. A prop: `destruction/fixtures` keeps what it
has taken and how it goes. A thing of many parts: a `WK_*` before `WK_N` (`destruction/destruction.h`) and its case in `Works::put` (`destruction/works.cpp`);
try it with `build`. Whatever breaks must be whole again after `Destruction::mend`.

**An errand.** An `ER_*` in `night/errands.h` and its row in `TEXT` (`errands.cpp`), same order; set-up in `Errands::begin`, progress in `step` or `killed`,
picture in `draw`. The order matters: kinds up to `ER_CAR` count kills, those up to `ER_CLEAN` are drawn as fights, those from `ER_VAN` on as trips to a place.

**A clinic.** A row in `CLINIC` (`night/stands.h`); the script command `stand x z` finds a free place against a wall. A depot is a row in `DEPOT`, but its name
is painted by `paintNight` (`night/atmosphere.cpp`) in the same order and `Stands::sign` must have room for it.

**Somebody new in the street.** A `Role` in `people/looks.h` with its clothes in `roleLook`; how he behaves in `Life` (`Mode` and `Act` in `people/life.h`; one person, one
tick is `Life::person`); where he stands in `Life::staff` or who he is in `Life::cast`; what he says in `people/lines.cpp`. For one person a job needs: `Life::hire`.

**A prop.** A `PR_*` before `PR_COUNT` in `world/props.h`, its row in `PROPS` (`world/props.cpp`, same order), its mesh in `Kit::protoProp`
(`world/city/party_block.cpp`), and `Kit::prop(kind, p, yaw)` wherever a tile is built. Knocking it over, sound and replay follow from the row.

**A job.** A row in `DEF` (`missions/missions.cpp`) with who gives it and what must be done before; its stages as a `case` in `Missions::script`
(`missions/story.cpp`), where `fresh` is true on the first tick of a stage; people in `missions/cast`. The count of jobs is part of the save file and of the tables
`CAP`, `GRIP`, `EASE` at the head of `script`.

**A file.** Put it anywhere under `src/`; CMake finds it by itself. A shader goes to `assets/shaders/`, into the list `cmake/shaders.cmake` and, as an
`extern const char NAME[]`, into the header that uses it.

## Building

`cmake --preset linux` (or `windows-msvc`, `windows-mingw`, `macos`), then `cmake --build --preset ...`. Options: `GRIDLOCK_PCH` (on) compiles the standard
headers once; `GRIDLOCK_LTO` (off) optimises across files, for releases; `GRIDLOCK_SYSTEM_SDL` uses an installed SDL3. Typefaces and shaders are turned into C++ arrays at
build time by `cmake/embed_*.cmake`. A change in one `.cpp` recompiles that file only; a change in `core/math.h` or `game/snapshot.h` recompiles nearly everything.

Must hold for GCC, Clang, MinGW-w64 and MSVC: no compiler extensions, no string literal above 16 KB, no names that `windows.h` takes.

## Testing

`gridlock --script tests/scripts/smoke.txt --out out --mute` plays the game without anybody at the keys: even steps, the same pictures every time, and `state` lines
with position, vehicle, health and so on as JSON.
`expect` stops the run when a value is not as said. `night.txt`, `zombies.txt`, `arsenal.txt` and `destruction.txt` play through the new parts
(CI runs only `smoke.txt`, on Linux). Script commands of zombie time:

- `night begin|end|phase n|left s|heat h|dread d`, `rank n`, `xp n`, `infect x`, `hurt x`, `medkits n`, `shop`, `clinic`, `errand k`, `stand x z` (`night/commands`)
- `zombies ...` (`scripted` in `zombies/zombies.cpp`: `parade`, `clear` and more)
- `give`, `ammo`, `upgrade` (`weapons/arsenal.cpp`); `blast`, `hit`, `build`, `works`, `mend`, `find` (`destruction/destruction.cpp`)

`tests/scripts/golden.txt` takes pictures all over the map; run it before and after a change that should
not be seen, and compare the files. (The small SAVED label under the health bar may differ by a shade: it follows the thread that writes the file.) For bit-equal pictures between two builds compile both with `-ffp-contract=off`. `--bench` measures time per picture.
New commands and state fields can be added by any module before the script runs: `tools::command`, `tools::variable`, `tools::report` in `src/tools/script.h`.
