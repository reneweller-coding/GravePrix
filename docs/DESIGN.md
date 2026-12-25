# GRAVE PRIX – design and data contract

This file is the contract between the engine and the content. Every data file, every agent and every piece of code
follows it. When the engine changes a format, it changes this file first.

## The game

GRAVE PRIX is a top-down combat racer for PC and Steam Deck (C++20, raylib 5.5, real-time 3D seen from above,
fixed north-up camera that zooms out with speed and looks ahead the way the car goes). Six cars race on closed circuits with walls; every car has a front
gun and can carry mines, rockets, spikes, oil, smoke and nitro. Wrecks stay on the track, burning.

The **career** is the heart of it: an underground racing league run by **Mortimer Graves**, owner of the funeral
group *Graves & Sons*, who earns twice from every race – from the betting and from the funerals. The player starts
in the lowest of five leagues with a rusty car and little money, races on race days (three offers per day), earns
prize money and bounties, buys and upgrades cars in the garage, buys weapons on the black market, borrows from a
loan shark, picks a sponsor, reads the tabloid after every race day, and climbs league by league. Each league ends
with a showdown against its champion; at the top waits Graves himself in his armoured hearse.

Other modes: **Quick race** (any unlocked track and car), **Derby** (an arena: the last car driving wins),
**Time trial** (alone, against the ghost of the best lap).

### Tone

Black humour as in the 90s combat racers: puns on death, funerals, insurance and car crashes; cheerful cynicism;
the funeral industry as the sponsor of the carnage. Never gore for its own sake, no real persons, no real brands,
no slurs. Every rival has a pun name and a personality.

### Originality (important)

GRAVE PRIX is an **original game in the genre** of top-down combat racing. It must not reuse anything specific
from Death Rally (1996/2012) or other games: no names of its drivers, cars, tracks, characters, items or places, no
quotes, no copied layouts, no copied music. Genre mechanics (racing for money, upgrades, weapons, a ranking, a final
boss) are fine; the content is ours.

### Languages

German and English. German is written in the code and data; English sits beside it (`title_en`, `desc_en`, ...)
and in `data/lang/en.txt` for the interface (see Lang.h). Every text a player sees exists in both languages. Car
names, rival names and the game's name may be English pun names in both languages, but texts are translated.

## Units and directions

- Metres and seconds. The ground is the plane y = 0, y is up.
- On the ground: x grows to the right (east), z grows **down the screen** (south).
- Headings and `rot` values in data are **degrees, 0 = up the screen (north, -z), clockwise**: 90 east, 180 south,
  270 (or -90) west. The forward vector of heading a is (sin a, -cos a) in (x, z).
- A car is ~4.0–5.8 m long and 1.7–2.3 m wide. Roads are 11–18 m wide. A lap is 600–1800 m. Top speeds are
  30–62 m/s (108–223 km/h).
- The camera sees about 70 m from top to bottom at rest and up to ~110 m at full speed.

## Data syntax

Everything lives in `data/` as plain UTF-8 text; the game reads every `.txt` below `data/`.

```
# a comment (also after a line's words: " # ...")
car rustbucket                   <- a block: its type and its name, at the start of the line
  title "Rustbucket"             <- the block's lines are indented (two spaces)
  price 0 mass=1050              <- key=value words are named values, other words are in order
  desc "Two words" desc_en "..." <- quotes keep words together
> A line of prose                <- lines starting with ">" are prose of the block (stories, news bodies)
```

- Names are lower-case ASCII with `_`. A name is unique per block type across all files.
- Numbers may be ranges `a..b` where noted: the value grows from a (level 0) to b (the top level).
- Colours: `#rgb`, `#rrggbb`, `#rrggbbaa` or names: white black steel gunmetal graphite silver ivory sand rust
  crimson red orange amber gold yellow lime green olive teal cyan sky blue navy violet magenta pink bone flesh moss
  chitin plasma ember. In car models also `paint`, `paint2`, `paint3` (the driver's colours, see Models).
- `GravePrix --validate` lists errors and warnings for all data; it must report 0 errors.

## Models (`data/models/*.txt`)

Cars, props, pickups and wrecks are built in code from parts (the Forge): round parts with smooth normals and worked
edges (`ForgeShapes.cpp`), and shells modelled in Blender or grown from distance fields. A little brightness noise; a
colour's `emit` says how much it glows.

Model space: x right, y up, **-z is the nose / front**. One unit is one metre. The origin is the middle of the
footprint on the ground (y = 0 is the ground the wheels stand on).

```
model car_rustbucket
  part body len=4.1 wid=1.72 hgt=0.62 y=0.32 color=paint round=5 nose=0.22 tail=0.12 drop=0.35
  part cabin len=2.0 wid=1.56 hgt=0.5 y=0.94 z=0.25 front=0.4 back=0.25 top=0.86 color=paint glass=#1a2228
  part wheel r=0.31 w=0.2 x=0.74 z=-1.25 front=1
  part wheel r=0.31 w=0.2 x=0.74 z=1.3
  part box w=0.32 h=0.12 d=0.06 x=0.55 y=0.55 z=-2.04 color=#fff6d0 emit=1 mirror=1   # headlights
  part box w=0.3 h=0.1 d=0.06 x=0.6 y=0.6 z=2.04 color=#ff2010 emit=0.9 mirror=1      # tail lights
```

Every part takes `x y z` (its place), `rot` (degrees about the up axis), `pitch`, `roll`, `color`, `emit` (0..1),
`noise` (facet brightness variation, default 0.06) and `mirror=1` (also built mirrored at -x; wheels, wings,
engines and guns with x ≠ 0 mirror by default).

| part | values |
|---|---|
| `body` | `len wid hgt round=4 nose=0.2 tail=0.15 drop=0.35 pinch=0.12 seg=12` — a car body lofted along z: a rounded box (`round` 2 = oval, 6+ = boxy); over the first `nose` share of its length the top drops by `drop` (a sloping bonnet), over the last `tail` share likewise; `pinch` narrows the ends |
| `cabin` | `len wid hgt front=0.35 back=0.3 top=0.85 glass=colour` — the greenhouse: a prism whose roof is shorter than its base by the `front`/`back` shares (sloped windscreen and rear window) and narrower by `top`; the windows are `glass`, the roof `color` |
| `wheel` | `r w front=0/1` — a wheel (tyre and hub, `hub=colour`); front wheels steer in the picture; all wheels spin. Not part of the body mesh |
| `hull` | `len wid hgt shape=dart/cigar/wedge/blob/box/needle/tear/hammer/arrow/hex seg round belly` — a body lofted along z |
| `bar` | `from="x,y,z" to="x,y,z" r=0.04 seg=6` — a tube between two points (roll bars, aerials, push bars) |
| `box` | `w h d taper` (taper: top smaller) |
| `wing` | `span root tip sweep thick dihedral stripe` — from x=0 outwards (spoilers: small span, `pitch`) |
| `fin` | `h root tip sweep thick` — a vertical plate |
| `engine` | `r len r2 glow=colour seg` — a cylinder along z with a glowing end at +z (exhausts) |
| `gun` | `r len` — a barrel along z |
| `cone`, `spike` | `r len r2` — a cone, tip forwards (-z) |
| `disc` | `r h seg` — a flat cylinder about the up axis |
| `dome` | `r rx ry rz` — a half ellipsoid on top |
| `sphere`/`ball` | `r rx ry rz seg` |
| `light` | `r` — a small glowing ball |
| `ring` | `r thick seg` — a torus about the up axis |
| `crystal` | `r len seg` — a double pyramid along z |
| `plate` | `pts="x,z;x,z;..." thick round` — a flat outline with worked edges |
| `lathe` | `pts="r,y;r,y;..." seg crease=40 sx=1 ribs rib=0.1` — a profile turned about the up axis: bottles, drums, urns, wheels; `ribs` flutes it like a column |
| `tube` | `pts="x,y,z;..." r r2 n=4 seg` — a bent tube through points (`n` steps between two), thinner towards `r2` |
| `loft` | `pts="x,z;..." prof="inset,y;..." crease=30 corner=0` — an outline through levels: a coffin's lid, a kerb, a car body; `corner` rounds the outline |
| `band` | `pts="x,y,z;..." w side="x,y,z" n=5` — a flat strap or cloth along points |
| `tyre` | `r w hole=0.58 wear=0.3` — a tyre with its tread, lying |
| `rock` | `r rx ry rz rough=0.16 cuts seed split freq=2.3 top=colour cover=0.62 sink strata lift col2` — a boulder: flat cuts, moss or snow (`top`) where it faces up, `strata` bands of `col2` a metre (the desert) |
| `canvas` | `r=5 r2=0.3 h=2.5 gores=16 sag=0.1 hem=0 col2` — a tent's or a carousel's roof: lengths of cloth in two colours, each hanging between its seams |
| `leaves` | `r / rx ry rz` or `w h d` or `ring`, `size=0.18 slim=0.42 flat=0.55 col2 core=1` — a clump of leaves round a rough dark core (egg, block for hedges, wreath) |
| `fir` | `h r snow sag` — tiers of drooping branches |
| `blossom`, `bag` | a flower (`r cup`), a filled sack (`w h d full creases`) |
| `shell` | `of=NAME color col2 col3 sx sy sz dent freq rust rustcol soot glass lights seed` — `assets/props/NAME.glb` (or `assets/cars`) as a part: parked cars, wrecks, statues, animals (see "Shells") |
| `greeble` | `n w d size seed` — random small boxes on an area |
| `crowd` | `n w d seated fill mourners umbrella flags team="#c,#c,.." seed` — a row of spectators along x over `w` metres, facing -z, standing on y = 0 (the seated ones on a bench 0.42 m high just behind): `n` seats, `fill` of them taken, `seated` of the people sitting, `mourners` of them in black (top hats, veils, black umbrellas), `umbrella` and `flags` the shares holding one, fans in the `team` colours (shirts, scarves, caps) or casual clothes; about 75 triangles a person, every vertex marked for the shader's crowd (see "Life on the stands, wind"). Not pitched or rolled |
| `banner` | `w h ad=sponsor\|slogan\|title\|say` — a board the renderer prints on, lying in the x-z plane (pitch it onto a roof), the text's top towards -z: the player's sponsor (Graves & Sons when there is none; every other stand Graves & Sons' slogan) or the slogan; the track's name in the venue's colours; what the track has to say. No facets of its own |

`mat=paint|glass|metal` on any part (without `emit`) makes it shine like varnish, glass or metal; `round=` sets the width of
its worked edge. Outlines stand up with `pitch=-90` (z becomes up). What the engine draws itself (guns, gear, pickups, hats)
lies in `data/models/gear.txt`.

Car colours: `paint` (main), `paint2` (second), `paint3` (trim) are replaced by the driver's colours (the player
picks theirs; rivals have their own). A car model should use `paint` on most of the body, `paint2` on stripes,
bonnet or roof, and `paint3` sparingly. Fixed colours (chrome, rubber, lights, glass, rust) stay as written.

Weapons are drawn by the engine (gun barrels on the bonnet, mine rack at the back, rocket pods on the roof) at the
car's `mount_front`, `mount_roof` and `mount_rear` points (see Cars).

Every car needs a **wreck** look: the engine blackens and dents the model itself; no separate model is needed.

Props use the same parts. Sizes: a gravestone ~1 m high, a crypt 4–6 m, a tree 6–12 m, a container 12 x 2.4 x
2.6 m, a street lamp 6 m. Props that carry a lamp mark it with a `light` part; the engine adds a real light there
at night when the prop has `lamp=1` in its model head line (`model lamp_old lamp=1`).

`GravePrix --gallery work/gallery.png [prefix]` draws every model (or those whose name starts with prefix) on a
sheet.

### Modelled cars (`assets/cars/<model>.glb`, `tools/cars3d/`)

A car model can be modelled properly instead of built from parts: `tools/cars3d/make_car.py` builds it in Blender
(background mode, plain bpy) from its description in `tools/cars3d/cars.json` and exports `assets/cars/<model>.glb`;
when that file exists the Forge takes the car's body from it (smooth normals as exported, no brightness noise) and
keeps the wheels, exhausts and lights of the model's parts, and the car's mount points stay where `data/cars` puts
them, so guns, pods, the coffin, the sticker, the mine rack, debris, dents and the wreck look work unchanged. The
description repeats the wheel spots of the model's `part wheel` lines (the arches are cut there); the body is a loft
of rounded sections (side profile `top`/`bottom`, plan corners, tumblehome, tuck); `"style": "modern"` makes body
and greenhouse one loft (`belt` line, `green` tumblehome along z, subdivided, flush `glass` by place, `strips` for
slim lamps and grilles), arches cut by a boolean and
flared, the greenhouse a grid over its side profile with inset panes, then `parts` (box, bar, lamp, tube, cyl,
tyre, sphere, cone, poly), `regions` (faces recoloured by place: a primer bonnet, rotten sills, an odd door),
`shutlines` and shrink-wrapped `decals` (rust). Materials by name: `paint0`..`paint2` the driver's colours (paint,
paint2, paint3), `light*` glows (`light_dim*` less), `glass`, `chrome*`, `rubber` and anything else keep the colour
they are given. Keep a car at about 8,000–12,000 triangles (the game draws them unindexed).

    "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --python-exit-code 1 -P tools/cars3d/make_car.py -- car_rustbucket

