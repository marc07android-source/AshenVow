# Ashen Vow (PSP homebrew, built for the PSP-1004)

A 2D action game in the Hollow Knight style with an original hero, world and
creatures: 246 rooms in 15 biomes, 60 enemy species, 17 bosses, 26 relics,
37 secrets and permanent upgrades.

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
| Up at a bench | Rest: heal, save, set respawn point, wake the enemies |

- Cast: spirit bolt. Up + cast: scream. Down + cast: dive (invulnerable).
- Hold attack, release: great slash. Hold Up or Down on release: cyclone.
- Hold toward a wall to slide, then jump. Spikes can be pogoed.
- **Ash Sail:** with no jumps left, keep holding Cross to glide. Rising air
  lifts a glider.
- **Lantern Hook:** press **R** in range of a hanging lantern (it glows blue) to
  zip to it. Your air jumps and dash come back.
- **Stonebreaker:** in the air, **Down + Triangle** drops hard for no soul and
  breaks cracked floors.

## Colosseum
Opens in the main menu as soon as you have beaten **any** boss. Each boss
unlocks there once you have beaten it in your journey; the others show as not
yet defeated. Rematches are unlimited. You fight with every ability plus your
own blade, health, soul and relics; press **Triangle** on the boss list to
change relics. Wins and best time are kept for each boss. Rematches do not
change your journey and pay no cinders. The training room has every ability but
no upgrades.

## Animation
Everything is posed in code, with no sprite sheets: run, jump, fall, landing,
wall slide, scarf, sword arcs, dash afterimages, rest, heal and death; boss
wind-ups, swings, transitions and deaths; enemies, gates and room fades.
Resting is its own pose: the hero hops up onto the bench and leans back with
legs hanging and blade propped beside him, the lamp flares, "RESTING" appears,
and after a few seconds he dozes off.

## Adventure
You start with jumping, attacking, charged attacks and healing. Biomes are
joined by doors (stand at one and press **Up**). Dying returns you to your last
bench and leaves half your cinders where you fell; walk back to recover them.

**Enemies stay dead** when you leave a room, and after quitting and reloading.
They return when you rest at a bench, or when you die (you wake on a bench).
**Bosses never return** in the journey; the kill and its reward are saved on the
final blow.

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

## Act II
After the First Ember falls, the sealed door in the **Antechamber** (before the
Hollow Throne) opens onto six new biomes.

| Biome | Needed to get through | Boss | Reward |
|---|---|---|---|
| Sunken Archive | - | The Index | Ash Sail |
| Windscar Cliffs | Ash Sail | The Gale Roc | Lantern Hook |
| Clockwork Spire | Lantern Hook | The Orrery | Stonebreaker |
| Salt Catacombs | Stonebreaker | The Salt King | Deep seal |
| Mirror Gardens | Lantern Hook | The Glass Twins | Deep seal |
| The Undervow | both seals | The Undervow | Final ending |

Two hidden bosses are optional: **The Margin Scribe** in the Archive (come back
with Stonebreaker; reward: Keen Edge) and **The Rook Tyrant** in the Cliffs
(behind a cracked wall; reward: Third Wing).

- **New rooms** use many more outlines than the old ones and the new biomes link
  to each other in loops as well as in sequence.
- **Shortcuts into the old lands** are barred from the new side. Each opens
  once you have been to the room on its far side.
- **Secrets (37 in all):** cracked walls (hit them three times), false walls
  (walk in) and cracked floors (Stonebreaker or the dive). Opened ones stay
  open, and the map counts them for each biome.
- **Harder fights:** the new bosses have more health, and some of their attacks
  (beams, ground eruptions and charges among them) take two health.
- **Benches:** every boss, old and new, has a bench at most two rooms away; the
  automated check found one in a neighbouring room for all 17. A few old rooms
  gained a bench or a door and have fewer enemies; no old room changed shape.

## Upgrades
- **8 new relics:** Keen Edge, Stone Heart, Soul Leech, Swift Sole, Third Wing,
  Twin Cloak, Seeker Lamp (makes secrets glimmer) and Ward Sigil (heavy blows
  take one health).
- The blade now tempers up to 7 times.
- **Relics (26):** equip at a bench (sit, then press **Triangle**). Each uses
  1-3 wicks. You start with 3 wicks and can find more.
