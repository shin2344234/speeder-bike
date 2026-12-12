# Speeder Bike

A plugin for Crimson Desert that adds a ground-only speeder bike as a mount
of its own, in the saddle wedge with the horses, with the engine sounds from
Return of the Jedi.

It started as a fork of Broomy 1.0.2, which turns the cut flying broom into a
mount, and it keeps Broomy's machinery: the rows the game reads, the riding
charts made from the Wyvern's and the grant that gives a save the mount.
Broomy and Speeder Bike can be installed together.

Target: Crimson Desert exe 1.0.0.4014 (game 2.07.01), exe 1.0.0.3999 (game
2.07.00), exe 1.0.0.3850 (game
2.06.01, Steam build 27031466), the hotfix of 30 November 2026, and exe
1.0.0.3840 (game 2.06.00). 1.0.19 is the first build for 4014
and is not tested in play there. 1.0.18 is the first for 3999. 1.0.14 stays on Releases for 1.0.0.3732 and 1.0.13
for 1.0.0.3663. Players should read
`mod/README.md`, which ships with the plugin and covers installing, settings
and the known limits.

## How it works

The plugin is the whole install. There's no pack group and no `0.papgt`
edit. The game reads its own files and the plugin hands it changed copies:

- The speeder's rows in nine static tables, under keys of its own:
  characterinfo 1900002 (Riding_Speeder_1), mercenaryinfo 88, vehicleinfo
  20001, uimaptextureinfo 1900002 and the appearance index row (1900002, -2).
  Three shipped lists gain the speeder: the Vehicle mercenary group, the
  saddle wedge's reserve slot (VehicleSlot), and Group_Invisible, the map
  filter group every map row must be in.
- A portrait for the saddle wedge and a map icon, both rendered from the
  model in Blender by `speeder/make_icons.py`. The map icon is a copy of the
  hired ibex's, drawn with the speeder's own silhouette, which the map's
  texture list gains. On this exe the map builds its icons from compiled
  layout files, `ui/bin__/*mapicon*_game.uibinary`, so the plugin copies the
  hired ibex's component in those too, renamed for the speeder. The
  portrait is served in place of `ui/texture/icon/temicon_baked_egg.dds`, a
  file no table or UI list names. Up to 1.0.12 it took the ibex portrait's
  place, the likely reason the ibex saddle showed the speeder at the tack shop.
- Charts made from the Wyvern's riding charts, served under two cut chart
  packages no character names, a minigame's upper one and a ghost's lower
  one, with every branch into a flying state cut, so the speeder never takes
  off. The plugin checks every characterinfo row for those two packages
  first and keeps the Wyvern's if one names them. Up to 1.0.11 the speeder
  had the cut boat's, which the DLC's pirate ship uses, so ships ran the
  speeder's charts. Every animation path names a clip of the speeder's own,
  `cd_rd_speed_basic_*`, each the broom idle's first frame held for the
  length of the broom clip it replaces, so the speeder hangs still on its
  seat bone whatever state it is in.
- The speeder's mesh, material and skeleton binding, served at the paths of
  the cut Phoenix's prefab, which nothing else uses, and its textures under
  new names.
- Kliff's own speeder clips, `cd_phm_rd_speed_basic_*`, from
  `speeder/build_rider.py`: his broom idle's first frame with his origin on
  the seat bone where the game puts it, his pelvis on the saddle, each fist
  closed palm down on its grip bar with the elbow aimed by a pole, and each
  foot flat in its stirrup by IK, his spine bent forward 0 to 26 degrees from idle to top
  speed, and his head turned back to look ahead. The script reads every
  clip back from its file, measures fists and feet against the mesh (within
  half a millimetre) and renders the fit. His lean blend
  (`speeder/make_blends.py`) places them on rings at 20, 45, 75 and 100
  percent of the top speed. His lower chart reaches it through a state of
  the cut orca rider that nothing else uses: while the speeder is ridden,
  `riderfix.cpp` points the two branches that would crouch him in the
  dragon's pose at that state, and the plugin serves the orca rider's blend
  as his speeder blend.

The mesh is skinned to `B_Rider_01`, the broom's seat bone, which stays level
in every riding clip, so the speeder rides level and still turns with the
body.

The engine is the speeder bike's own sound, cut from the Star Wars SFX
Archive's "Speeder Bike.wav" by `speeder/make_engine.py`: idle, close engine
and boost loops, and the acceleration, boost start, boost stop, start-up and
shutdown takes. The plugin plays them through XAudio2 while the speeder is
ridden. The idle crosses into the close engine and the pitch rises with the
speed. From 90 percent of the top speed the boost start plays and a softened
whine joins the engine, until the speed stays under 85 percent for 300 ms. A
jump in speed of 30 percent of the top speed plays the acceleration, or the
boost's stop, quieter, when slowing down. The start-up plays on mounting and
the shutdown as Kliff starts to get off. If he leaves the speeder any other
way, such as being thrown off, the shutdown plays 2 seconds after his
riding layers stop checking the broom's dismounts.