A description with a `detail` block gets the finer work of `tools/cars3d/detail.py` (all sixteen player cars have one):
`flare` (the arches' lips pressed out of the skin), `bulges`, `creases` (an edge along the flank), `domes`, `seams`
(real shut lines), `openings` (recessed grilles, lamps and tails: `slats`, `tubes`, `units`, a `cover` of `lens` or
`lens_red`), panes with a black `rim` and `inside` (tub, dashboard, seats, `cage`, the roof's lining). Outlines are
signed distances in one of the views `top` (x, z), `side` (z, y), `front`, `rear` (x, y); the skin is cut along them.
Soft shadows of the corners are baked into the vertex colours. A GLB with the material `inside` has see-through panes:
the Forge keeps `glass` and `lens*` in a mesh of their own (`ModelMesh::m_panes`), drawn after the body and not on a
wreck. Such a car may have about 25,000 to 40,000 triangles: uploaded with indices it costs fewer vertices than an old one of
12,000. `patches` recolour the skin inside an outline (rust with a brighter edge, a painted disc, a number), `curtains`
(in `inside`) hang pleated cloth behind the panes.

`kit` writes what every car has from a few numbers, so a description only says what is special about its car: `hood`,
`boot`, `hatch`, `doors` and `bumper` (their shut lines), `sill`, `handles` (flush, chrome, black, none), `mirror`, `wiper`,
`fin`, `fuel`, `plates`, `colors` (a door or a lid from another car). It also knows which panels can come off
(`losses`): six boxes along those shut lines go into `assets/cars/<model>.panels` beside the GLB (half width in front
and behind, lowest, highest, front, rear, innermost |x|, how far the panes above go along; `kit.loss` corrects single
ones). Under them `bays` builds what then shows: the engine (`engine: rear`), the boot with something in it, a van's
hold (`hold`: `stretcher`, `gold`, `freezer`), the beams behind the bumpers, and the cabin its sill and pillars. Materials
beginning with `bay`, `inside`, `cloth`, `grip`, `cage` or `curtain` lie inside the car: they stay when a panel goes and
mirror nothing (vertex alpha 6); the door's card goes with the door. The wheels: `style=muscle|alloy|steel|cap|truck` on `part wheel` takes `assets/cars/wheel_<style>.glb`
(`tools/cars3d/make_wheels.py`; white is tinted with `hub`).

`GravePrix --showroom rustbucket work/show.png [--yaws 240,60]` draws a car on the garage turntable (one view per
yaw side by side); `--gallery` (no graphics card needed) shows the modelled cars too; `--forge-cars` ignores them
(for before/after pictures).

### Shells (`assets/props/*.glb`, `tools/cars3d/props.py`, `tools/props3d/`)

`part shell of=NAME` puts a GLB into a model, in its own colours and as rusty, dented or burnt as the line says.

- **Vehicles by the road** (`tools/cars3d/props.py`, descriptions in `specs/props.json`): built like the cars, but 6,000 to
  8,000 triangles, with their soft shadows baked. `paint0..2` take `color`, `col2`, `col3`; `glass=0` leaves the panes out,
  `lights=0` puts the lamps out. Wrecks and stacks are the same shells, dented.
- **Figures** (`tools/props3d/figures.py [PREFIX]`, seconds each, no Blender): statues, gnomes, skulls, the clown's head,
  the crash dummy, dogs, penguins, birds, rats, alligators, carousel horses. `sdf.py` grows them from capsules, eggs, blocks,
  turned robes and rings (`Figure`), joins them smoothly, bakes colours and the shade in the folds into the corners and writes
  a GLB whose material `bake` tells the Forge that the corners hold the colours (alpha: matte, a shine, or a paint slot).
  A `_far` figure is the coarse one for crowds of them.
- **Furniture and machines in parts** (`tools/props_details.py [NAME ...]`, seconds, no Blender): the grandstand, the scrap
  heap, both cranes, the V8, the hedge one drives through with its remains and flying tufts, the apron's freight, the petrol
  pump, the underground's things, the news-stand, the bus stop, the ticket booth. It writes them into `data/models/*.txt`,
  each in its old place; change them there and not in the text. Inside a model `with m.at( x, y, z, rot, pitch, roll )`
  places a whole group, `m.text()` writes letters as strokes. Small flat things are `slab`s (12 triangles), only what is
  large or near gets worked edges (`box`, `block`).
- Still props go into the scene's chunks **welded** (`MeshBuilder::welded`): corners shared, about a third of the vertices.

## Cars (`data/cars/*.txt`)

```
car rustbucket
  title "Rustbucket"
  desc "..." desc_en "..."
  model car_rustbucket
  class 1               # 1 scrap .. 5 elite; 6 boss-only
  price 0               # 0: the starter car; sold for half of what was paid
  league 5              # on sale from this league on (5 lowest .. 1)
  mass 1050             # kg (heavier pushes harder and is pushed less)
  power 11              # m/s² of push at standstill with the engine at level 0
  top 36                # top speed m/s with the engine at level 0
  grip 1.0              # side grip (1 = an ordinary car on asphalt)
  brake 1.0
  steer 1.0             # how quickly it turns
  offroad 1.0           # grip off the road and on dirt, sand, snow (rally cars > 1)
  armor 100             # hit points with armour at level 0
  length 4.1 width 1.72 # its box for collisions
  engine i4             # its engine sound: tin i4 boxer v6 v8 v12 diesel rotary turbine electric
  horn plain            # plain truck dixie ice funeral siren klaxon
  gun mg                # its front gun (data/guns.txt)
  mount_front 0 0.9 -1.6   # x y z of the gun on the model
  mount_roof 0 1.4 0.3
  mount_rear 0 0.6 2.0
  upgrades engine=4 tires=4 armor=4 gun=4    # how many levels this car can take (1..6)
  upgrade_cost 1.0      # the price of its upgrades (x data/upgrades.txt)
  perk regen=0.5        # optional, see below
```

Perks (one or two per car, optional): `regen=hp/s` (repairs itself slowly), `bounty=x` (wrecks it causes pay x
times), `scare=1` (computer drivers make way when it comes from behind), `ramproof=x` (takes x of the ram damage),
`ammo=x` (gun ammo times x), `nitro=n` (+n nitro canisters each race), `mines=n` (+n free mines each race),
`slick=1` (its oil lasts twice as long).

Car classes and roughly how they compare (level-0 values; upgrades add up to ~+35 % power, +12 % top, +25 % grip,
+100 % armour):

| class | price | power | top | armour |
|---|---|---|---|---|
| 1 scrap | 0–6 k | 9–12 | 33–38 | 80–140 |
| 2 street | 8–20 k | 11–14 | 37–42 | 100–180 |
| 3 muscle | 25–45 k | 13–16 | 41–47 | 120–220 |
| 4 pro | 55–90 k | 15–18 | 45–52 | 140–260 |
| 5 elite | 110–180 k | 17–21 | 50–58 | 160–320 |
| 6 boss | — | 20 | 56 | 600 |

## Guns, gear and upgrades

`data/guns.txt`:

```
gun mg
  title "Bordkanone" title_en "Chain Gun"
  desc "..." desc_en "..."
  price 0               # 0: fitted to cars; else bought in the garage and fitted instead
  damage 3..7           # per bullet, from upgrade level 0 to the top level
  rate 9..15            # bullets a second
  ammo 150..320         # per race
  speed 170             # bullet speed m/s
  spread 1.6            # degrees
  range 80              # metres
  heat 0                # >0: no ammo, it overheats instead (flamer)
  kind bullet           # bullet | flame | shell
  sound mg
  color #ffd070
```

`data/gear.txt` — the black market's goods:

```
gear mine
  title "Tretmine" title_en "Landmine"
  desc ...
  kind mine             # mine rocket spikes oil smoke nitro ram plating
  price 150             # per pack
  pack 3                # how many a pack holds
  max 9                 # most a car can carry
  damage 45 radius=4 arm=0.6 life=90     # kind-specific values
```

Front gear (`FrontE`: rocket, harpoon, wreath) and rear gear (`RearE`: mines, spikes, oil, smoke, coffins) are each
chosen with their own key; the computer drivers pick by distance and by their `likes`. `harpoon` (needs `life`: how
long it flies; on a hit a `Rope` of the length it had pulls both cars together with `pull` N for `dur` s, more the
tauter it is), `wreath` (thrown in an arc, sticks to a roof and bursts after `dur` s with `damage radius`; a ram hands
it on, three times at most, not back at once; one that misses lies on the road as a mine), `coffin` (rolls along the
road against the race at `speed`, bounces off the kerbs, hurts by how hard it meets a car, `life`). GearDef's default
`life` is 60 s: give it for everything that flies.

Kinds: `mine` (dropped behind, arms after `arm` s, bursts on contact: `damage radius`), `rocket` (fired forward,
seeks the car ahead within `cone` degrees: `damage radius speed turn`), `spikes` (a strip behind: tyres burst,
grip x0.4 for `slow` s, `damage`), `oil` (a slick behind: no grip for ~0.7 s while on it, `life`), `smoke` (a cloud
behind: computer drivers in it steer badly, `life`), `nitro` (a canister: `boost` m/s² for `dur` s), `ram` (a
permanent plate per car: ram damage x`mult`, own ram damage x`self`), `plating` (permanent per car: +`hp`).

`data/upgrades.txt`:

```
upgrade engine
  title "Motor" title_en "Engine"
  cost 600 1400 2800 5200 9000 15000    # per level, times the car's upgrade_cost
  power 0.07 top 0.025                  # added per level (shares)
upgrade tires   ... grip 0.05 brake 0.05 offroad 0.05
upgrade armor   ... hp 0.18
upgrade gun     ... (moves the gun along its ranges)
```

Repairs cost money in proportion to the damage and the car's price (data/career.txt).

## Venues (`data/venues.txt`)

A venue is a place with its own look, sound and props; each has several tracks.

| key | place | league | look |
|---|---|---|---|
| `junkyard` | a scrap yard with car crushers and piles of wrecks | 5 | overcast day, rust, mud, gravel |
| `cemetery` | an old cemetery and its chapel district | 5 | night, fog, gravestones, crypts, cypresses |
| `docks` | a harbour with containers and cranes | 4 | dusk, rain, wet asphalt, water at the edge |
| `desert` | a desert town with a motel and a dry riverbed | 4 | glaring noon, sand, cacti, bleached bones |
| `refinery` | an oil refinery with flare stacks | 3 | night, flames, pipes, tanks, oil puddles |
| `swamp` | a bayou with stilt huts and sunken cars | 3 | humid dawn, mud, planks, shallow water |
| `downtown` | a city centre at night | 2 | night, neon, rain, wet streets, traffic lights |
| `pass` | a mountain pass in winter | 2 | snow, ice, fir trees, avalanche fences |
| `fairground` | an abandoned amusement park | 1 | dusk, rides, clowns, coloured bulbs |
| `proving` | a military proving ground | 1 | day, dust, craters, bunkers, tank traps |
| `estate` | Graves' estate: mausoleums, a private chapel, a gothic manor | final | thunderstorm night |
| `metro` | disused underground lines: platforms, tunnels, parked trains | 2 | indoors, almost only headlights |
| `lake` | a frozen lake with anglers' huts, penguins, a trapped ghost ship | 3 | pale winter day, snow, bare ice |
| `airport` | an airport: runway, apron, hangars, freight | 4 | dusk, wide concrete, taxiing planes |

```
venue cemetery
  title "Friedhof Ewige Ruh" title_en "Eternal Rest Cemetery"
  desc "..." desc_en "..."
  league 5
  time night                 # day dusk night dawn noon overcast
  weather fog                # clear rain snow fog dust storm
  sun dir=40 height=35 color=#8090c0 power=0.35      # direction (degrees), elevation, colour, strength
  ambient #202838 power=0.6
  fog #1a2030 density=0.012
  grade shadows=#8aa0c0 highlights=#e6f0ff amount=0.8 sat=0.85 contrast=1.03 vignette=0.8   # the picture's colour
  ground grass color=#2c3a24 color2=#3a3020          # what lies beside the road (grass dirt sand snow mud concrete gravel water)
  road asphalt color=#3a3a40 line=#c8c8b0            # the default road surface and its marking colour
  shoulder gravel color=#4a4438                      # the strip between road and wall
  wall stone                 # the default wall style
  props gravestone*8 cypress*2 crypt angel lamp_old  # props scattered beside the track (*n: weight)
  density 1.0                # how many of them
  litter flowers*4 wreath gravestone*2   # small things in a band 1-9 m beyond the road's edge
  loose wood_cross*3 bin                 # what stands on the shoulders and is knocked over
  smash market_flowers*3 bee_hive*2      # the larger ones that go to pieces, one every 55-110 m
  mourners 1                             # a funeral on foot walks beside the road
  gantry gantry_cemetery back=#1a2028 ink=#d8e8c0   # its own arch over the start, the colours of the name on it
  music cemetery             # assets/music/<name>.ogg (several pieces: cemetery, cemetery_2 ...)
  ambience cemetery          # the background loop (Audio)
```

Surfaces (road, shoulder, ground and patches): `asphalt concrete cobble dirt gravel sand mud snow ice metal wood
water grass`. Grip and drag: asphalt 1.0, concrete 0.97, cobble 0.9, metal 0.85, wood 0.9, dirt 0.8, grass 0.72,
gravel 0.72, water 0.7 (and drag), snow 0.6, sand 0.65 (drag), mud 0.55 (drag), ice 0.35.

Wall styles: `concrete` (jersey barriers), `tires` (stacked tyres), `rail` (steel guardrail), `stone` (old stone
wall), `iron` (wrought-iron fence on a plinth), `fence` (chain-link), `wood` (planks), `containers`, `sandbags`,
`snowbank`, `pipes`, `hedge`, `scrap` (piled wrecks), `neon` (city barriers with light strips), `none` (no wall:
only for crossings; the edge is still solid). Drawn from the parts above (`Renderer`): tyres with treads, hedges of leaves,
snow banks with lumps, plastic barriers with fork slots, and for `scrap` pressed car bodies, crumpled and rusty.

## Tracks (`data/tracks/<venue>.txt`)

A track is a closed loop described by a **turtle path**: from the start line, straights and arcs, then `close`
joins the end smoothly back to the start.

```
track cem_chapel
  title "Kapellenkurve" title_en "Chapel Bend"
  venue cemetery
  laps 4                     # 3..6
  width 13                   # road width in metres (11..18)
  shoulder 3                 # the strip each side between road and wall (2..6)
  start 0 0 90               # x z heading: the start line and the direction of travel
  straight 90
  right 90 r=35              # an arc to the right through 90 degrees on radius 35 (radius of the centre line)
  straight 40 w=16           # the width changes to 16 over this piece
  left 120 r=22 surface=cobble   # the road surface of this piece
  straight 60 wall=tires     # the wall style along this piece
  right 30 r=80
  close                      # joins back to the start (keep the gap and the turn small: let the path come
                             #   back near the start, heading roughly the start's way)
```

Path pieces: `straight L`, `left DEG r=R`, `right DEG r=R`. Values on a piece: `w=` (width at its end, blended
from the width before), `surface=` (road surface of the piece), `wall=` (wall style), `wall_left=` / `wall_right=`
(the style of one side only), `shoulder=`.

Things along the track: `at=` is the distance along the centre line from the start line (metres); `lat=` is the
side position as a share of the half width (-1 the left edge, 0 the middle, 1 the right edge, looking the way of
travel). Outside the road, `side=left|right|both` and `off=` metres beyond the wall.

```
  pickup cash at=120 lat=0.4        # cash wrench ammo nitro mine rocket mystery
  hazard oil at=300 lat=-0.3 r=3    # oil (a slick) barrel (explodes when shot or hit) mine (a live mine)
  obstacle pillar at=410 lat=0.5 r=1.2 model=pillar_stone   # a solid round thing on the road
  patch ice at=500 len=40 lat=0 w=10    # a patch of another surface on the road (any surface; the AI slows for it
                                         #   on its line and steers round oil and ice when there is room)
  prop crypt at=200 side=right off=6 rot=90    # one prop beside the track
  row gravestone at=50 len=120 side=both off=2 every=3   # props in a row along the wall (mix=a,b: others take turns with it)
  place crane x=40 z=-120 rot=30    # a prop at a point of the map (x z in metres, the start is 0 0)
  lamps lamp_old every=45 side=both   # lamps along the track (lit at night)
  bridge at=600 len=60              # the road runs over a bridge here (drawn so; for figure-eight tracks)
```

- Every track gets scattered props from its venue automatically (`density 0` on the track turns that off).
- Pickups: without `pickup` lines the engine places ~1 every 120 m. Picked-up items come back after 20 s.
- **Crossings** (figure eights) are allowed where the path crosses itself at more than 35°; mark one of the two
  passes with `bridge` (drawn as a bridge; still a flat crossing for the cars). Elsewhere two parts of the track must
  stay apart: centre lines at least (width + 2 shoulders + 6 m) apart.
- `motif MODEL`: the track's own small thing, set up all round the lap; `say "TEXT"`: what it has painted on its road
  (English, like all writing on the road). See "Landmarks".
- `reverse 1` in a track's block lets the career offer it the other way round as well; `mirror 1` mirrored.
- Lengths 600–1800 m; tight hairpins r ≥ 12, ordinary corners r 20–60, sweepers r 80+.

The track's clockwork (`src/Movers.cpp`, all by the race clock, so a race replays the same way):

```
  train at=374 period=40 offset=12          # a level crossing: 5 s of bells, then a goods train across the road
  drawbridge at=695 len=24 period=50        # a bascule bridge: bells, 3 s up, 8 s up, 3 s down (a wall while up)
  rockfall at=300 len=120 period=10         # a rock falls somewhere on these 120 m every 10 s, lies there 12 s
  weather rain lap=2                        # rain (grip -16 % on hard roads) or fog comes when the leader starts lap 2
```

The AI stops short of a train or a raised bridge, goes through when it is already too close to stop, and steers
round rocks. Random tracks (`src/RandomTrack.cpp`): `randomTrack( venue, seed )` turns dice into straights and
corners that close with `close`, checks them like a hand-made track (both directions, no warnings) and registers
"rnd_<venue>_<seed>" outside the track order; the tools take such names (`--sim rnd_cemetery_7`).

Check a track with `GravePrix --trackshot <name> work/maps/<name>.png` (a map: road, walls, start, numbers every
100 m, pickups and props, warnings drawn in red) and `GravePrix --sim <name>` (six computer drivers race it; prints
lap times and where cars got stuck). `--validate` must report 0 errors for every track.

## Driving and the assist

The arcade model (13.11.2026, the user: "Die Kurvensteuerung ist immer noch unterirdisch"; `World::physics`, the
constants at the top of Sim.cpp). Until 1.0.1 the nose turned no faster than the grip carried (1.4 x grip x 15 m/s²
/ speed with the assist): at 108 km/h the first car turned on a 39 m radius, nine car lengths, and every track had a
bend that asked for the brake down to 36-76 % of top speed long before it. Top-down racers of the kind turn on two
to four car lengths. Now, for every car, the player's and the computer's:

- **The nose** turns as fast as the steering asks at any speed: full lock is 2.4 rad/s, a third less at full speed
  (`steerShare`), times the car's `steer` with half its spread (`SteerSpread`: 1.22 turns 11 % quicker, 0.8 10 %
  slower; at speed it now turns the nose too, the reaper's taps were too coarse for a keyboard). `fullLock`. Nothing
  holds the nose to the grip any more.
- **The tyres** swing the path round to the nose: they take the slip (the speed across the nose) away at `TyreBite`
  per second, at most with `TyreHold` x 15 m/s² x the car's grip x the ground's grip (`sideGrip`). A turn within the
  grip leaves a small slip that settles at once; beyond it the car slides. The nose swings back towards the path by
  itself (`TyreAlign` per second per radian of slide) unless the steering holds it, as a real car's front wheels
  straighten a slide: let go of the key and the slide is over (`--handling`'s "settle"). The straightening is what
  a keyboard needs: every tap leaves a slip, and the hands of a person (`World::hands`) lap the final's hedge maze
  6.8 % quicker with 5 than with 3.5 and 20 % slower with 2.
- **Scrub:** steering held beyond the turn the tyres carry at this speed (hold / speed) slows the car, as a real car
  ploughs: 1 m/s² per m/s² of the excess, at most as hard as the tyres hold, and the drive slips by the same share.
  A bend taken too fast costs speed in the bend instead of the wall or the brake long before it. What counts is the
  steering held over a quarter of a second (`Car::m_lock`), so short taps steer without scrubbing and a held key
  scrubs (measured on the wheels of a tenth of a second ago, the tapping hands of the career's test driver lost the
  final against Graves for ever: two Blechschaden careers of six, 190 finals each). On ice the tyres scrub no harder
  than they grip: the car slides on.
- The handbrake: the rear holds 35 %, the nose turns half again as fast, no scrub, nothing straightens: the drift.
  Oil (grip x 0.18), spikes (x 0.55), the surfaces, rain and the engine upgrades' `slip` scale hold and bite as
  before; reversing (the brake held at a standstill) and the reversing lights are unchanged.

| rustbucket, stock (`--handling`) | 1.0.1 assist on | assist on | assist off |
|---|---|---|---|
| U-turn at full throttle from 36 / 72 / 108 km/h (width) | 24.5 / 33.8 / 39.1 m | 16.0 / 19.6 / 21.7 m | 13.9 / 16.4 / 17.8 m |
| full lock held 5 s at full throttle: circle, speed | 2.0 m at 24 km/h | 7.5 m at 45 km/h | 6.1 m at 38 km/h |
| a 0.1 s tap at 90 km/h turns the car | 5.1 deg | 8.2 deg | 8.6 deg |
| slide gone (< 1 m/s) after letting go of 1.5 s of full lock (1.0.1 off: 0.95 s) | 0.15 s | 0.08 s | 0.18 s |
| half a second of handbrake and full lock from 72 km/h | | car 70 deg, path 5 deg | car 70 deg, path 4 deg |
| two seconds of full lock on ice from 72 km/h | | car 90 deg, path 46 deg | car 114 deg, path 50 deg |

Bigger, stronger cars carry more speed round a held full lock (the mausoleum at engine level 4: a 13 m circle at
71 km/h, its U-turn from 108 km/h 33 m wide). `GravePrix --handling [--car NAME] [--level N] [--wall]` prints the
table (reversing, 90 degrees, U-turns and the circle at each speed, the settling slide, the handbrake, ice and a tap,
with and without the assist; `--wall` drives into a wall and backs out); `--handling --tracks` lists every race
track's slowest bend for that car (the speed its tyres carry on the racing line's tightest curve against its top
speed) and the bends' radii (10 % 15 m, median 40 m: the first car's slowest bends carry 38-79 % of top, median 53 %,
with the assist: the hold is about the old one, a too fast entry scrubs instead).

**The assist** (`Settings::m_assist`, `CarSetup::m_assist`), three levels, the options cycle them:

- **0 off**, for experts: hold 1.3, bite 10/s, align 2.5: the tyres every computer driver has; the car slides
  further and longer and holds less. A career race won so earns "Wie früher" (`old_school`).
- **1 on** (the default): hold 1.5, bite 16/s, align 5: grippy, a slide settles as soon as the key is let go.
- **2 on with the brake help** (`World::brakeHelp`): as 1, and the car lifts the throttle when it is faster than the
  bends ahead allow and brakes when it is more than 1 m/s faster (as hard as the excess / 5 m/s, at least a quarter):
  the computer drivers' plan for the bends (`World::cornerSpeed`: the racing line's curvature against the side grip
  on the ground there, with room to brake) at 95 % of the grip. It only ever takes away (never more throttle than the
  driver gives, never less brake) and keeps out of reversing, the handbrake, derbies and a car across the road. A
  driver who never lifts for a bend (`--flatout`, with a person's hands) hit the walls 3763 times over all tracks
  with the assist and 1365 times with the brake help (28.8 against 30.2 m/s; a careful driver 1252 times at 30.2).

Settings files from before the levels (`assist 1` / `assist 0`) read as on / off. `--careersim --assist 0|1|2`,
`--sim --assist [LEVEL]` (1 without a level), `tools/careersweep.py --assist`.

**The computer drivers** steer by the arc from where the car is going (its path, not its nose) through the point
ahead: the turn it asks over `fullLock` is the share of lock, 1.3 times that for the tyres' slip and the
straightening, the nose's swing damped (holding the lock to what the tyres carry cost 4 % of the pace and half again
as many wall hits: the line needs its corrections). Their bends are planned with `sideGrip` (`World::cornerSpeed`).
In a derby they hunt with no more lock than the tyres carry, unless the target is far round (scrubbing would cost the
ram its speed). The obstacles (posts, tank traps, rocks, barrels) collide with the car's whole box, not eight points
of it: a tank trap between the points held cars on prv_shellshock for good (324 times in one race of the field).

