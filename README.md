# GTA Emotes

Classic Emotes for GTA III and Vice City. Version 0.4.1.

![Vice City: Tommy and the street dancing](Pictures/vice-city.gif)

![GTA III: Claude and the street dancing](Pictures/gta-iii.gif)

*The dances of the mod on the characters of the games, drawn outside the game.*

Dancing for GTA III and Vice City (PC, 1.0 English). You dance, and the street dances with you.
It works alone and next to Classic Ragdolls and Classic War Zones.

## Install

Copy what is inside `Install/GTA III` or `Install/Vice City` next to the game's exe: the `.asi`, the `.ini` and the folders `EmoteMusic` and `EmoteDances`.
With War Zones, use v0.31 or newer: then the guards, workers, bodyguards and gangs on the street join in as well and go back to their places afterwards, and in GTA III gangs that do not like you stay out of it.

## What is new in v0.4.1

- Turning the pages with the mouse wheel does not switch weapons any more, and a click on the wheel does not hit anybody.

## What is new in v0.4

- 133 new dances from recordings of real people, 157 in all on 20 pages.
- They are files in the folder `EmoteDances`. Take one out and it is gone, put one in and it is there (start the game again).
- Every song has its own dance and every dance its own song. N brings the next song with its dance. `SongsHaveDances=0` mixes them freely.
- An INI from before keeps working.

## What is new in v0.3

- Plays a whole folder of songs with any name instead of one per dance, in random order.
- N is the next song, and the name of the song comes up on the screen.
- `SongFolder=` in the INI: one folder anywhere on the PC for both games. `Songs=0`: only the mod's own tunes.
- An INI from v0.1 or v0.2 keeps working. War Zones v0.31 fits as it is.

## What is new in v0.2

- 24 dances on three pages instead of 8, nine new tunes.
- The music stops when you stop, and the others finish one by one. (`PartyWithoutYou=1` brings the old way back.)
- You can walk and run while you dance. People you pass join in.
- X stops everything.
- Tommy's whole crew joins: guards at the doors, workers, men on patrol and your bodyguards.
- An INI from v0.1 keeps working.

## Keys

| Key | What it does |
|---|---|
| Hold **B** | Opens the wheel. Point with the mouse or press 1 to 8, let go to dance |
| Mouse wheel | Next or previous page while the wheel is open (also Page Up and Page Down) |
| **X** | Stops you, the music and everybody else |
| **N** | Next song and its dance, while you dance |
| Tap **B** | Stops you, the others finish. Another tap repeats your last dance |
| **Y** | Party on or off (while you dance or the wheel is open) |

1. Side Step, Robot, Hips, Disco, Jump, Twist, Chicken, Cossack
2. Runner, Sprinkler, Air Guitar, Headbanger, Can-Can, Hora, Shuffle, Salsa
3. Tornado, Worm, Breaker, Headspin, Backflip, Zombie, Gorilla, The Wave
4 to 20. Everything in `EmoteDances`, by name.

## Your own songs

Put as many MP3 or WAV files as you like into `EmoteMusic`, with any name. Folders in it work too.
A folder with `loop.wav`, and maybe `intro.wav`, is one song with the name of the folder: the intro plays once, then the loop repeats. A folder with only `intro.wav` plays once and the next song follows.
Every song gets a dance of its own, always the same one as long as the folders stay the same. The mod finds the beat, and everybody dances at the speed of the song.

- `Disco.mp3` in `EmoteMusic` always belongs to the Disco. The same goes for the other dances.
- `SongFolder=` in the INI adds one more folder anywhere on the PC.
- On a stream, a known song is still that artist's song. `Songs=0` plays only the tunes made for this mod. Two of them play melodies that are free for everybody: the galop by Jacques Offenbach (1858) for Can-Can, and the old tune of Hava Nagila for Hora.
- Songs are not part of this mod. Do not add other people's music when you share it.

## Good to know

- No dancing in missions, cutscenes and cars. Save games are never touched.
- If somebody gets hurt or the police come after you, the party is over at once.
- Mission characters, drivers and people who are busy are left alone.
- GTA III needs people with a skinned body (Skin and Bones with HD peds). The old jointed ones just stay as they are.
- Keyboard and mouse only for now.

## Credits

The idea of the wheel and the party mode comes from VI Emotes by skicarver522 (MIT). No code, animation or music was taken from it.
The recorded dances: the data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217. BVH conversion by Bruce Hahne. It is free for all uses, but the recordings may not be sold as such.
MinHook by Tsuda Kageyu (BSD), minimp3 by lieff (CC0).

## Works together with

- **GTA Gore and Ragdolls**: physical ragdolls, stumbling, wounds and blood
- **GTA Gang Wars**: gang wars, turf and gangs that live on the streets

Each mod also works alone.

## Licence

The mod is under the [MIT licence](LICENSE). MinHook and minimp3 keep their own licences. The recorded dances in `EmoteDances` come from the CMU database and follow its terms: free to use, but the recordings may not be sold as such.

This is a fan mod and has nothing to do with Rockstar Games.
