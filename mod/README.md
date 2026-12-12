# Speeder Bike 1.0.19

For Crimson Desert exe 1.0.0.4014 (game 2.07.01), exe 1.0.0.3999 (game
2.07.00), exe 1.0.0.3850 (game 2.06.01,
the hotfix of 30 November 2026) and exe 1.0.0.3840 (game 2.06.00), with or without the DLC. On 1.0.0.3732 use 1.0.14, and on 1.0.0.3663
use 1.0.13. Builds for the earlier exes, 1.0.0.3576,
1.0.0.3527, 1.0.0.3479, 1.0.0.3462,
1.0.0.3460, 1.0.0.3446, 1.0.0.3424, 1.0.0.3392 and 1.0.0.2976, do not run
properly on it.

1.0.19 is the port to 4014. 1.0.18 can't find the game's loading message there,
so it never gives your save the speeder. 1.0.19 finds it by the game's own code
and has the 4014 addresses for the aim fix. It also looks for the right mount
call message. 1.0.18 matched a different one and missed calls for a mount that
was already out. 1.0.19 is checked against the 4014 exe and not tested in play.
If you play it on 4014, please say how it went, working or not.

1.0.18 is the port to 3999. That update took the class names out of the exe,
so the plugin finds the resource loader, the request messages and the roster
another way. It reads the new characterinfo layout and map icon name, and the
Wyvern chart rows it patches sit where 3999 put them. The 3850 and 3840
addresses and rows stay in. I called the speeder and rode it on 3999 before
this went out.

1.0.17 lists the speeder in Damiane's and Oongka's saddle wedges, where only
Kliff's had it. When Broomy hires the wild horse the speeder was about to
take, the speeder moves on to another one. It is not tested in play.

1.0.16 is the port to 3850. The hotfix moved the fixed addresses the plugin
falls back on when Broomy's hooks hide its patterns, and the aim code it
slows for the speeder. 1.0.16 has the new addresses and keeps the 3840 ones.
It is not tested in play.

1.0.15 was the port to 3840, which changed the layout of the game's tables
and charts and renumbered the requests the plugin watches. The plugin now
reads those request ids from the game at startup. In my game on 3840 I
called the speeder and rode it, and it joined my mounts. That was a test
build. The 1.0.15 release build only adds the exe's version to the startup line
of the log, and it is not tested in play.

On 1.0.0.3663, 1.0.12 could not give the speeder to a new save, lost the
fix for calling back a fainted speeder, and let Wyvern sounds, screen
shakes and a summon in mid-air come back. 1.0.13 fixes those. It should also
stops the ibex saddle at the tack shop from showing the speeder's portrait.

A speeder bike in the style of Return of the Jedi, as a mount of its own in
the saddle wedge. It rides on the ground only, with the movie's engine
sounds. No other mount is changed, and it runs beside Broomy.

## Installing

Copy `SpeederBike.asi` into the game's `bin64` folder, next to
`CrimsonDesert.exe`, with the game closed. You need an ASI loader there
already. Ultimate ASI Loader installed as `winmm.dll` is what most Crimson
Desert setups use, and the Definitive Mod Manager installs one for you.

No game file is modified. The first time it runs, the plugin writes
`SpeederBike.ini` beside itself with every setting at its default. An ini
you already have is left alone.

## Getting the speeder

Load a save. A few seconds later the plugin looks for the speeder among your
mounts, and if it is missing, a wild horse the game has loaded joins your
roster as the speeder. It happens once per save. A save that has the speeder
already is left alone.

The speeder joins the saddle wedge on the Character radial, after your
horses. Scroll to it there and Kliff calls it the way he calls a horse. A
blue speeder marks it on the map and the minimap.

## Riding

Mount from either side. The engine starts as Kliff gets on and shuts down as
he gets off. If he is thrown off, it shuts down 2 seconds later. It idles at
rest, climbs in pitch as you speed up, and a soft whine joins it at full
speed. The jump key does nothing, since the speeder
never leaves the ground.

On a controller the speed follows how far the left stick is pushed. The
keyboard always moves at full speed.

The camera sits as close behind as it does on a horse. The back button or
the mouse wheel moves it out.

The first call puts the speeder on the ground. If it faints, the call that
meets the refusal ("Cannot summon when unconscious") clears the old one, and
the next call brings a new speeder.

## Settings

All of them live in `SpeederBike.ini` and are read when the game starts.

    GiveSpeeder=1      give the speeder to a save that does not have it
    GroundSpeed=350    speed, percent of the Wyvern's on the ground
    SlowestPush=15     speed at the lightest stick push, percent of full
    EngineVolume=60    the engine sound, percent; 0 turns it off

At the defaults the speeder runs at 38.5 m/s, about 140 km/h. Set
`SlowestPush=100` for one speed whatever the push.

INI Master (https://www.nexusmods.com/crimsondesert/mods/3578) can edit these
with a label and range for each.

## With Broomy

Both plugins can be installed together, and each mount gets its own entry
in the saddle wedge. On 3840 and 3850 Broomy needs to be 1.0.15 or
later, on 3999 it needs 1.0.17, and on 4014 it needs 1.0.18. 1.0.15 runs on 3850 unchanged. Kliff keeps his speeder pose on the speeder and his
broom pose on Broomy. With both installed, the engine and the speeder's poses
follow the mount he is on from the moment he starts getting on, so the
engine stays quiet on Broomy even when he goes straight from one to the
other.

## Uninstalling

Delete the `SpeederBike` files from `bin64`. A save that has the speeder
still loads, and the speeder leaves the saddle wedge. If you save without the
plugin, that save loses the speeder, and putting the plugin back gives you a
new one.

## Known limits

- The saddle wedge is the only way to call the speeder.
- A call while falling brings Blackstar, as it does with a horse chosen.
- Some places refuse every summon, the Abyss Nexus among them. That is the
  game's own rule.