Measured over all 45 race tracks (`--simall --peaceful`, 1.0.1 against now): the computer field 30.25 -> 31.67 m/s,
stuck 372 -> 26 (48 without prv_shellshock's tank trap), wall hits 1533 -> 1430; a person's hands with the assist
(`--assist --hands 0.3`) 28.54 -> 30.22 m/s, stuck 48 -> 26, wall hits 1443 -> 1252; the clean bot with the assist
30.80 -> 32.84 m/s, wall hits 1155 -> 1209. So the hands keep about their distance to the field (94.3 -> 95.4 %), the
clean bot (a pad) gains 2 %. Derbies last longer (18 armed: 2257 -> 2858 s, 84 wrecks both): the grippier cars get
away from a ram more often. The career (`tools/careersweep.py`, the practised hands 0.3 and the clean bot, the same
seeds as for 1.0.1): Schonfrist 3/3 won in 56-79 days (53-83), Blechschaden six seeds 6/6 in 80-151 days (83-120, the
mean 104 both), Totalschaden 0/3 (bankrupt in league 3; before stopped in leagues 3-4); the clean bot wins d0-d2 3/3
(29-52 days), over six seeds d3 5/6 and d4 4/6 (1.0.1: 6/6 and 3/6). Graves at the final drives at 0.89 instead of
0.9: the car the test driver mostly reaches him in, the reaper with every upgrade (`--careersim --final reaper --hands
0.3`, Blechschaden, eight seeds), needed 7-16 finals with 0.88, 17-39 with 0.9 and 10-27 with 1.0.1 (two seeds of
eight more than 40 each).

## Balance: a person's hands, steeper leagues, upgrades with a price

`CarSetup::m_hands` (0..1) makes a computer driver drive like a person at a keyboard (`World::hands`): its inputs come
late (0.07 s practised .. 0.2 s a beginner), the steering keys know only full lock or nothing (tapped out in tenths
of a second, a little too much), the pedals only all or nothing. `--careersim --hands 0.3` (a practised player),
`--sim --hands 1`, `tools/careersweep.py --hands`. With such hands the slide was 2.7 m/s without the assist and 0.5
with it; the clean bot (no hands) hardly needs it.

The leagues get steeper (`data/leagues.txt` `pace` and `skill`: the rivals' engines and driving): league 5 is gentle
(0.86 / 0.78), league 1 harsher (0.96 / 0.95), Graves at the final 0.89 / 0.9 (0.9 / 0.9 before the arcade model,
"Driving and the assist"); Sargnagel and Totentanz drive 1.5 % faster to make up for it. Measured with the practised hands (0.3, three seeds): Schonfrist won in 77 to 143 days,
the places rising from about 2 in league 5 to about 3 in league 1; Blechschaden reaches league 1 (place 3.5 to 4
there with the 3.3 t mausoleum the bot buys); Totalschaden reaches leagues 3 and 2; Sargnagel and Totentanz are for
the clean bot. The career bot is no judge of cars: a person would pick a lighter one. And every upgrade has its price on the road (`data/upgrades.txt`):
`slip` (the engine: the rear's grip lost per level under full throttle at speed; the computer drivers corner with
half of it in hand), `drag` (the tyres: top speed lost per level), `mass` (the armour: weight per level, power and
braking scaled by the lighter car's share, harder in crashes). The garage shows the next level's numbers.

## Loose things and life by the road

Venues name `loose` models (bins, cones, crates, sawhorses, grave crosses, snowmen, gnomes, hydrants ...,
`data/models/props_loose.txt`): `Track::loose` puts one on a shoulder now and then (inside the walls, never at the
start, the clockwork, a pickup or an obstacle), sometimes two or three together. The race moves them (`World::m_loose`):
a car or a bullet or a blast knocks them flying, they tip over (tumbleweeds and tyres roll, snowmen burst, hydrants
break and spout for a while), slide to a stop and stay; the car loses 1.5 % of its speed. `EvE::LOOSE` tells the
sound and the pictures.

**What goes to pieces.** A model with a `smash` line (`SmashDef` in Data.h; `data/models/smash.txt`, written by
`tools/props_smash.py`) falls apart in a way of its own:

```
model market_stall scale=1.2
  smash kind=smashes r=1.55 d=1.05 h=2.6 points=35 slow=0.965 shed="chk_plank*3;ball_melon*5" dust="#c8483a:14:chip" spill="#7a1c18" sound=wood say="Marktlücke" say_en="Gap in the market"
```

`kind` is `tips`, `rolls`, `bursts`, `spouts`, `smashes` (gone, or `left=MODEL` stays, tipped over) or `wheels` (it
rolls off the way it was hit and falls over at a wall). `shed` names the pieces that fly (a model called `ball_...`
rolls on after it has landed), `dust` puffs (`#colour:how many:smoke|soft|chip`), `spill` a puddle, `sound` one of the
mixtures in `AppRace.cpp`, `points` the applause (`StyleE::SMASHED`, called by `say`), `slow` what is left of the car's
speed, `r d h` its size (`d`: half its depth, its front to the road). `stick=MODEL` wraps itself round the car's nose
for three seconds, `bees=1` sends a swarm after the car for seven. The pictures are `src/RenderSmash.cpp`. A venue's
`smash` list says which it has: `Track::smashable` puts one up every 55-110 m where the shoulder has room, and one of
the four things across each side way is one of them. `--shot TRACK out.png --time 5 --knock MODEL 0.3` drives the leader
into the first one 0.3 s before the picture; `--simall` counts what was run over.

**The funeral on foot** (`src/RenderWalk.cpp`; a venue with `mourners 1`, the cemetery): `Track::mourners` looks for 48 m
of free verge and keeps the closed way in `Track::m_walk`; an undertaker, four bearers with the coffin, the widow and
the mourners with torches walk it. A fast car within 17 m, and they drop the coffin and run; the lid slides off and the
dead man sits up to see who it was. When it has been quiet for two and a half seconds they come back, shut the lid and
walk on. Pictures only. `--walk 0` looks at them, `--walk 1.5` drives a car past 1.5 s before the picture.

The estate got its garden (`tools/props_estate_v2.py`, eight more scenes): a hedge maze, the pool with a hearse gone
in nose first, a greenhouse, a gazebo, a weeping angel, topiary skulls and an army of garden gnomes.

Life by the road is only pictures (`Renderer::life`): people near the road (`fig_*`, `crowd_*` within 22 m) are not
baked: a fast car close by and one throws themself flat (crowds step back and hop); flocks of the venue's birds
(crows, gulls, pigeons, vultures, the estate's bats) sit beyond the shoulders and fly up when a car comes, back when
it is quiet; a dog at each kennel (and a black one at the estate's gates) runs along with the field as far as its
chain lets it, barking. `Renderer::m_cues` asks the race for the sounds (`SfxE::BIRDS_UP`, `SfxE::DOG_BARK`).

The people themselves are skinned figures (`src/People.cpp`, `src/Skin.cpp` from DARK CONCORDANCE) in real clothes:
six looks built by `tools/make_people_mpfb.py` in Blender with MPFB (MakeHuman, CC0): Graves' black suit with
gloves, Ricky's jacket over jeans, overalls over a T-shirt (marshals, mechanics, workers), a suit (undertakers,
mourners), a tramp's jacket, a widow's blouse and skirt, fans' T-shirts and jeans. The textures are baked into the
vertex colours (the brows and the hair laid onto the skin under them), the vertex alpha says what each part is (kept,
top, legs, hair, skin, reflective tape cut in as its own band); one mesh per look, decimated to about 3,200 triangles
(14,000 for Graves and Ricky), on MPFB's game engine rig with an `A_TPose` clip the retargeting measures from. The
animation libraries are cut to the clips played by `tools/make_people3d.py` (`assets/models/people3d`). An outfit
names its look and tints its top, legs, hair and skin keeping the texture's folds (the brightness against the part's
mean). Hats and held things are Forge models on the head bone and in the fist
(top hats, caps, a hard hat, the yellow flag, Ricky's microphone, the widow's umbrella). The library's idles stand
like a fighter (the feet three hip-widths apart, the knees bent, the elbows out, fists), so `People::stand` draws the
feet in under the hips by IK and raises the body until the knees are nearly straight (the feet flat as the clip had
them), the free arms hang loosely (`relaxArm`) and the fingers are half way back to the T-pose's (`relaxHands`). The
acts are the library's clips with the arms set by IK on top: idle (some fold their arms), cheer, clap, wave, the flag swung overhead, a
microphone at the mouth, and the dive aside (Death01, then LayToIdle). Skinned on the CPU into a mesh per figure (once
a frame, the shadow pass reuses it), so the lit and the depth shaders, the contact shadows and the fog need nothing
new. `fig_*` become an outfit each, skinned within 50 m of the view, at most 24 a picture; their clock ticks 30 times a
second, each figure on its own beat, so each is skinned every other picture. The podium has Graves clapping and Ricky
waving with the microphone and talking into it; the marshals beside a wreck swing the yellow flag. `--oldpeople` draws
the Forge's figures instead and leaves the stands empty (for comparisons),
`--podium FILE` pictures the podium, `--shot ... --near MODEL [N]` looks at a prop by the road.

## The walls, and how they give

The showdown asks the league's points (40) in the first season, six fewer in every further season spent in the
league, down to 22 (`Career::showdownPoints`), and the place it asks widens from second to third after two seasons and
fourth after four (`Career::showdownRank`): a mid-field driver is not held for ever, the duel with the champion stays
the gate. Every final Graves wins costs him two per cent of his pace, at most twelve (`Career::m_finalsLost`, his
rheumatism).

## Career slots and the credits

Three careers (`career.txt`, `career2.txt`, `career3.txt` in the player's folder; the first is the old single one).
"Continue" goes straight on with the only one, else shows them; "New career" takes the first slot while there is
none, else asks where (a taken slot is overwritten when chosen twice). The credits roll (`App::credits`) from the
title and after Graves is beaten (the ending, the credits, the table): the people of Graves & Sons, the whole field
(this career's dead marked, and in memoriam with their last words), the tools, the licence.

## Graves' jobs (`JobE`, `Career::jobDone`)

Every other race day or so a fourth card: a job for Graves on a track of the league, half the purse for places, no
league points, paid apart (`Offer::m_pay`: 0.8 to 1.1 of the purse). Coffin: a coffin on the roof (`Renderer::
m_roofCoffin`), the finish with at most 40 % of the armour lost, else it falls off. Debtor: a rival of the field
(`Offer::m_target`) must be wrecked by the player. Escort: Graves' hearse (`CarSetup::m_escort`, the pallbearer, slow
and unarmed) must finish; the rivals ram it first and shoot at it from a wider angle. Wreaths: nine `wreath` pickups
on the racing line (back after 15 s); six to pick up. The tabloid reports either way (`job_done_<key>`,
`job_failed_<key>`), Graves says why at the start (`job_<key>`), Ricky when it is decided. The career bot leaves
them alone unless `--jobs`.

## Epitaphs and the crypt (`data/awards.txt`, `AppAwards.cpp`)

65 epitaphs over all races and careers (`Records::m_awards`, with counters `m_count` and the venues and tracks raced
`m_seen`); the code checks them by key after every race step (events), at a race's end and after a career race (the
report, the rivals, the tabloid), and in the shops. A new one is a toast and a stamp; the crypt shows them as
gravestones (title screen and paddock). The app tests earn none.

## The test drive (`App::startTutorial`)

Eight steps on `test_undertaker` (Graves & Sons' yard), a time trial alone: throttle and steering, braking, the
handbrake in a hairpin, shooting three barrels, a mine, nitro, a rocket, the line. Ricky explains each (`tut_1` ..
`tut_8`, `tut_done`), a panel shows the step and its key. Passing it earns the licence (`Records::m_tutorial`). It
heads the paddock's list on a career's first day and is on the title screen.

## The driving school (`AppSchool.cpp`)

From the options' driving tab, a screen of its own (`ScreenE::SCHOOL`): three exercises on the proving ground
(`data/tracks/school.txt`, `test_` names: no career, quick race or menu backdrop takes them), one lap each, alone, a
Rustbucket with engine, tyres and armour at level 2 and no weapons, the player's assist; the racing line is on and
the game speed is ignored (`App::m_schoolOn`). A career is set aside meanwhile (`m_schoolCareer`).

- **Slalom** (`test_school_slalom`): nine gates on the first straight, 30 m apart, their middles at 0.45 of the half
  width left and right in turn, 4.6 m wide. A track line `gate at= lat= w=` makes a `GateSpot` and two cones in
  `Track::m_loose` (they fly when hit). A gate counts as passed when the car's distance reaches it, by its offset from
  the centre then (`App::schoolStep`); a missed gate costs 2 s, a cone knocked over (`EvE::LOOSE`, "cone") 1 s; gates
  not reached at the finish count as missed.
- **Hairpins** (`test_school_hairpin`): two 260 m straights joined by hairpins of 12.5 m.
- **Esses** (`test_school_esses`): two strings of left 60°, right 120°, left 60° (radius 30, then 20).

`school bronze= silver= gold=` gives the medals' times (seconds with the penalties), set from the computer drivers'
best run on a free road (`--sim TRACK --laps 1 --car rustbucket`: 28.3, 22.6, 37.1 s) with a little for weaving: gold
about 6 % above it, silver 12-15 %, bronze 28-30 %. The best time per exercise goes into `Records::m_bestLap`, the
best medal into `Records::m_count["school_<track>"]`; three golds earn `school_gold`. A time trial's ghost (the best
lap) runs along. App test word `school N` starts exercise N.

## The racing line, the tyres' warning, the game speed

**The racing line** (option "Ideallinie", off by default; always on in the driving school): `World::speedPlan` gives
every sample of the lap the speed the car may have there: the racing line's curvature against 0.95 of its tyres' side
grip on the ground there (and the rain), braked back from the next bend at its brakes on that ground (two passes
round the lap), as the computer drivers' `cornerSpeed` plans it. `App::racingLine` puts points every 2 m from 4 m
ahead of the nose to 4 s at the speed (60-170 m), each coloured by the car's speed now against the plan there: 1 m/s
under it and more green, up to 1 m/s over yellow, 3 m/s over and more red (the plan brakes in time, so red starts
where the braking must start). The renderer (`Renderer::m_guide`, `drawDecals`) draws a soft band 1.4 m wide under
the cars, fading in near the car and out towards its end; the red-green palette draws blue, pale yellow and orange.

**The tyres' warning** (option "Reifen warnen", on): the physics keeps `Car::m_gripUse`, the larger of the slip's
share of the grip (it squeals from 0.9, so divided by 0.9) and the turn the steering asks against what the tyres carry
(it scrubs from 1), smoothed over a tenth of a second. From 0.78 to 0.97 a thin whine fades in (`LoopE::TYRE_SING`,
1640 Hz, higher as it rises) and the pad hums a little; above 1 the squeal takes over. Not off the road.

**Game speed** (option "Spieltempo", 70-100 % in steps of 5): the race steps slower (`App::race` feeds the steps
`dt x speed`; the renderer's effects too), the screen and the camera keep their pace. Best laps and ghosts are kept
only at 100 %.

## The options' tabs

`App::options` builds its rows per tab (Bild, Ton, Anzeige, Fahren; Q/E, PageUp/PageDown, LB/RB or the mouse on the
tab's name): a text, what left/right or accept does to it, a line of help shown in a panel beside the list, and
whether the renderer, the sound or the text follow (`applySettings`). Buttons: the driving school, the controls, the
benchmark; the last row of every tab goes back. The tab stays when the controls are left (`m_optTab`).

## Slipstream and applause (`World::draft`, `World::style`)

Within `DraftReach` behind a car going the same way at speed, in its tracks, `Car::m_draft` builds up in half a second:
more pull and top speed; the computer's cars get `DraftRivals` of it. Not in a derby. `World::applaud` adds a trick's points to `Car::m_pot`, only for the humans' and
the player's cars: tricks within `ChainHold` make a chain (x1 .. x5), the same trick again is worth half. A wreck loses
the pot (`StyleE::LOST`); `applausePay` turns it into money at the finish of a career's race, `CareerSim` prints it by
its kinds.

## Jumps and side ways (`src/Shortcuts.cpp`)

`Track::build` looks for one side way per track (a chord across a bend that is clear of everything and saves a slow and
a fast reference car between `WorthLeast` and `WorthMost` seconds a lap; `--simall --cuts always|never --cars 1`
measures it) and up to three ramps on straights. Its ground looks like the shoulders' but drives like dirt (`m_look`,
`m_surface`); the computer's drivers take it by temper, in cars up to 5.3 m. A car is on a side way only past the
road's shoulder (`Track::locate` gives `m_cut` and `m_u`, the way along it); its distance goes on as if on the road, so
it cannot be used to win laps. In the air (`Car::m_y`, `m_vy`) there is no grip and no steering; landing costs a little
speed. `--tracks` lists them, the track maps draw side ways orange and ramps pink; `--simall` counts both.

## Last One Gets Collected, Burial Fund Heist (`World::rules`)

`ModeE::LAST`: the first lap sorts the field; then, as soon as all cars but one have finished lap `m_round`, that one
is `m_collected`: it rolls to a stop, the airship's hook takes it (the same as for wrecks, at once) and the next lap
decides again. Wrecks shorten the race. The last car driving finishes first; the others rank by when they went out. No
clock and no time limit.

`ModeE::HEIST`: `moneyTruck()` goes first in the field (`CarSetup::m_escort`, `World::m_truck`), 45 m ahead of the grid, with
`TruckHp` armour for every car after it. It loses `Sacks` sacks on the way to a wreck and `SacksBurst` more when it bursts;
they are pickups of the kind `loot` that do not come back. The rank goes by `Car::m_loot`; a wrecked rival's sacks lie on
the road again. The race ends with the truck's last lap, or when it is cracked and its sacks are gone (45 s at most). In
the career a sack is worth `SackShare` of the purse. The computer drivers stay behind the truck, each at its own
distance, and steer for the sacks. `--simall --mode last|heist` races every track that way.

## The flight before the race (`AppFlight.cpp`)

Before the lights the camera flies from the stretch of road with the most standing round it (90 to 200 m off) to the
player's car, four to seven seconds, the venue's and the track's names over it. It ends exactly where the race's camera
begins. It hardly turns (turning makes people sick). The race waits; any key ends it with a short dip to black. Not with
two players, in the driving school, on the test drive, or when a race is started again from the pause; off in the
options. Scripted runs leave it out unless the settings say `flight 2` (`tools/apptest_flight.txt`).

## The photo mode (`App::photoMode`)

From the pause: `View::m_free` with `m_yaw` and `m_tilt` (42 to 89 degrees: lower would show the edge of the built
world), the race standing still, the vignette of a damaged car and the racing line left out. The picture is the
renderer's own target, without the display, saved to `photos/` in the user's folder. Not with two players.

## The replay

`App::raceStep` keeps the last eight seconds of the race (480 whole `World` steps in a ring, 15-25 MB) while the option
"Wiederholung im Ziel" is on (not in the school or the test drive); 1.5 s after a human's finish or wreck (in a derby
after any wreck) it stops, so a long run-out cannot push the moment out, and a later moment starts it again. When the race ends `App::startReplay` looks for the
moment: a human's finish, else a human's wreck, else the winner's finish, in a derby the last wreck; the clip runs
from 2.5 s before it to 1.5 s after. `App::replay` plays it at 0.35 of the speed: each step's events go to the
renderer once (the sparks, the confetti and the fireworks come again), three cameras at the track cut over it (one
waiting where the moment happens at 30 m, one low behind the car at 20 m, one wide above the line rising from 36 m),
bars at the top and the bottom, "WIEDERHOLUNG" with a blinking red dot, who it is; the applause or a slowed-down
explosion at the moment. Enter, Esc or a click skip it. With two players it fills the screen. The app tests skip it
unless the script says `replayon`.

## Two players on one screen

The quick race's row "Spieler: 1/2" (races and derbies; the second player needs a pad: with one pad the first player
keeps the keys, with two the first takes the first pad and the keys, `Input::route`). The second human is the same car
in another paint (`scheme( colour + 5 )`) beside the first on the grid (`App::m_player2`). Two renderers half the
screen wide each (`App::splitViews`; `applySettings` keeps them split while racing), two cameras (`App::leadCamera`
for each player: 12 % higher, the lead across the half 0.55 of the full one), each half its own display
(`App::splitHud`: place, lap and time, armour, ammunition, gear, speed, a word when finished or wrecked), the map, the
countdown and the announcer shared in the middle (`App::miniMap`). The pace notes, the shouts and the automatic
miniature look's watch stay with one player. Both engines are heard close; the sound's ear is the first player's
camera. App test word `split` (two players without a pad; `drive` gives both cars to the computer).

## Graves & Sons collect the wrecks

Not in a derby (its wrecks are the arena's furniture): `World::TowAfter` (10 s) after a car is wrecked
`Car::m_tow` starts; the wreck stays where it lies (`m_towAt`). After `World::TowLift` (3.5 s) it leaves the ground
(`m_gone`: its position far away, so nothing on the track meets it again; the computer drivers look past it). The
pictures (`Renderer::drawTow`, `drawCar`): the hook (`tow_hook`, a black block with the firm's brass plate) comes down
from above the picture on its cable in 2.5 s, sits on the roof, then rises with the wreck (1.8 t² + 0.6 t metres,
turning slowly) out of the picture. From the wreck until it is gone two marshals (`fig_marshal`, `flag_yellow`) stand
at the shoulder on its side, one beside it and one 30 m before it, waving yellow flags. The race says "Graves & Sons
holen X ab" in the feed. Cars on the track: in `--simall --difficulty 2` the computer drivers stuck 36 times instead
of 48, walls 365 instead of 394, 31.8 m/s instead of 31.4 (45 tracks). `--shot ... --tow SECONDS` wrecks the car
nearest to the view and shows the hook that far in.

## The crowd's voices

`Renderer::standCount/standAt/standReach` and `joy` tell the race where the stands are. `App::crowdSound`: the roar
of the nearest stand (`LoopE::CROWD`: noise through the vowels' formants, single shouts and finger whistles in it,
10 s stereo), by its distance from the camera, louder while the stands cheer after a finish; a cheer
(`SfxE::CHEER`) when a car faster than 58 km/h passes within 16 m of a stand near the camera (each stand at most every
7 s); a gasp (`SfxE::GASP`, many voices' "oooh") at a crash harder than 14 or a wreck within 40 m of a stand (at most
every 2 s); applause (`SfxE::APPLAUSE`) at the player's finish where there are stands. All synthesised (Audio.cpp:
`crowdShout`, `fingerWhistle`, `crowdRoar`, `claps`).

## The tabloid's photo

On the career's results screen, 1.4 s in (the confetti in the air; at the latest when the screen is left),
`App::takePhoto` copies the podium (3:2 round its middle), turns it into newsprint (grey, harder, a little grain, the paper's tint) and keeps it for the day. The tabloid's front
page shows it instead of an archive picture when its top story is that race's (a win, a podium, a showdown, a record,
a spree, a clean win, a loss, a rival's death or a feud's end).

## The benchmark and the automatic miniature look

The miniature look's setting has three values (`Settings::m_miniature`): off, on, automatic (the default). Automatic
watches the frame rate in a race (`App::watchFrameRate`, from 6 s in, one player): in windows of five seconds, when
in two in a row more than a quarter of the frames came later than 1.3 frames of the target (the frame limit, 60 when
unlimited), the look goes off for good (`Settings::m_lookDropped`, until the option is changed) and the feed says so.
The benchmark (picture tab, `ScreenE::BENCH`): `est_finale` (storm, rain, lightning, stands) with six computer
drivers, the frame limit lifted; 2 s to settle and 8 s measured with the look, the same without. The look stays when
the average holds 97 % of the target and the slowest 5 % of the frames 80 % (a hitch or two must not decide); else it goes (automatic, dropped), and
when even without it the frame rate does not hold the graphics go one step down.

Frame times on the Steam Deck (`--deckcheck`, 24.12.2026, hidden, five tracks, average): fast 2.4-3.0 ms, balanced
3.3-4.5, fine 4.3-6.3, ultra 7.4-11.0; before the shadows of the lamps and the faster ground, walls and lamps it was
3.7-4.8 (fast) and 5.9-8.1 (balanced). So the Deck starts in "fine": the work of the old "fast" at full resolution. The game's own benchmark there (1600 x 900,
fine, no vertical sync): 128 frames a second with the miniature look, the slowest 5 % at 113; before, 67 and 62.

With the new cars, roadside, figures and spectators (25.12.2026, balanced, average): 3.4-4.7 ms; the version before them,
measured in turn with it, 3.5-5.9 on the same six tracks. At first the new models took 8-10 ms. What brought them back:

- **Only what is seen** (`Sight`, `Gpu.h`): each pass knows the four sides of its picture, the sun's shadow pass also the
  camera's, with every box stretched along the light down to the ground (whatever cannot throw a shadow into the picture is
  left out). The scene lies in chunks of 32 m with the box round their real vertices (big props cut up like the walls),
  and `drawMesh` tests every other mesh by its ball. The picture stays the same, point by point.
- **Never write into a buffer the card still draws from** (`streamBuffer`): the spectators filled one buffer again for each
  of eleven bodies, and the card finished everything before each draw; that alone was 4.5 ms. Now all instances of a pass
  go up once into fresh storage, and each mesh draws its share. The passers-by's skinned vertices the same way.
- A spectator's shadow follows one bone a vertex instead of four.

**Single pictures that hang** (25.12.2026). The average said nothing about them: on the Deck two to four pictures of every race
took 100-270 ms. `--deckcheck` now also lists the five longest ones with what happened in them. Afterwards the longest of 1500
pictures took 17.0 ms on five tracks at 60 a second. What it was:

- Mesa builds a *vertex* shader anew for every new value of a uniform that ends a loop: the plants' shader (all its light is
  summed at the corners) for each new number of lamps, headlights and shock waves. `COUNTED( n )` (Render.cpp, `VertexHead`)
  makes the number look like something else in the vertex shaders. New loops there over a uniform need it too.
