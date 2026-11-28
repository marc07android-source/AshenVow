# Ashen Vow (PSP homebrew, built for the PSP-1004)

A 2D action game in the Hollow Knight style with an original hero, world and
creatures: 110 rooms in 9 biomes, 36 enemy species, 9 bosses, 18 relics and
permanent upgrades.

## Controls (remappable in the CONTROLS menu)
| Button | Action |
|---|---|
| D-pad / nub | Move, aim attacks and spells |
| Cross | Jump. Hold for height, press again in the air to double jump |
| Square | Attack. With Up: upward. With Down in the air: pogo |
| R | Dash (also in the air). Purple bar full = dash passes through attacks |
| Circle | Tap: cast spell. Hold on the ground: heal (33 soul) |
| Triangle | Instant spell |
| L | Super dash: hold on ground or wall, release. Jump cancels |
| Start | Pause |
| Select | Adventure: map. Training room: reset |
| Up at a bench | Rest: heal, save, set respawn point (enemies return) |

- Cast: spirit bolt. Up + cast: scream. Down + cast: dive (invulnerable).
- Hold attack, release: great slash. Hold Up or Down on release: cyclone.
- Hold toward a wall to slide, then jump. Spikes can be pogoed.

## Duels and training
The Boss Hall and training room have every ability unlocked and use no relics
or upgrades.

## Animation
Everything is posed in code, with no sprite sheets: run, jump, fall, landing,
wall slide, scarf, sword arcs, dash afterimages, rest, heal and death; boss
wind-ups, swings, transitions and deaths; enemies, gates and room fades.

## Adventure
You start with jumping, attacking, charged attacks and healing. Biomes are
joined by doors (stand at one and press **Up**). Dying returns you to your last
bench and leaves half your cinders where you fell; walk back to recover them.

| Biome | Boss | Reward |
|---|---|---|
| Ashfall Outskirts | The Rust Warden | Ember Step (dash) |
| Cinder Foundry | The Great Bellows | Cinder Claws (wall climb) |
| Threadbare Gallery | Vesper | Moth Wings (double jump) |
| Drowned Cistern | Mother Brine | Dusk Cloak (shadow dash) |
| Fungal Hollow | The Bloom Matron | Comet Heart (super dash) |
| Glass Peaks | Rimeheart | Sigil |
| Bone Orchard | The Gravewright | Sigil |
| Pale Choir | The Pale Cantor | Sigil |
| Hollow Throne | The First Ember | Ending (needs 3 sigils to enter) |

Spells (**Lamp Spirit**) are in the Foundry's Lampwright's Den. Fungal Hollow
has two exits, to the Peaks and to the Orchard. The Choir is past the Orchard.
Go back to earlier areas with new abilities for hidden pickups.

## Upgrades
- **Relics (18):** equip at a bench (sit, then press **Triangle**). Each uses
  1-3 wicks. You start with 3 wicks and can find more.
- **Heart shards:** every 4 add one health. **Soul vessels:** hold more soul.
- **Cinders:** enemy currency. The Pedlar at the first bench sells relics,
  shards and ore.
- **Blade:** the smith at the Cold Forge in the Foundry tempers it 4 times
  using star ore and cinders (damage 10 to 22).

## Map
Minimap at top right. **Select** opens the current biome's map; **L/R** flips
between explored biomes. It shows bosses, pickups, benches, traders and doors.

## Bosses
Each gains attacks or gets faster at half health and can be staggered.
Attack types include leap slams, charges, aimed volleys, lobbed shots, rings,
falling debris, floor eruptions, high and low beams (jump the low ones, stay
down for high ones), returning blades, burrowing, teleport strikes, breath
attacks and summoned helpers. The **Boss Hall** lets you fight any of them.

## Enemies
Four species per biome, built from 13 behaviours: patrollers, chargers,
hoppers, flyers, divers, shooters, lobbers, ring casters, bombers, shield
guards (get behind, pogo or cast), bursters, blinkers and ground erupters.

## Get EBOOT.PBP
**GitHub (nothing to install):** create a repository and upload these files,
keeping the folders. `.github` is a hidden folder; if your upload skips it, use
*Add file > Create new file*, name it `.github/workflows/build.yml` and paste
the contents in. Open the *Actions* tab, wait for the build, download the
`AshenVow` artifact and unzip it.

**Or locally** with [PSPDEV](https://pspdev.github.io/) installed: run `make`.

## Install
Needs custom firmware (for example ARK-4). Copy `EBOOT.PBP` to
`PSP/GAME/AshenVow/` on the Memory Stick, then start it from Game > Memory Stick.
Best times and controls are saved beside it.

## Performance design
- No textures, image files or game-side `malloc`; shapes are drawn by the GPU.
- 16-bit framebuffers in video memory, no depth buffer.
- Triangles are batched (up to 512 per draw call); 512 KB static display list.
- Only the current room's collision boxes and enemies are live, so frame cost
  does not grow with the size of the world. All 110 rooms are small constant
  tables. Fixed pools: 64 hazards, 64 particles, 7 enemies.
- Off-screen scenery, enemies and triangles are skipped.
- No double-precision maths. Runs at the stock clock, 60 Hz target.
- The Memory Stick is written on menus, popups, area doors and bench rests.

## Tweaking the feel
Movement and combat constants are at the top of `src/game.h`.

## Editing
- Rooms and biomes: `tools/gen_world.py`, then `python3 tools/gen_world.py`.
- Enemies: the table at the top of `src/foes.c`.
- Bosses: move lists at the top of `src/boss2.c`.
- Relics and prices: `src/relics.c`.

## Tests (on a PC)
    sh tests/run.sh

Takes about 10 minutes, mostly the playthrough: a route solver starts with no
abilities and moves only along routes it can complete with real button inputs.
Set `NOROUTES=1` to skip it. Skilled players can pogo off spikes to cross some
gaps early; the playthrough never needs that.

## Not included yet
Sound and music. Saves from earlier versions are not carried over.