A fainted speeder is a new one when called. The game refuses to call a
mount whose actor is down, so when its own check finds the speeder fainted,
the plugin clears the speeder's roster entry, as loading a save does, and
the call spawns a fresh speeder. The groggy refusal ("Cannot summon when
unconscious") comes from a test the dead-bytes check never sees, so a hook on
the call at +0x7FD117, inside the game's own locked groggy test, reads the
game's answer. When it says groggy for the speeder the lookup just found, the
entry is cleared, the game still refuses that press, and the next press
brings a fresh speeder. The client also keeps its own record of the mount
that was out, so the next lookup of a cleared actor within five minutes lets
the result go the way the dead path does.

A first call lands on the ground. The speeder runs the Wyvern's body chart,
whose entry 866C7489 starts an arrival off the ground in the fly idle
A9D16F76, which only loops on itself. A ground patch points that branch at
the ground idle 622E5BEC, the same edit Broomy 1.0.5 ships. A call that
finds the speeder already out is sent to the server twice, which is what a
second summon did by hand.

## Beside Broomy

The ASI loader takes plugins in name order, so Broomy.asi loads first and
its hooks go in first. Speeder Bike finds each hooked function by its
address on this exe when Broomy's hook hides the pattern it searches for,
and puts its own hook on top of Broomy's, so both run. Broomy installs some
hooks a few seconds after start, so Speeder Bike waits for those before
adding its own. The tables, the package list and the charts it builds start
from Broomy's, which already hold Broomy's rows.

Broomy rebuilds Kliff's `ride_upper.paac` and edits his charts as they
load, so offsets taken from the shipped chart would miss. `riderfind.cpp`
finds each word `riderfix.cpp` changes by what it is, an action's key or the
branch it loops on, as each chart loads. The same code works on the shipped
chart and on Broomy's, and `speeder/research/rider_words.py` does the same
search offline for `mod\build.bat riderfind`.

With Broomy out as well, both riding charts keep running after Kliff gets
off. Each mount's chart notes its last real state change, and the mount
whose chart changed last is the one he is on, so the engine and the
speeder's poses stay off on Broomy. A parked speeder's chart checks its way
back to its idle every frame, and those checks do not count. Getting on is
the exception: a mount action ends in that idle too, so the mount actions'
branch to it (rider action 082F0420) counts for its chart on every check,
from the first frame of the mount, though the game lets it through only 2.1 s
later. The engine also waits until riding has held for 100 ms, since Kliff's
seated check comes about 12 ms before the RideOn charts' checks.
`SpeederBikeRideOnChart` tells Broomy.asi where the speeder's chart is, and a
swap that finds Broomy's targets in place waits for the next check.

Broomy serves the broom's clips, Kliff's broom clips and his broom lean
blend at the broom's paths. The speeder names none of them: its charts play
its own clips, and Kliff's lower chart plays his speeder blend through the
orca rider's state, so he rides the speeder in its own pose with Broomy
installed or not. Only his broom idle, which his upper chart plays on any
mount that uses Broom_Ride, is served at the broom's path, and only without
Broomy.

## Building

MSVC Build Tools 2022, with the CMake and Ninja they bundle.

    mod\build.bat

The plugin lands in `mod\dist\SpeederBike.asi`. It needs Ultimate ASI Loader
in the game's `bin64`.

Four offline checks run without the game:

    mod\build.bat stackcheck IN     the tables, package list and charts, alone and on Broomy's
    mod\build.bat chartcheck IN OUT the charts, written out with their aliases
    mod\build.bat riderfind CHARTS  the search for Kliff's chart words, against rider_words.py
    mod\build.bat soundcheck        a fake ride through the engine sounds

`stackcheck` compiles Broomy's own builders from `../Broomy/mod/src` (CMake's
`BROOMY_SRC`). IN holds the shipped files `tests/stackcheck.cpp` lists.

`speeder/` has the scripts that make the files in `mod/assets`. They need the
model from Sketchfab (THIRD_PARTY_NOTICES.md) unpacked into `speeder/src`,
Blender 5.2 and CD Animator, found beside this repo or at `CD_ANIMATOR`.
`make_blends.py` and `pack_assets.py` read the game's packs from the folder
`CRIMSON_DESERT` names:

    py -3 speeder/make_engine.py ["Speeder Bike.wav"]
    py -3 speeder/make_textures.py <broom textures, unpacked>
    blender -b --factory-startup --python speeder/build_mesh.py -- <broom .pac, plain>
    blender -b --factory-startup --python speeder/build_rider.py
    py -3 speeder/pack_assets.py <broom .pac_xml, unpacked>

`speeder/check_pacwrite.py` checks the mesh writer against the broom's own
mesh, and `speeder/research/ground_patches.py` writes the ground-only branch
cuts from the Wyvern's charts.

## License

MIT. See LICENSE and THIRD_PARTY_NOTICES.md.