- What is made at first sight is made while the track loads (the end of `Renderer::setTrack`, `m_fieldBuilt`): the
  passers-by's bodies, the plants' shader, the models of all cars of the field.

## Seeing the road, and getting back on it

The user (13.11.2026): "Die Kurvensteuerung ist immer noch unterirdisch." One reason was that the bends came into
view too late, another that a pad's stick steers mirrored when the car drives down the screen.

**The race camera** (`App::raceCamera`): north up and never turning (turning makes people sick), its height
(58 + 0.55 x speed) x the "Kamerahöhe" option as before. It leads the car the way it goes: the lead follows the
velocity, damped (0.6 s, so a spin or a crash glides), whole from 54 km/h and less while crawling, a share of the
height: 0.18 up the screen, 0.465 down, 0.35 across. Up and down differ because the picture is tilted
(`Renderer::render`: the eye 0.36 of the height behind the focus, the target 0.06 ahead): from the focus it sees 0.65
of the height up the screen and 0.36 down. The car itself is followed without lag (the old camera trailed it by a
quarter of its speed); a jump (back on the track) glides. Metres from the car to the picture's edge the way it drives,
before → after (`tools/camera_view.py`: the camera's geometry, fovy 45, settled on a straight; 16:9 and 16:10
differ only across):