- **Heart shards:** every 4 add one health. **Soul vessels:** hold more soul.
- **Cinders:** enemy currency. The Pedlar at the first bench sells relics,
  shards and ore.
- **Blade:** the smith at the Cold Forge in the Foundry tempers it using
  star ore and cinders (damage 10 to 31).

## Rooms and map
Rooms are one to three screens wide and one to three tall, including L-shapes,
with their own ceilings, raised ground and filled corners. The minimap and map
draw each room's real outline, with doorways marked where rooms connect.
**Select** opens the map: the **D-pad** scrolls, **Square** switches between
close-up and whole-area views, and **L/R** changes biome. Icons show bosses,
pickups you have walked past, benches, traders and area doors (labelled with
where they lead once seen).

## Scenery
Each biome has layered scrolling backdrops with soft light and fog, and its own
rock details. Every boss arena has a separate animated backdrop that changes
in the second phase (stronger light, faster movement or new colours). Soft
light comes from per-corner colour blending.

## Bosses
Each gains attacks or gets faster at half health and can be staggered.
Attack types include leap slams, charges, aimed volleys, lobbed shots, rings,
falling debris, floor eruptions, high and low beams (jump the low ones, stay
down for high ones), returning blades, burrowing, teleport strikes, breath
attacks and summoned helpers.

## Enemies
Four species per biome, built from 18 behaviours: patrollers, chargers,
hoppers, flyers, divers, shooters, lobbers, ring casters, bombers, shield
guards (get behind, pogo or cast), bursters, blinkers and ground erupters.
Act II adds splitters, stalkers that pass through rock, beam turrets, rollers
and menders that heal their neighbours.

## Get EBOOT.PBP
**GitHub (nothing to install):** create a repository (or replace every file in
your existing one) and upload these files, keeping the folders. Include
`ICON0.PNG` and `PIC1.PNG`, the PSP menu cover art. `.github` is a hidden folder; if your upload skips it, use
*Add file > Create new file*, name it `.github/workflows/build.yml` and paste
the contents in. Open the *Actions* tab, wait for the build, download the
`AshenVow` artifact and unzip it.

**Or locally** with [PSPDEV](https://pspdev.github.io/) installed: run `make`.

## Install
Needs custom firmware (for example ARK-4). Copy `EBOOT.PBP` to
`PSP/GAME/AshenVow/` on the Memory Stick, then start it from Game > Memory Stick.
The save file sits beside it, so **replace only EBOOT.PBP** to keep your
progress. A save from an earlier version is converted automatically: bosses,
abilities, pickups, upgrades and visited rooms carry over. If you had already beaten the First
Ember, Act II is open straight away. (A save older than v4 also gets its dropped
cinders back, because rooms changed shape then.) Back up the folder first; once
converted, the old version cannot read the save.

## Performance design
- No in-game textures or image files and no game-side `malloc`; shapes are drawn
  by the GPU. (The two cover PNGs are only used by the PSP menu.)
- 16-bit framebuffers in video memory, no depth buffer.
- Triangles are batched (up to 512 per draw call); 512 KB static display list.
- Only the current room's collision boxes and enemies are live, so frame cost
  does not grow with the size of the world. All 246 rooms are constant
  tables (about 160 KB). Fixed pools: 64 hazards, 64 particles, 7 enemies.
- Off-screen scenery, enemies and triangles are skipped.
- No double-precision maths. Runs at the stock clock, 60 Hz target.
- The Memory Stick is written on menus, popups, area doors and bench rests.

## Tweaking the feel
Movement and combat constants are at the top of `src/game.h`.

## Editing
- Rooms and biomes: `tools/gen_world.py` (Act II: `tools/gen_expansion.py`),
  then `python3 tools/gen_world.py`.
- Backdrops and rock: `src/scenery.c`.
- Cover art: `python3 tools/make_cover.py` (needs Pillow).
- Enemies: the table at the top of `src/foes.c`.
- Bosses: move lists at the top of `src/boss2.c`; Act II boss art in `src/boss3.c`.
- Relics and prices: `src/relics.c`.

## Tests (on a PC)
    sh tests/run.sh

Can take an hour or more, mostly the playthrough: a route solver starts with no
abilities and moves only along routes it can complete with real button inputs.
Set `NOROUTES=1` to skip it. Skilled players can pogo off spikes to cross some
gaps early; the playthrough never needs that.

## Not included yet
Sound and music.