| speed | up | down | across 16:9 | across 16:10 |
|---|---|---|---|---|
| 54 km/h | 47 → 55 | 27 → 54 | 56 → 75 | 51 → 70 |
| 108 km/h | 56 → 62 | 34 → 61 | 66 → 84 | 60 → 78 |
| 180 km/h | 69 → 71 | 44 → 70 | 80 → 97 | 74 → 90 |

Driving down the screen the car sits 14 % below the top edge (up: 77 %, across: 25-28 % from the side it comes from).
So the messages in the middle of the display (the pace notes, the rivals' shouts) move to the bottom while the car is
high on the screen (above 36 % of the height, back above 50 %; they fade over) and never cover it.

**Pace notes** (`App::findBends`, `App::paceNotes`; the option "Kurvenpfeile", on by default; not in arenas): a panel
at the top of the display (under the job's or the test drive's panel), not boards in the world: it reads the same on
every ground, at night and in fog, and boards would first have to come into view, which was the trouble. The bends
are found once per race: where the centre line (its curvature smoothed over 14 m) bends one way with a radius under
250 m (a short straight between two arcs the same way belongs to the bend), its turn (the summed curvature) and the
racing line's tightest radius in it and 12 m around. Kinks (under 15 degrees and wider than 40 m) are left out, and so
are bends the player's car takes flat out (sqrt(18 x grip x radius) at least 97 % of its top speed). Shown: the next
bend within 140 m or 4.5 s, and the one after it when it begins less than 60 m after the first ends ("into"); each as
an arrow of its shape seen from above, north up like the picture (a stem the way in, an arc through its real turn, so
a hairpin is a U), the distance in 10 m steps, and its grade in colour and one to four marks: 1 a radius of 75 m and
more (Good), 2 40-75 m (Gold), 3 22-40 m (orange), 4 tighter (Warn; the colour-vision palettes change Good and Warn).
The HUD size option scales it.

**The stick points the way** (`Input::aimSteer`; the option "Lenkung: Stick dreht / Stick zeigt Richtung", the
default turns): with a pad the left stick's direction on the screen is where the nose should point. A controller on
the angle between the heading and that direction steers (gain 3.6 per radian, so full lock from about 16 degrees off,
damped by the car's own turn, 0.32 s), and the nose comes round without swinging past: `GravePrix --aim [--car NAME]
[--level N]` turns the stick by 30 to 180 degrees at 6 to 35 m/s with the throttle held and prints the seconds to
settle within 5 degrees, the swing past and the steering's changes of side (all 21 cars at level 4: no swing; 90
degrees at 15 m/s in 1.0-1.3 s, as quick as full lock). A round dead zone (0.3); a stick held straight back keeps
turning the way it began; backing up (the brake at a standstill) the steering is mirrored, so the nose still comes
round to the stick. Throttle and brake stay on the triggers; the keys, the cross and the computer drivers are not
touched. `App::raceStep` hands `Input::car` the player's car when the option is on.

**Back on the track** (`World::resetCar`; the action "Zurück auf die Strecke": Backspace or T, the pad's Select/View):
the car goes onto the racing line 8 m behind where it is along the lap (further back or beside the line when a car, a
wreck, an obstacle, a rock, a barrel or something dropped stands there; never onto a level crossing or a drawbridge),
facing the way of travel, standing. The price: the standstill and the metres back (the lap's distance goes back with
it, so nothing is gained), and the next reset waits 5 s (`World::ResetWait`); not in the countdown, not wrecked or
finished. For 2.5 s (`World::ResetGhost`, `Car::m_ghostUntil`) it passes through the other cars (`World::collide`
skips it) and blinks (`Renderer::drawCar`). In an arena it goes to the spot farthest from the others.
`GravePrix --resets` puts the first of six computer drivers back every 6 s on every track, both ways (2244 resets:
all inside the walls with room, facing along the track, at most 62 m back). When the player has stood still for 2.5 s
trying to drive, or driven the wrong way for 2 s, the display names the key. A pause ends with the presses it saw
forgotten (Backspace leaves the pause menu). App test words: `drive` (a computer driver takes the player's wheel at
the race's pace, for pictures in the middle of a race), `reset`.

## Ghosts and stickers

On the cemetery's tracks and at the final the last two rivals to die race along as ghosts (`App::spirits`): along
the racing line at what its bends allow, pale green, a mist behind them, harmless; near the player they say their
old lines or their last words again. A signed sponsor's name goes on the player's roof (on the bonnet when a coffin
or a rocket pod takes the roof): `Renderer::setSticker`, a texture drawn once from the interface font.

## Ricky about the player

Besides the start, the lead, the last lap and the end Ricky comments on the player's own deeds (`announcer_voice`):
`player_record` (the race's fastest lap), `player_close` (a win by less than 15 m), `player_comeback` (a win from
last place), `player_clean`, `player_spree` (the third wreck of a race), `player_revenge` (a feud settled),
`player_wreck` (now and then), the jobs (`job_*`), the ghosts (`ghost`) and the test drive; five takes of his most
frequent lines.

## Life on the stands, wind

The wind moves things in the vertex shaders (the lit one and the shadow's: `AnimGlsl` in Render.cpp), never on the CPU.
The Forge marks the vertices in their texture coordinates (`MarkE` in Forge.h): uv.x = the kind + a share, uv.y = a
length, uv2 = the anchor on the ground (x, z) the vertex belongs to (a tree, a flag's pole). The marks ride into the
baked prop chunks (`MeshBuilder::append` moves the anchors with the prop and scales the lengths); `Chunk::m_anim` turns
the shader's `anim` on for chunks that carry marks (a mesh without texture coordinates reads garbage there, so it stays
off for everything else). Models without marks keep no texture coordinates.

- **The people** on the stands and in the groups by the road: see "The crowd" below.
- **Night**: camera flashes from the stands (`Renderer::crowdLife`: a few sprites a second per stand at random fans'
  heads, sixteen a second while a fast car passes).
- **The finish**: when the winner or the player crosses the line, confetti cannons on both sides of it and eight
  fireworks from behind them (`Renderer::celebrate`; confetti lies where it lands).
- **Banners** (`part banner`): `Renderer::buildBanners` prints the sponsor's name, Graves & Sons' slogan
  (`setSlogan`), the track's name and its saying into a texture of four rows; they are drawn unlit, fading into the fog, the text turned so it reads from
  the camera's side.
- **Wind**: `model <name> sway=0..1` bends the whole model, the top most (how pliant: reeds 1, cypresses 0.35, dead
  trees 0.15), and parts with `group=sway` (`sway=` on the part) alone; `group=flag` cloth flutters about its pole
  (`pole=x,z`, the model's middle by default; `flutter=0..1`). The strength by the venue's weather: fog 0.12, clear
  0.3, snow 0.5, rain and dust 0.65 (+0.15 on the pass), the estate's storm 1; rain that comes during a race adds to
  it. It blows the way the rain falls. There are no indoor scenes or tunnels to calm it.
- **The podium** (`Renderer::podium`, the results screen below the table): the first three cars on Graves & Sons'
  coffins stacked three, two and one high (the top ones gilded, silvered, bronzed), a derby's runners-up as smoking
  wrecks, the `podium_crowd` cheering behind, Mortimer Graves (`fig_graves`) beside the winner, Ricky Rattle
  (`fig_ricky`) at the microphone, confetti and fireworks; its own renderer (`App::m_podium`, 1280 x 256). Not after
  the test drive or a time trial.

The grandstand (`data/models/props_common.txt`): seven steps with benches and a crowd row each (about 290 people), a
canopy over the two back rows carrying the banner, four flags.

### The crowd

Everybody on the stands, on the podium's steps and in the `crowd_*` groups by the road is a body of their own
(`Crowd.h`), drawn with GPU instancing; the technique is that of our winter sports game Cold Gold. A model's `part crowd`
only says where somebody sits or stands and what they are like (`CrowdSeatSpot`): `Crowd::add` seats them when the
track's props are baked and dresses them by their own seed, so every place has other people.

- **Bodies**: eleven looks (`tools/make_people_mpfb.py`, names `crowd_*`, plus the shipped `suit` and `widow` for the
  mourners): T-shirt, sweater, checked shirt, leather jacket, overalls; women in T-shirts, shorts, a sweater, a jacket.
  Each about 2,600 triangles near (taller than 190 pixels), 900 from 62 pixels on and 320 beyond and in the shadows
  (`Simplify.cpp`, quadric edge collapse over the same vertices). The vertices know what they are (`CrowdRoleE`: shirt,
  trousers, hair, skin, own colour), the instance brings the colours, a girth and the shirt's pattern: plain, chest band,
  sleeves, yoke, racing stripes, chequers, hoops, a driver's number, checks, an open jacket (`CrowdFsBody`).
- **Never** put a number of angular bars into a disc on a shirt or a flag: two of them look like a swastika from afar.
  The numbers are the game's font, without a disc.
- **Clips**: 24 of them (`CrowdClip`) as bone matrices in a texture, 72 texels x 740 rows a body at 12 frames a second,
  the shader blends between the rows and between two clips. Sitting, standing, talking and phoning come from the CC0
  library, the arms (clapping, cheering, filming, pointing, flags, banners, mourning) are set by IK when they are baked:
  `GravePrix --bake-crowd assets/models/people3d/crowd.bin LOOKS_DIR --lib LIBRARY_DIR` (`CrowdBake.cpp`; the looks and
  the whole libraries are not in the repository).
- **Things**: caps (some back to front), sun hats, beanies, ear defenders, sunglasses, scarves, phones, cameras,
  binoculars, cups, flags, banners, foam fingers, umbrellas, top hats and veils: meshes of their own (`buildThing`) on
  four more bones (the crown, the fist along the forearm, the fist upright, the neck). A hat presses the hair flat.
- **What they do** (`Crowd::update`): sit, chat, lean on their knees; a fast car within some thirty metres and the eager
  ones are up first, clapping, cheering, filming, waving flags; after a finish and on the podium everybody
  (`Renderer::m_joy`, fading over eight seconds). Every half a minute or so a wave (la ola) runs along a stand at 11 m/s,
  each on its own clock. Mourners stay as they are. A group by the road steps back when a car comes close
  (`Crowd::setGroup`).
- **Cost**: people outside the picture are left out one by one, a stand is some thirty draw calls whatever its size.

## Turning props and the ground

A model's parts with `group=spin` turn while the race runs (Ferris wheel, carousel, radar dish): the first of them
names `spin=<degrees a second> spin_axis=x|y|z spin_at=x,y,z`. The land beside the track gets a detail layer by
venue in the surface shader (`landStyle`): tyre tracks and specks everywhere; oil pools with a sheen (junkyard),
cracked hardpan (desert), gravel paths (cemetery, estate, whose lawn is also mown in stripes), concrete slabs with
stains and yellow lines (docks, refinery), drifts (pass), black water (swamp), pavement tiles and manholes (downtown),
sawdust paths and confetti (fairground), craters (proving ground).

## Paint, glass, wet roads, panels

The lit shader reflects a sky made of the venue's colours and the picture before (`reflMap`, the first bloom step,
unit 12): paint a little, glass more, by the angle; at night the lamps stand in it as soft bars. The surface shader
mirrors the same picture on wet ground with twelve jittered taps stretched away from the camera, sharper in the
puddles. `paintMap` (unit 13) is what is painted or worn on the road: the rubbered line, the start grid, repairs,
advertisements (they keep clear of the start and the ramps, no centre dashes in them), and the ground of side ways.

Cars lose six panels (`PanelCount`, `PanelOff` the armour at which each goes, `World::losePanel` picks the one nearest to
the hit). The shader cuts the panel out of the body by the car's own boxes (`Renderer::panelBoxes`, from
`assets/cars/<model>.panels`), the engine, the cabin and the load show, and the piece lies on the road as debris. A
vehicle without that file uses shares of its size, and the body once more a little smaller and black shows the inside.
`--shot ... --panels BITS` takes them off from the start (1 front, 2 rear bumper, 4 bonnet, 8 and 16 doors, 32 boot),
`--car` takes a list for the whole field.

## What the headlights throw (`Renderer::lampShadows`)

One depth picture (`m_lampMap`, unit 9) in tiles: up to eight spots (headlights nearest to the view first, the
helicopter's searchlight) and the four sides of the strongest fire. Tile size and count go by the quality: 2 x 1 of
512 at 0, 2 x 2 of 768 at 1, 4 x 3 of 1024 at 2, 4 x 3 of 1536 at 3 (*Ultra*, which also draws the picture 1.5 times as
large). Fires throw shadows from quality 2. A car never stands in its own lamps' way.

## Fire (`Fire.cpp`, `RenderFire.cpp`)

Fire and smoke are pictures out of a book of 8 x 8 pages the graphics card draws once at the start (`makeFireBook`):
32 pages of a ball that swells, tears open and cools to soot, 16 of a tongue of flame, 16 of a billow. Each page
holds how dense it is, how hot, and which way its bulges face, so the shader lights smoke by the sun and its shadow,
every lamp, the spilled light and the headlights, and colours fire by its heat, from white over yellow to a dark
ember. A picture's share of heat falls with its age: one sheet begins as fire and ends as smoke. Where a sheet meets
the ground it fades; cars part the smoke in front of them and draw it in behind (`Stirrer` in `Renderer::update`).

An explosion is a handful of such balls thrown apart, a ring of dust along the ground, burning pieces that trail
flames, bounce and burn down where they lie (`Brand`, `Blaze`; only seen, they hurt nobody), and a column of smoke.
`--trackshot TRACK --blast SECONDS R` draws one that began that long before the picture beside the leader.

## Relief (`GroundArt.cpp`)

What the ground is made of up close comes from a stack of nine pictures of eight metres (`ReliefE`: tar with its
stones, cracks, setts, gravel, sand, turf, mud, snow, concrete), drawn once at the start: which way the surface leans,
how high it is, and a mark of the layer's own. The surface shader reads the one of its kind twice, turned and at
another size, so nothing repeats, and lets sun, lamps and headlights graze over it. On top of it a venue's road is
worn (`wear` in `data/venues.txt`):

```
  wear 0.6 drift=0.25 kerb=stone covers=0.6 gullies=1 seals=0.6
```

0 a new road .. 1 falling apart (cracks, broken edges, holes), `drift` how much of the shoulder lies on the road's
edge, `kerb` none, stone or strips (red and white, in the bends), `covers` manholes, `gullies` drains by the kerb,
`seals` cracks closed with tar. Only looks: the tyres know nothing of it.

## Spilled light (`Renderer::bakeSpill`)

What glows colours what is near it: windows, signs, candles, lava, lamps. When a track is set up, the glowing faces of
all its props are gathered (`gatherGlow`), put into a map over the track as seen from above, and spread by a wide
bell. The map has two halves: the lower one for the ground and what stands on it, the upper one for roofs and high
walls. `spillAt` in the shared lighting reads it, so roads, walls, cars, people, plants and smoke all take it. One read
a pixel while racing.

## Rooms behind the windows (`part window`)

A window is a single pane (`part window w= h= [shop=1] [number=]`, facing -z); the lit shader sends the eye's ray on
through it into a box with a floor, walls, a lamp, a rug, a table, shelves in a shop, and now and then somebody walking
up and down or a television's flicker. Which room it is, whether it is lit and in what colour follows from the window's
number; copies of a house get other numbers (`MeshBuilder::append`). The Forge works out the same (`windowLit`), so the
light spilled on the street fits. The pane's code rides in the vertex colour's alpha (`GlowE`), its place on the pane in
red and green. `mat=chase` are running bulbs, `mat=neon` a tube that flickers. The houses of the inner city are written
by `tools/props_city.py`; as the race looks down on them, most of the work went into their roofs.

## Smooth edges (`SmoothTarget`, Gpu.h)

The scene is drawn into a target with four samples a pixel (two at quality 0, and at 3, which also draws the picture 1.5
times as large and shrinks it) and averaged into `m_hdr` before the bloom;
the scene's depth is never read afterwards, so nothing else had to change. A software renderer draws one sample. What the
samples cannot help is softened by the size of a pixel on the ground: cracks (`soft` in the surface shader) get paler and
wider instead of breaking into specks, blades of grass (`pixel` in Growth.cpp) are never thinner than a pixel and that much
paler. `work/ten/flick.sh` and `flick.py` measured it: the same place, the camera 2 cm further each time, the pictures laid
over each other, what is left over (quality 1, of 255): grass 6.8 before and 2.9 after, cracks 4.4 and 2.0.

On the Deck (quality 1) the four samples cost 1.1-1.8 ms, two 0.5-0.9 ms, but the grass flickers a third more with two. All
of 1.2.0's looks together: swamp 4.7 to 8.8 ms, the Final 4.5 to 7.5, downtown 4.2 to 6.5, fairground 5.0 to 8.1, of 16.7.

## What grows (`Growth.cpp`)

Grass, flowers, reeds, ferns and dry scrub stand beside the road, some tens of thousands of tufts on a track:

```
  growth grass density=1.70 height=0.58 color=#25361c tip=#5f7f43     # plants a square metre, metres, root and tip
  growth flowers density=0.10 height=0.60 color=#25361c tip=#5f7f43 bloom=#d8d4e8
```

They are scattered when the track is set up, off the drivable ground (thin on the outer strip of the shoulder), in
patches of nine metres; every picture the patches in view go to the graphics card in one draw call a kind. The vertex
shader does the rest: the same patterns the ground is painted with say where nothing grows (paths, oil, water,
concrete), gusts run over them, cars push them aside and drag them along in their draught, blasts flatten them for a
moment, and what the tyres' map (`m_ruts`) says was run over stays down. They are lit at their corners. How many: 45,
75, 100, 125 % by the quality.

## Water (`WaterGlsl`)

One piece of shader code for the berths, pools and fountains of the models (`mat=water`), the swamp's pools and the
flooded pieces of road (`patch water`): two nets of waves that run through one another, the sky with its clouds broken
in them, the last picture's lights drawn out into streaks, rings of rain, foam where the contact map says something
stands in the water. Over the road it is shallow, and the cars nearest to the view throw up a bow wave
(`Renderer::wakes`). A model's water is open like a harbour or still like a pool by how blue it is.

Parts with `group=float` (`rock=0..1 pole=x,z`) roll, pitch and ride up and down about their place: boats, buoys,
barrels. `tools/props_water.py` writes the harbour basin; it comes as the scene `docks_basin`. `Track::ponds` knows where
the props' water lies, so neither litter nor plants land in it.

## Weight (`App::pace`, `Renderer::gatherWarp`)

Up to eight places bend the finished picture: rings running out from explosions, heat over fires and nitro. The game
stops for five to ten hundredths of a second on a hard hit of the player's and runs slowly for about a second after a
kill. `src/Blend.cpp` draws the cars between two steps of the race, so slow motion and fast screens stay smooth. The
option "Impact" has off, picture only and on; two players share one time, so there it is the picture only.

## The ground's memory (`World::m_ruts`, `Renderer::digRuts`)

The race keeps a grid of ten lanes per track sample: each car presses its lane down, and on loose ground a firm lane
grips up to 12 % more (`RutGrip`) and slows up to 30 % less. The computer drivers' corner plans know the grid. The
picture has its own map (unit 8, a tenth of a metre a point) into which wheels, skids and explosions are stamped; the
surface shader turns it into furrows with lit edges.

## Tracks that break (`src/Setpieces.cpp`)

`Kinds` has one thing per venue. It topples (tower, statue, tree, flare), drops from a crane, or rolls across the road
(tyre, snowball, doughnut, Ferris wheel). `Track::findPiece` looks for a straight stretch away from the start, ramps,
side ways and crossings where at least one lane stays free (`PieceSpot::m_free`). `World::pieces` runs it once a race,
in the second lap at the earliest, timed so that the player sees it come: 2.2 s of warning, the fall, then blocks that
stay (`Rock` with `m_piece`) and what runs over the road (`World::spilled`: mud, water, oil, snow). The computer
drivers take `m_free`. `piece 0` in a track's file leaves it out, `--without pieces` in the simulations. Not in time
trials, derbies and lessons. A picture of it: `--shot TRACK out.png --time 12 --piece 8`.

## A wheel off (`Car::m_wheelOff`)

Below 35 % of its armour (`WheelAt`) a single blow of more than 7 % from an explosion, a crash or a wall costs the car
the wheel nearest to it; guns never do. What is left: 84 % of the grip, 90 % of the top speed and a pull of 0.085 rad/s
towards that side. A wrench or a full repair puts a new one on. `--without wheels` in the simulations, `--wheel CORNER`
for a picture.

## Rolling over (`src/Tumble.cpp`)

`World::tumble( car, push, up, by )` throws a car over its side (`Car::m_tip` 1) or, hit hard from the front or the rear,
over its nose or tail (2). How it ends is settled at once: a car still racing turns whole turns and lands on its wheels
(`StyleE::ROLLED`, 150 points), a wreck turns a half or a quarter more by chance and lies there. The hops (each 0.46 of the
one before) only decide when it touches the ground (`EvE::TUMBLE`: 0 begins, 1 touches, 2 ends), each touch costing speed
and a little armour. Nobody steers or shoots meanwhile, and no car does it twice within nine seconds. **Causes**: an
explosion close by (`TipBlast`, 17 %), a ram into the side above 15 m/s (`TipRam`, 65 %), a landing across at more than
16 m/s (`TripSpeed`, `TripAcross`), trains, falling set pieces, and a wreck at speed. Champions' monsters and the money
truck never do. Measured with `--simall`: about four a race and one wreck in two, the pace and the number of wrecks as
without (`--without tumble`). The renderer lifts the car so that its lowest corner touches the ground and shows `_belly`
(data/models/gear.txt) at the height of the car's own floor. `--trackshot ... --tip SECONDS [1 wreck, 2 over its nose, 3 on
its roof, 4 on its side]` shows it.

## Procession, three against three (`src/Cortege.cpp`)

`ModeE::CORTEGE`: `processionField()` splits an ordinary field of six into two sides (`CarSetup::m_team`, 1 Graves & Sons
with the player, 2 Prunk & Pomp) so that both weigh about the same, and puts `processionHearse()` in front. The side
`World::m_guard` guards the hearse (`World::m_truck`), the other stops it, for `processionLaps()` laps (some two
kilometres). A half ends when the hearse arrives or is wrecked; after a break of 4.5 s `secondHalf()` swaps the sides and
puts everybody on the grid again within the same World. The hearse that gets further wins (`m_share`), if both arrive the
one with more armour left (`m_left`); in the second half it is over as soon as the first one's mark is passed. There is no
clock. Wrecks are lifted off after a second and dropped behind the hearse again (`comeBack()`), whole, with the gear they
had left. Weapons, mines and rams do nothing to one's own side (`World::mates`).

The guards keep 9, 20 and 31 m behind the hearse and steer into the way of the nearest attacker, the attackers 8 to 18 m,
on its lane. Its armour is `World::s_hearse` (0.36) times the mean of the field, so it holds as long in every league.
Measured over 72 tracks and four fields: it gets some 85 % of the way, arrives in six halves of ten, a race takes a good
two minutes (`--simall --mode cortege [--level SHARE]`). In the career one offer in nine is a procession; a side shares its
places (1-3 or 4-6), prizes and points, wrecks bring half the bounty and nobody dies.

## Race of the day (`src/Daily.cpp`)

`dailyRace( YYYYMMDD )` turns the date into a place, a track (every third day one from the dice), a direction, a car, five
rivals and one of eleven house rules (`TwistE`), so everybody gets the same without a net. The rules come round within
eleven days and never twice in a row; a rule looks for a place it suits (rain where it is dry, half the gravity where
there are ramps). What a rule changes for all cars stands in `World::m_rules` (`HouseRules`: grip, fall, damage, bumps,
nitro, unarmed), the rest in the grid (`dailyField`) and the track's weather (`dailyWeather`).

`records.txt` keeps today's best eight (`Records::addDay`) and the best of every older day, with place and difficulty; a
slowed-down game does not count. The ghost is the whole last attempt that reached the finish, not a best lap
(`ghosts/day.txt`: per step the place, the heading and the way covered); `ghostGap()` compares when both were at the same
point. `--daily YYYYMMDD [--days N]` drives the coming days with a computer at the wheel and says what each one is.

## Upgrades on the car (`src/Kits.cpp`)

`kitLook()` turns a `CarSetup` into three stages each for engine, tyres and armour (levels 1-2, 3-4, 5-6; plating counts
as a stage of armour) and the ram plate. `kitModel()` writes the parts as model lines and lets the Forge build them. Where
they go is measured: `Probe` sends rays against the car's own body from above, the side, front and rear, so a plate lies
on the door whichever of the cars it is; scoops only go where the bonnet is flat beside the gun, all others get stacks.
Six groups (`KitE`) go with the panel they sit on (`kitPanel`, `Car::m_panels`). `kitWheel` widens the wheels outwards by
7.5 % a level; the physics knows nothing of it. `Renderer::drawKit` keeps the meshes by car, stage and paint. The garage
passes the player's setup to `Renderer::showroom`, and on the tuning page the setup with the next level.
`--showroom CAR FILE --kit ENGINE,TYRES,ARMOUR[,RAM]` and `--kit` with `--trackshot` show any level.

## The underground, the lake, the airport (`src/Places.cpp`, `src/RenderPlaces.cpp`)

Each of the three has something no other place has. Their tracks are written by `work/tracks/venues3.py`, which solves
the two `#free` straights of each path so that it closes.

- **Underground** (`indoor 1` in venues.txt: no weather, no birds, no passing day). A *blackout* mover (every track
  there gets one, 34 s apart): after 1.2 s of flicker the lamps are out for 9 s and only headlights and burning wrecks
  give light (`World::lightsOut`, 0..1). Trains cross as anywhere, with their own headlights.
- **Lake**. `Track::findIce` picks thin places from the track's name (the same ones every race), near the line but
  never in a tight bend, never on swept ice, always with one side of the road that carries. Every car wears them down by
  its weight (`Ice::m_load`: cracks at 0.3 and 0.7, broken at 1; explosions count too); a hole stays open. A car in it
  sinks for 1.5 s (`Car::m_dunk`), loses 9 % and is set back on the road. The drivers go round (`World::holeLane`).
- **Airport**. A *plane* taxis across and back, warned by a bell and lamps for 5 s: its wheels and engines are solid, its
  belly is high enough to drive under (`StyleE::UNDER`), its jets push whatever is behind it. A *blast* mover is an engine
  on a test stand beside the road that spools up for 2 s and blows across it for 4 s.

`track` lines: `plane at=.. period=.. offset=.. reach=..`, `blast at=.. side=left|right period=.. offset=..`,
`blackout period=.. offset=.. len=..`. The picture tool looks at one with `--spot plane|blast|train|ice`.

## Walls to drive through (`src/Breaks.cpp`)

`Track::findBreaks` places them by itself, from the track's name (the same ones every race; none in lessons, arenas and
against the clock):

- three side ways in four are **shut** by a gate at each mouth, and where they run straight a **building** stands over
  them (a shed, a barn, a greenhouse, a tent, a crypt) whose roof hides what is inside until somebody drives in;
- on about half the tracks a **hoarding** stands right across the road, once.

Everything is a row of panels 2.6 m wide (`BreakSpot`, models `brk_*`, what is left `brk_*_rest`, the pieces `chk_*`,
written by `work/props/v_breaks.py`). A car fast enough bursts the panels it meets and no others, so the hole is as wide
as the car and stays. What it takes (at 1200 kg; heavier is easier), and costs:

| | speed | speed lost | damage at 25 m/s |
|---|---|---|---|
| canvas | 1.5 m/s | 1.5 % | - |
| glass, hedge | 3 | 3-5 % | 1.5, 0 |
| boards | 5 | 4.5 % | 1 |
| tin, wire | 8 | 8 % | 3 |
| ice | 9 | 10 % | 4 |
| bricks | 12 | 15 % | 7 (a ram takes two thirds of all damage off) |

**The family crypt** (cemetery, half of its buildings; a track asks for it with `house crypt`: Vault with a View) is stone
all round with a double door of rotten oak in the middle, in front and behind: who aims well pays for wood, who does not
for bricks. Inside stand four stone coffins and two candlesticks along the walls and, between the doors, a coffin on a
trolley (`LooseSpot` kind 5): the car sends it off through the back door (`World::rollThrough` lets whatever runs on
wheels burst a panel), its owner sitting up in it. When the roof goes, bats fly out (a `Flock` of its own) and a green
glow rises. Its models, pieces and words come from `tools/props_crypt.py` (`data/models/crypt.txt`); the applause for
opening it is the `smash` line of `brk_roof_crypt`.

Slower cars are held, but every push counts; so do bullets (not through canvas) and explosions. The first through a gate
earns `StyleE::THROUGH`. Drivers leave a shut side way alone unless they are heavy and hot-headed (`World::cutShut`);
once it is open they use it as before. The map shows a shut way dashed. The picture tool: `--spot break|roof|across
--bust SECONDS` (prints the car's speed on its way through; use `--time 7` or more, before that the race has not begun).

## Monsters in stages (`Boss.cpp`, `data/cars/bosses.txt`)

A champion's monster in the showdown (and Graves in the final) fights in three stages (`CarSetup::m_boss`,
`Car::m_stage`, `StageDef`). When its armour falls to a stage's `until`, `World::bossFalls` changes its model, gun, mass,
length and habits, throws off what carried the old stage (`shed`: debris; `burst`: `World::m_lost` slides, burns 1.8 s
and blows up), and leaves a crate of ammunition and a wrench behind it. One hit never takes two stages, and for 1.3 s
after a fall hits count a quarter.

| Monster | 1 | 2 | 3 |
|---|---|---|---|
| crusher | a press in front (15 % gets through), rams | throws cubes of scrap | light, leaks oil |
| jackknife | scythes on the hubs | throws tyres | harpoon and nitro |
| inferno | flame nozzle | leaks burning fuel | only the tractor, rockets |
| sictransit | champagne bottles | a bodyguard in the roof | half a limousine, spikes |
| triage | a turret | mends itself, stretchers | siren, ram, nitro |
| undertaker | cannon and coffins | rockets | burns, a trail of fire |

It hunts: `near` is where it likes to be (metres ahead of the player), `pass` where by turns, and `Car::m_hunt` makes it
quicker (up to `chase`, more only out of sight) or slower to stay there; in the last half lap it only wants to win.
Its engine, top speed and tyres are matched to the player's car (`bossMatch`), so a duel is one in any car. When it is
wrecked the lap the player is on becomes the last.

Measured with `--careersim --duels` (18 duels each, normal difficulty; `--fight` drives like somebody who wants to shoot
it): before, the champion lost 0-17 % of its armour and the player won 91-100 %. Now a driver who only races wins 37-83 %
and one who fights 88-100 %, in 60-100 % of the duels its last stage is reached (Petra's tanker 40 %). Pictures:
`--shot ... --boss CAR --stage N [--fall SECONDS]`. The models come from `tools/cars3d/bosses.py [PREFIX]`: it writes
`specs/bosses.json` and `data/models/bosses.txt` (never edit those) and builds the GLBs. Their bodies have the player cars'
finer work (lamps behind covers, grilles, shut lines, a cabin behind the panes) with `"whole": true` in `detail`: nothing
comes off them but their stages, so they need no bays and no `.panels`.

## Two in one car (`World::gunner`, `Input::gunner`)

`CarSetup::m_gunner` puts somebody at a gun on the roof that turns by itself (`Car::m_turret`): 1 the second person, 2 a
hired one who shoots alone (`m_gunnerSkill`). For the second person `CarInput::m_aim` is a way on the ground, from the
second pad's sticks or from the mouse; within 0.12 rad of a car the gun does the sums (lead and all), from 0.2 rad on it
does nothing. Fire, rear and front gear are theirs alone, the front gear flies where the gun points; the driver keeps
wheel, pedals, nitro and horn. With one pad the driver has pad and keys and the gunner the mouse. Not in time trials.

Careers of 30 days (seeds 3 5 7 9, normal): without a gunner league 2.25 on average, with a hired one of skill 0.35 2.5,
with 0.9 league 1.25 (`--careersim --gunner SKILL`).

## Dirt (`Renderer::Grime`)

Only for the eye. Each car carries dirt of one colour (0..1; the newest lies on top) and scratches at its four sides.
Loose ground adds its colour with the speed and the slide, an explosion soot, water and rain take it off again. In the
paint's shader (`grime`, `scars`) it is a film plus caked splashes from warped noise in the car's own frame, thick on the
sills and behind; it takes the shine away. The dents (`dent`) use the same smooth noise and bend the mirror.

## Liveries (`Livery.cpp`)

`Paint` carries more than three colours: a pattern, a number, an emblem, a coat (gloss, metallic, matt, chrome) and the
tally of wrecks. `Renderer::livery` draws a car's cell (512 x 512 of one texture: the top seen from above, then the two
flanks, each readable from outside) in metres, only when something on it changed; a wreck adds a stroke at once. The
paint's shader (`decalMap`, unit 6) lays it over the panels whose colour's alpha is 1 (`Forge::glbMesh` marks the painted
ones), from above or from the side by the model's own normal; dents, scratches and dirt come on top. The number sits on
the roof, or behind it when the sponsor, a coffin or a gunner is there. Rivals: `livery PATTERN EMBLEM NUMBER coat= mark=`
in data/rivals.txt; the emblems come from `tools/make_emblems.py`. The champions' monsters keep their own paint.

## The track builder (`Builder.cpp`, `AppBuilder.cpp`)

An `OwnTrack` is a handful of corners on an 8 m grid, the place, laps, width, dangers, weather, ramps, side way and a
throw of the dice for the dressing. `roadOf` rounds each corner as wide as its two sides allow (a side's length is shared
between its corners, what one does not need the other gets) and puts the start into the longest straight; the result is
an ordinary track of `straight`, `left` and `right` pieces, so every check and tool works on it. `Track::m_faults` says
what is wrong (too short, too long, too tight, too near), the drawing board shows it in red.

The code (`ownCode`) is the whole track in letters: base 32 without I, L, O and U, a version, the settings, the steps from
corner to corner with as many bits as the longest needs, two letters of checksum. **Never change what a code means:**
places are only added at the end of `Dresses`, a new layout gets a new version; what the dice throw (`beside`, `dress`)
belongs to the code too, once it has been released. Tracks are kept in `tracks.txt` in the user folder, a code a line, and
are called `own_<code>` in records and ghosts. Tools: `--sim own_dice_<place>_<seed>_<dangers 0..3>` throws one.

## The crew (`data/crew.txt`, `Crew.cpp`, `AppCrew.cpp`)

Four seats (`SeatE`: mechanic, informer, fence, gunner), three people for each, some only from a higher league on.
`member` says what they do (`does KEY=VALUE`): factors on prices (`repair upgrade gear sabotage fee loan`, multiplied by
`Career::crewFactor`), chances and shares (`heal tip offer prize calm gunner applause gift_ITEM`, summed by `crewSum`) and
drawbacks (`mishap leak raid loss tithe skip pride`). A drawback's chance is multiplied by `crewLuck` (1.5 at no loyalty,
0.5 at full). `Career::crewDay` runs after every race: wages (a share of the league's purse), loyalty (pay, results, who
else is aboard), their work, what goes wrong, and at most one chapter for the next day. At no loyalty they leave and take
some money along; they can be asked again after a season.

A `chapter` belongs to someone (`who`), is number 1 to 3 of their story (`step`) and may ask for a `needs MARK` that an
earlier choice left; where several fit, the one with the mark wins. Each `choice "de" "en"` has a `cost=` (share of the
purse) and a `chance=`, and ends `good` or `bad`: `loyal money damage grudge rest leave gift_ITEM mark` and `set_KEY`,
which changes what they do for good. One choice of every chapter is free; `--validate` checks that, the marks, the names
and both languages. The English prose is in `crew_en.txt`. The dice are the career's own (seed, day, chapter, choice):
loading again does not change them.

A hired gunner (`CarSetup::m_gunner` 2) picks targets alone; the driver's trigger brings the gun round to the front
(`Car::m_gunOrder`), so nobody loses their own shot. If a second person sits at the gun, the hired one has the day off.
Balance: `--careersim --crew KEY,KEY...|all [--tell]`; over careers of 30 days a crew about pays for itself.
The portraits are painted by `tools/make_portraits.py` from the `portrait` lines of crew.txt and characters.txt.

## The workshop (`src/RenderWorkshop.cpp`, `tools/props_workshop.py`)

Behind every screen of the career between two races (`App::home`) lies Lazarus' workshop instead of a race, and the player's
car stands there on the lift as the last race left it: panels gone, bonnet smoking from about half the damage on, the kit of
its upgrades, its paint. The paddock, the garage, the black market and the paint shop show it bright (`homeBackdrop`), the
other screens dim (`backdrop`). It is drawn into the race's renderer (`Renderer::workshop`), which gets everything back as it
was: the quality, the picture's size and the shaders are the same, and no second set of targets lies in the card's memory.
The camera never moves; only the car turns.

- **The car** is a `World` of its own with one car (`World::parade`: prepared as for a race, without a track). The garage
  says what stands there (`App::Home`): the next upgrade or the gun the cursor is on, a car of the lot (it turns), the nose to
  the front for the engine and the guns, the side for the tyres, the tail for the armour.
- **The people** are Lazarus and whoever is hired (`crew_KEY` in `src/People.cpp`, after their portraits; `make_people_mpfb.py`
  builds the bodies, hats, glasses, beards and tools are models of `props_workshop.txt`: origin at the crown, the tip of the
  nose, the fist). The mechanic kneels at the rear wheel (Gertie welds: sparks, a blue light), the informer telephones, the
  fence stands behind the crates, the gunner at the bench, Ruth with her dog. While the car turns or shows a part nobody works
  at it: they walk out of its way and watch. Lazarus bends over the engine and folds his arms in turn.
- **The room** is built in world coordinates (the lift's middle is the origin); furniture stands in `Things`. Lamps with a cone
  each, the neon sign, the evening in the window, the desk lamp. Buying or mending something throws sparks (`shopSpark`).
- The crew's bodies are read when somebody first needs them, one a picture (`Outfit::m_late`), so opening it never stops.

`--workshop FILE.png [--car NAME] [--damage 0..1] [--kit E,T,A,R] [--crew MECHANIC,INFORMER,FENCE,GUNNER] [--turn] [--yaw DEG]
[--near 0..4] [--after SECONDS]` takes a picture of it (`-` for nobody), `--lineup ACT` puts all thirteen side by side doing something (the number
of a `PersonAct`).

## Showers and the drying line (`World::wetAt`)

`weather rain lap=N dry=M` in a track: it rains from the leader's lap N to M (default N + 1; 0: to the end). `m_rain` is
what falls, `m_wetness` what lies on the road; after the rain it goes down in 90 s. Each wheel that passes dries its cell
(`m_dried`, the lanes of `m_ruts`): after some eight passes the line is dry, and `wetAt` gives grip, spray and the computer
drivers' cornering speed by the place. The road's shader reads the same cells from a small texture (`dryMap`, unit 7).
`World::init` puts all weather back (up to 1.1.0 a wet race left the next one wet).

## The day passes (`Renderer::passDay`)

The race's progress (`World::progress`, its leader's) runs the light through five stations: golden evening, sun on the
horizon, blue hour (twice, once under the sun's direction and once under the moon's, both without direct light, so no
shadow ever jumps) and night. Venues of the night and the dawn run it backwards into the sunrise
(`VenueDef::dawns`). Lamps and headlights come on one by one, flickering (`lampOn`). In the career about one race in
three with three laps or more (`Career::dayPasses`, written on the offer), in the quick race the row "Light".

## The miniature look, the sky and contact shadows (`src/RenderLook.cpp`)

**Grade.** A venue's `grade` line colours the finished picture after the tone curve: `shadows` and `highlights` tint
the darks and the lights (the colour is a tint: its brightness is taken out, only its hue and strength count;
`amount` how much of them), then `sat` (saturation), `contrast` (round a dark grey, 0.3, so that night venues keep
their darks: keep it near 1.03 there) and `vignette` (the corners' darkening). Without the line the old film's
grade: darks a little cooler, lights a little warmer.

**Miniature look** (`Settings::m_miniature`, the option "Miniatur-Look": off, on, automatic, the default; see "The
benchmark and the automatic miniature look"): a tilt-shift lens. The post pass shrinks the picture to a half and a
quarter (16-bit, before the tone curve) and blends towards them above and below a sharp band 0.4 of the picture high,
which follows the player's car (the camera looks ahead of it); a stand in the picture widens the band to take it in
(at most 0.9 of the picture, gliding; `Renderer::m_tiltHalf`), so its people are seen; with the blur on, saturation
x1.06 and contrast x1.02. Quality 0 (the Deck) has only the half-size step and 0.8 of the blur.
The garage's showroom never blurs.

**Things flying over the track** (`Renderer::sky`): after the first 10 s of a race, every 35–75 s, the Graves & Sons
airship (daylight venues with the sun above ~20°) or the Sensenblatt's news helicopter (everywhere). They fly above
the camera and are never drawn in the picture, only into the shadow map: a directional light casts the same shadow
wherever along the sun's ray a thing hangs, so they are drawn low on that ray (30–34 m above the shadow, inside the
light's depth range). The airship (48 m) drifts east or west at 7.5 m/s across the track 160 m ahead of the car the
camera follows, towing a banner whose letters ("GRAVES & SONS", the interface font's pixels as flat quads, laid
west to east so the shadow reads) lie flat; the helicopter films that car for 11 s: in from one side of the picture,
near that edge for most of the time (0.85 of the way from the middle, cut by the frame a little; it keeps to the
view, as the camera leads the car off the middle), out the same side, the four blades turning. Unlike the airship it is drawn in the picture
too (`drawFlyer( false )`, lit like the cars, its red light blinking at night): hanging 24 m straight above that point
(not on the sun's ray: with a low moon it would leave the picture; its shadow falls where the light puts it), it is
seen at the picture's edge. At night its searchlight (a spot from the helicopter itself, 14° wide) is on the car, and the
beam shows in the air as a cone of additive light (`drawBeam`: faint on a clear night, bright in rain, storm and
fog). `Renderer::m_hum` gives the race the loudness of `LoopE::ROTOR` and `LoopE::AIRSHIP`
(by the shadow's distance from the view, Doppler while it comes nearer).

**Lightning** (weather `storm`): every 6–16 s a flash of a stroke and two return strokes (`flashCurve`, 1.2 s). The
flash is a cold light from the sky that throws the moon's shadows (it goes through the shadow map) and lights the
haze and the background. Two flashes in five strike in view: a jagged channel of additive quads from the ground up
to about half the camera's height, a light, sparks, smoke and a scorch; `SfxE::THUNDER_NEAR` follows after the
sound's time from the strike, else `SfxE::THUNDER_FAR` after 1.2–4 s (`Renderer::Cue` kinds 2 and 3). The estate's
ambience keeps its own distant thunder.

**Contact shadows** (`Renderer::bakeContact`, once per track): the walls, the prop chunks, the obstacles and the
people by the road are drawn from straight above into a map over the track and its props (0.22 m a texel, 0.3 on
the Deck; at most 2048 / 3072 / 4096 texels). Seen from above a wall's sides have no area, so the vertex shader
pushes the vertices near the ground out along their faces (a skirt of two texels, at least 0.3 m): r marks such
feet of things at least ankle-high and the whole top of low things (up to 3–5 m: gravestones, walls, parked cars),
g the tops of tall things (2.5–24 m: buildings, tree crowns). A separable bell-shaped blur spreads r over about
0.45 m and g over 1.3 m, then r is doubled and g raised by 1.4 (a lone skirt is thin; blurred, its edge would be
pale). (A weighted maximum instead of the blur kept the skirts' full strength but turned the rasterised stair steps
of a diagonal wall into a row of beads.) The lighting reads it (`contactAt`): the sky's light is darkened by
0.55 x r + 0.3 x g (0.62 / 0.34 at night, where the sky's light is most of what there is), the sun's (0.7 of that)
only down to what the shadow map has not taken already (`min( shadow, ... )`, so a place in shadow does not get
darker twice); models only near the ground (fading out by 2.5 m) and their upward faces hardly. Loose things,
barrels and pickups move and are left out. Cost: one texture read per pixel and no draw call while racing; the bake
runs once when the track is set up.

## Scenes (`data/scenes/<venue>.txt`)

Composed set pieces by the road, so a venue reads as a place and not as scattered props: every 70–140 m on
alternating sides a scene of the venue (weighted, not one of the last three), placed whole where it fits, turned to
face the track; `<venue>_start` stands beside the start line. Random filler props come after, mostly within 25 m of
the road.

```
scene cemetery_funeral
  venue cemetery
  size 12                # its radius on the ground
  near 4                 # metres between the road's edge and its front
  put open_grave x=0 z=3                 # a model; x along the road, z away from it
  put crowd_mourners x=0 z=6.5 rot=180   # rot 0: its nose (-z) to the road
  car pallbearer x=-8 z=1 rot=90         # a real car in some paint ("any": one of the venue's league or below)
  wreck any x=4 z=2 rot=60 tilt=80       # rusted, sunk on its rims, tilt= degrees on its side
```

People (`data/models/props_people.txt`, written by `tools/props_people.py`): marshal, mechanic, worker, undertaker,
tramp, widow, crowds of spectators and mourners, a fire barrel; scenes are written by `tools/make_scenes.py` (the
junkyard by hand).

A scene may also have `box WIDE DEEP` (its ground instead of a circle), `tall` metres, `over 1` (it spans the road).

## Landmarks (`src/Marks.cpp`, `tools/marks/<venue>.py`)

Every race track has one large thing no other has: the robot of old cars at the Squeeze, a whale's bones in the ice, the
station clock with a reaper for a cuckoo ... A scene with `mark 1` is one; a track names its own with `landmark NAME` (random and built tracks
get one of the venue's). Scenes with `extra N` are what moves in a venue (the harbour crane, the scrap magnet, the cable
car, pump jacks, the combine) and stand N times by each of its tracks. `Track::marks` places them last, so nothing the
race knows of changes: along the lap it looks for ground free of road, side ways, rails, runways, water and whatever
breaks, turns the front to the south, where the camera looks from, prefers the road's north side, and clears the props
there. `python tools/props_marks.py [venue ...]` writes `data/models/marks_<venue>.txt`, `data/scenes/marks_<venue>.txt`
and the tracks' `landmark` lines. `--shot TRACK out.png --time 9 --mark 0` looks at it (1, 2 ...: the moving ones;
`--mark MODEL 2`: the third of that name).

What else makes a track its own:

- **The arch over the start** (`tools/marks/gantries*.py`): `place start_gantry` puts up the venue's `gantry`. Its
  `banner ad=title` carries the track's name in the player's language, in capitals; it is read from +z, where one comes
  from. The feet stand 14.4 m from the middle; `Track::marks` clears the props round them.
- **The motif** (`tools/marks/motifs*.py`, `own( track, "SAYING", "model" )`): 3 to 5 m wide, bold enough to be read from
  above, most of them moving. `Track::marks` treats it as a scene, sets it up 1.6 times as large (twice behind the
  harbour's walls of containers) and looks for room for one every 105 m or so (5 to 14 a
  lap). Random and built tracks borrow one of their venue's. `--validate` warns when a track has room for fewer than
  three, or none for its landmark.
- **The middle of an arena** (`tools/marks/arenas*.py`): a scene with `mark 1` and `centre 1` stands inside the lap, near the
  southern road where the field is large, its front to the camera.
- **Words on the road** (`Renderer::placeRoadAds`): the track's name 9 m behind the line, after that by turns its saying,
  what the player had painted, and GRAVES & SONS.

## Moving props (`src/Motion.cpp`, `src/RenderMoves.cpp`)

Parts with `group=NAME` move by the model's line `move NAME ...`: `speed` (degrees a second about `axis` at `at`),
`swing` and `nod` (to and fro by degrees, or metres along `dir`, in `period` seconds), time tables `turn` `slide` `run`
(`"seconds:value,..."`), a `path` with `cars` things `gap` metres apart at `v` metres a second (`fall`: faster downhill;
`open`: not closed; `flat`: it does not nose up and down), `show` (when it is there at all: `"from:to,..."` in seconds of
the time table; with nothing else to give the table a length, `period` does), `on=GROUP` hung on another,
`phase` 0..1 later. A `vent` part smokes, steams, burns, sprays or sparks (`src/RenderMoves.cpp`), at certain moments
with `when`. They are drawn apart from the baked props, only near the view, and never touch a car.

## Prop catalogue

The props every venue needs (the prop designer builds them; track designers may use them by these names before
they exist — `--validate` warns until they do). Lamps carry `lamp=1`.

| venue | props |
|---|---|
| all | `barrel_oil barrel_explosive tire_stack crate crate_stack cone lamp_street sign_arrow_left sign_arrow_right billboard wreck_car pillar_concrete start_gantry grandstand flag_pole` |
| pickups | `pickup_cash pickup_wrench pickup_ammo pickup_nitro pickup_mine pickup_rocket pickup_mystery` (a small coffin), `mine_live` |
| junkyard | `scrap_pile car_crusher crane_magnet wreck_stack shack_tin tire_pile oil_tank_small` |
| cemetery | `gravestone gravestone_cross gravestone_angel crypt mausoleum cypress tree_dead lamp_old chapel bench wreath open_grave` |
| docks | `container container_stack crane_harbor bollard warehouse lamp_harbor forklift ship_hull` |
| desert | `cactus cactus_tall rock_red skull_cow motel motel_sign gas_pump tumbleweed water_tower wreck_rust` |
| refinery | `tank_oil pipe_rack flare_stack barrel_stack valve catwalk lamp_sodium` |
| swamp | `tree_swamp stilt_hut boat_wreck reeds gator dock_wood lantern` |
| downtown | `building_a building_b building_tall traffic_light neon_sign hydrant bus_stop parked_car newsstand lamp_city` |
| pass | `fir_tree fir_snow rock_snow avalanche_fence cabin_wood snow_bank lift_pylon sign_curve` |
| fairground | `ferris_wheel carousel coaster_segment clown_head ticket_booth tent_striped bulb_arch balloon_stand ghost_train` |
| proving | `bunker tank_wreck tank_trap sandbag_wall watchtower crater radar_dish target_board barbed_post` |
| estate | `mausoleum_large gargoyle manor_wall chapel_gothic hedge_block tree_dead_big iron_gate fountain_skull lamp_gothic` |

## Bosses

Each league champion drives a car of their own in the showdown (`boss <car>` in data/rivals.txt; class 6, never
for sale; quick races offer the class-6 cars once a career has been won): Barry's Scrap Press, Jack Knife's
Jackknife, Petra Leum's Hellfire tanker, Gloria Mundy's Sic Transit limousine, Major Casualty's Triage half-track.

## Arenas (derby)

An arena is a track with `arena 1`: a short loop or a wide shape; the cars start spread out, drive freely and the
last car driving wins. Each venue from league 4 on has one arena.

## Rivals (`data/rivals.txt`)

```
rival rita
  name "Rigor Mortis Rita"
  league 5                   # the league they start in
  car rustbucket             # their car in that league (they move to better cars when promoted)
  colors #a22 #111 #ddd      # paint, paint2, paint3
  skill 0.45                 # 0..1 driving
  aggression 0.7             # 0..1 ramming and blocking
  weapons 0.5                # 0..1 how much they shoot and drop things
  likes mine                 # the gear they prefer
  champion 1                 # the champion of their league (one per league)
  rookie 1                   # a newcomer: enters when a rival has died (not at the start)
  portrait "..."             # how they look (English, for the portrait painter): age, face, clothes, mood
  bio "..." bio_en "..."
  say start "..." "..."      # lines they shout in the race (German), several per event
  say_en start "..." "..."
  say overtake ...           # events: start overtake wreck_player wrecked_by_player hit win lose dead
  obit "..." obit_en "..."   # their obituary in the tabloid when they die
```

There are 25 rivals at the start (five per league, one of them the champion), 20 rookies, and the boss
`mortimer_graves` (league 0). Rivals who are wrecked may die (the difficulty decides how often); their seat goes to
a rookie.

## Career (`data/career.txt`, `data/leagues.txt`)

```
league 5
  title "Kreisklasse" title_en "Gutter League"
  desc ...
  venues junkyard cemetery
  purse 1200                 # the prize of the main event's winner
  entry 0                    # entry fee of the main event
  points 10 6 4 3 2 1        # league points for places 1..6
  showdown 40                # the player may challenge the champion with this many points among the top two
  intro story_l5             # data/story: shown when the league starts
```

A **season** is 8 race days; then the league's table starts afresh. The showdown with the champion opens to a player
among the top two with the league's `showdown` points (it pays four times the purse: enough for the next class of
car). A race day offers three events from the league's venues: **small** (weaker rivals, 50 % purse, no fee), **main**,
**big** (the strongest rivals, 220 % purse, a fee). Prize per place: 100 / 60 / 40 / 25 / 15 / 10 % of the purse.
A wreck caused pays a **bounty** (10 % of the purse, more with perks), the fastest lap 10 %. Rivals not in the
player's race get simulated results, so the table moves every day.

Between races: **Garage** (buy and sell cars, upgrades, repairs, paint), **Black market** (gear, sabotage a rival
of the next race), **Loan shark** (credit at a cruel rate, collectors when it is overdue), **Sponsor** (one
contract per league: a bonus per condition), **The crew** (see "The crew"), **Tabloid** (the news of the day), **Standings**.

## Difficulty (`data/difficulty.txt`)

Five difficulties with black-humour names (German and English). Each sets: `ai_speed` (share of the computer's
ideal pace), `ai_skill`, `ai_aggression`, `ai_weapons`, `damage_taken`, `damage_dealt`, `prize`, `prices`,
`repair`, `rubber` (how much the field waits for and chases the player), `deaths` (how often a wrecked rival dies),
`growth` (how fast rivals upgrade), `interest` (the loan shark's rate).

The `ai_*` factors and `rubber` act on the rivals only; `damage_taken`, `damage_dealt` and the economy act on the
player's car (`CarSetup::m_player`), also when a computer drives it in `--careersim`. Measured with
`tools/careersweep.py` (5-6 seeds, 30.10.2026, with used cars, the promotion bonus and the bosses): Schonfrist
~30 race days, Blechschaden 34-50, Totalschaden 4 of 5 careers won (56-65), Sargnagel 3 of 5 (50-65), Totentanz 2 of
6 (60-67), the others bankrupt. A beginner (`--novice 0.8`) wins Schonfrist and Blechschaden and goes bankrupt on
Totalschaden.

## Graves, feuds, used cars

Whether a wrecked rival dies is decided at the wreck (`Career::dies`, the same answer during and after the race):
the band plays a few bars of Chopin's funeral march (1837, free) over the lowered music and the rival's last
words appear. The grave keeps the cause (gun, explosion, crash, wall, spikes, other), the killer, the track and the
words; the hub's "Ehrenfriedhof" shows the stones. A rival the player wrecks twice without killing starts a feud
(news "feud"): more temper and lead, and the player is the one they ram and hunt; seasons cool feuds by one step.
Dolores sells a used car on two days of three (about half price, a third broken, from a dead rival's estate when
there is one); every car is worth at least its scrap bonus (500 + 500 per class) when traded in; Graves pays the
new league's purse on promotion.

## News, story, sponsors (`data/news/*.txt`, `data/story/*.txt`, `data/sponsors.txt`)

```
news player_win w1
  head "..." head_en "..."
  text "..." text_en "..."
ad a1
  text "..." text_en "..."          # a classified advertisement (filler, black humour)
story intro
  title "..." title_en "..."
> German prose, one paragraph per line.
> ...
story_en intro
> English prose.
sponsor eternal_rest
  title "..." title_en "..."
  desc "..." desc_en "..."
  bonus wreck=300 win=1000 clean=500   # conditions: win podium wreck clean (no damage taken) lap nogun (no shot fired)
```

News events: `player_win player_podium player_lose player_wrecked player_spree` (3+ wrecks in a race)
`player_clean rival_dead rookie league_up showdown_won showdown_lost boss_won loan_overdue loan_paid
sabotage_caught sabotage_done record bought_car day` (filler). Placeholders in texts: `{player} {rival} {track}
{venue} {car} {place} {money} {league} {days}`.

## Sound (Audio.h)

The engine synthesises every sound at start (no sample files): effects (`SfxE`), loops (`LoopE`: tyre squeal,
scraping, gravel, flamer, fire, rain, wind, the helicopter's rotor and the airship's engines overhead, and one
ambience per venue) and engine voices (up to 8 cars at once, `EngineE` kinds as in the car list, pitch and timbre
following rpm and load). Music is streamed from
`assets/music/<name>.ogg`. `GraveSfx <dir>` writes every effect, loop and engine sample as WAV, and for every kind of
place (`place_<room>.wav`) a V8 going up and down its gears, a burst of shots, a blast near by and one 90 m away.

**One mixer** (`Mixer` in Audio.cpp, on the audio thread) plays engines, loops and effects; the game hands it effects
through a queue (`Shot`), so nothing is mixed by raylib but the music and the announcer. `playAt` gives an effect its
distance: air takes the highs (`Mixer::air`), sound needs its time from 15 m on, and more of the place answers.
**Places** (`RoomE`, `roomSpec`, `Audio::roomOf`): four echoes, left and right in turn, and a wash (`Reverb`) per kind:
HALL the underground, STREET downtown, YARD docks, junkyard and refinery, VALLEY pass and lake, WOOD swamp, cemetery,
estate and fairground, OPEN the rest. The menus are dry. **Gears** (`Audio::shift`): the ignition stays off for 75 ms going
up, then what gathered in the exhaust goes off; going down the throttle blips. `raceSound` finds the changes in `Car::m_gear`,
down only once the revs have fallen (no hunting at the edge). **Tuning** (engine level / 6): a freer muffler, more pops,
from a half on a turbo even where the maker built none. **Going by**: `bend` is the Doppler shift of a rival, 1.4 times
the real one.

**Music that follows** (`App::musicHeat`, `Audio::drive`). The race pieces come in two layers, `<name>.ogg` without
its drums and `<name>.drums.ogg`, made by `tools/split_music.py` (Demucs, on the processor); both together are the
piece as it was. Heat 0..1 sets the drums from 18 % to 130 %: a car nearby, a hit taken, nitro, the last lap. A kill
takes them away for half a second and holds them up for seven. In slow motion the pitch drops with it.

## Voice and pictures

Ricky Rattle speaks his own name-free lines (`character announcer_voice` in data/characters.txt) at the player's
moments; `tools/make_announcer.py` designs his voice once per language with Qwen3-TTS (G:\Tools\VoiceLab) and
clones every line into assets/voice/<lang>/ricky_<event>_<n>.ogg. The tabloid's front page shows a press photo
by the news event (assets/news/<kind>_<n>.jpg, `tools/make_news_photos.py`, FLUX.2 locally in WSL). The final lap
switches to the venue's hot take (`tools/music_hot.json`). All three run on the GPU: start them through
`tools/gpu_queue.py`.

## The picture's size follows the load (`src/Pace.cpp`)

The option "Resolution" (`Settings::m_resolution`): fixed; adapts (the default); saves the battery. While it adapts, a race
whose frames come late is drawn at 90, 80, 70 or at least 60 % of its width and height, and in full again as soon as they come
in time. `PictureSize` decides: three late frames of twenty (a quarter later than the frame limit, at most 60 a second) and a
card that was busy for more than 60 % of them, and it goes a step down; after four seconds without one it tries a step up,
and when that was too much it waits twice as long before the next try (up to two minutes). The card's own clock
(`GpuTimer`, read a few pictures later, never waiting) only confirms that it was the card; it cannot tell how much is left,
because a card that slows down to save power needs nearly the whole frame for anything (the Deck: 15.6 of 16.7 ms for a picture
it draws in 10 at full speed). `Renderer::resize` changes the size at once: the targets of the sizes it had are kept. The
automatic miniature look only goes when the smallest size was not enough. The benchmark always measures the full size.

What the chip of the Steam Deck draws (`--deckcheck cem_overcoat --quality 2 --cap 60`, `power1_average`, 25.12.2026):

| picture | width and height | frames a second | watts |
|---|---|---|---|
| race | 100 % | 60 | 7.4 |
| race | 85 % | 60 | 7.0 |
| race | 70 % | 60 | 6.4 |
| race | 50 % | 60 | 6.1 |
| race | 100 % | 30 | 5.6 |
| race | 100 % | no limit (110) | 14.4 |
| workshop | 100 % | 60 | 6.2 |
| workshop | 100 % | 30 | 4.9 |

So "saves the battery" draws the race at 70 % and runs the menus at 30 frames a second, but only while the machine really runs
from its battery (`onBattery`, asked every five seconds); on the charger it is the same as "adapts". `--deckcheck` has `--cap
FPS`, `--scale SHARE`, `--adapt` and `--workshop` for all this.

## Programs and tests

Every option the program knows is listed in `src/main.cpp` (`known`): an unknown one, and `--help`, prints the list and
ends, so a mistyped test never opens the game with sound on somebody's screen. New tools add their option there.

- `GravePrix` — the game. `--mute` (no audio device: every automated run uses it), `--data DIR`.
- `--validate` — reads and checks all data; exits 1 on errors.
- `--trackshot NAME FILE.png`, `--trackshots DIR` — maps (CPU only, no window).
- `--gallery FILE.png [prefix]` — the model sheet, drawn on the CPU (no window, no GPU; `--yaw DEG --cell N --cols N`).
- `--shot TRACK FILE.png [--at METRES] [--car NAME]` — a picture of the race at a place; `--sky 0|1|2` puts the
  airship, the helicopter or a lightning strike into it, `--miniature 0` turns the tilt-shift blur off, `--tow SECONDS`
  wrecks the car nearest to the view and shows Graves & Sons' hook that far in.
- `--sim TRACK [--laps n] [--seed n]`, `--simall` — computer races without a window (`--peaceful`, `--car NAME`,
  `--assist [LEVEL]`, `--hands 0..1`, `--novice 0..1`, `--flatout`: every driver alike); the lines count stuck cars and
  wall hits, `--simall` ends with the totals.
- `--handling [--car NAME] [--level N] [--wall]` — a car alone on open ground: reversing, turning circles, slides.
- `--handling --tracks [--car NAME] [--level N]` — every race track's slowest bend for that car and the bends' radii.
- `--careersim [--days N] [--seed N] [--skill 0..1] [--hands 0..1] [--novice 0..1] [--assist 0|1|2] [--jobs]` — a career
  played by the computer (the economy's test); a race lost also tells how far behind the winner. `--final CAR`
  starts at the final against Graves in that car with every upgrade and races it until it is won (the final's balance).
- `--deckcheck [TRACK] [--frames N] [--miniature 0]` — frame times at the Steam Deck's 1280 x 800 and quality 0 and 1 (`--quality Q`: that one)
  (hidden window).
- `--aim [--car NAME] [--level N]` — the stick that points the way, tried on open ground (see "Seeing the road").
- `--resets` — a car put back on the track every 6 s on every track, both ways; exits 1 when one lands badly.
- `tools/careersweep.py [--difficulties ..] [--seeds ..] [--skills ..] [--novice 0..1] [--hands 0..1] [--assist 0|1|2]
  [--days N] [--exe COPY] [--tag NAME] [--workers N]` —
  `--careersim` for every difficulty and seed, three at a time at low priority, one line per career with the average
  place per league and the number of finals raced against Graves. `--exe` runs a copy of the game (with a copy of
  `data` beside it, the measurement stays fixed while the work goes on).
- `--apptest SCRIPT` — the screens played by a script (tools/apptest_*.txt; a hidden window; set GRAVE_HOME).
- `--shot` refuses while G:/Tools/Games/GPU_BELEGT.txt exists (another session's GPU job).
- `.\build.ps1` builds into bin\msvc; `.\build.ps1 -Dir <name>` into build\<name> (for a second worker).
- `Deploy/build_release.ps1` packs the Windows zip and (WSL) the Linux archive; `Deploy/build_macos.sh` the macOS zip.
- GitHub: `.github/workflows/build.yml` builds Windows and Linux on every push with the headless tests
  (`data|races|career`); `release.yml` on a tag `v*` builds, tests and packs all three (macOS compiled and checked,
  never played) and attaches the archives to the tag's draft release (made from `CHANGELOG.md` when there is none).
  Publishing stays a step by hand. The app tests need a window with OpenGL 3.3 and stay local.

## Rules for helpers working in parallel

- Work only in the files you were given. Do not commit; the lead commits.
- Build only in your own folder (`.\build.ps1 -Dir <yourname>`), never into bin\msvc.
- Every program run that could make a sound gets `--mute`. Long runs at below-normal priority.
- No GPU compute jobs (FLUX, ACE-Step, TTS): other sessions use the GPU.
