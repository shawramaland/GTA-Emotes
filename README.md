# GTA Emotes

**Classic Emotes v0.4.1** for **GTA Vice City** and **GTA III** on PC.

Pick one of 157 dances and watch the street join in. Keep moving and pedestrians you pass can join the party too.

| GTA Vice City | GTA III |
| :---: | :---: |
| ![Tommy dancing with his crew between two cars outside Sunshine Autos](Pictures/vice-city.gif) | ![Claude dancing with nearby gang members in Liberty City](Pictures/gta-iii.gif) |

*Recorded in both games with [GTA Gang Wars](https://github.com/shawramaland/GTA-Gang-Wars). Emotes also works on its own.*

**[Download ZIP](https://github.com/shawramaland/GTA-Emotes/archive/refs/heads/main.zip)** · [Install](#install) · [Keys](#keys) · [Your own songs](#your-own-songs)

## Install

You need the **classic English PC 1.0** version of the game and a working **32-bit ASI loader**. Neither is included.

**GTA III** requires skinned character models for dancing, such as Skin and Bones with HD peds. The original jointed models cannot perform the dances.

1. Close the game, extract the ZIP and open the `Install` folder.
2. Choose your game in the table below. Back up any matching files, especially your settings and music.
3. Copy the **contents** of that game's folder into the directory containing the game executable. Keep `EmoteDances` and `EmoteMusic` as folders beside the `.asi` and `.ini`. If you play both games, repeat this step for the other game.
4. Start the game and go on foot outside a mission. Hold **B**, point at a dance and release **B**. Press **X** to stop everyone.

| Game | Copy from the ZIP | Plugin and settings | Place beside |
| --- | --- | --- | --- |
| Vice City | [Install/Vice City](Install/Vice%20City) | `ViceCityEmotes.asi` and `ViceCityEmotes.ini` | `gta-vc.exe` |
| GTA III | [Install/GTA III](Install/GTA%20III) | `GTAIIIEmotes.asi` and `GTAIIIEmotes.ini` | `gta3.exe` |

**Only three pages on the wheel?** Check that `EmoteDances` sits next to the plugin and contains 133 `.dance` files. Restart the game after copying them. Together with the 24 built-in dances, they fill 20 pages.

**Music is optional.** The public ZIP includes built-in tunes. Add your own MP3 or WAV files to `EmoteMusic` for custom songs.

**Using GTA Gang Wars?** Use v0.31 or newer so guards, workers, bodyguards and friendly gangs can join in and return to their posts afterward. In GTA III, hostile gangs stay out of the party.

**If the wheel won't open**, check `Enabled=1` and `WheelKey=66` in the game's Emotes INI. Look beside the plugin for `ViceCityEmotes.log` or `GTAIIIEmotes.log`. If no log appears with `Logging=1`, check that your ASI loader is working.

**To uninstall**, close the game, remove the Emotes files you added and restore any backups. Keep your own music and custom dances.

## Keys

| Key | What it does |
|---|---|
| Hold **B** | Opens the wheel. Point with the mouse or press 1 to 8, let go to dance |
| Mouse wheel | Next or previous page while the wheel is open (also Page Up and Page Down) |
| **X** | Stops you, the music and everybody else |
| **N** | Skip to the next custom song and its linked dance |
| Tap **B** | Stops you, the others finish. Another tap repeats your last dance |
| **Y** | Party on or off (while you dance or the wheel is open) |

1. Side Step, Robot, Hips, Disco, Jump, Twist, Chicken, Cossack
2. Runner, Sprinkler, Air Guitar, Headbanger, Can-Can, Hora, Shuffle, Salsa
3. Tornado, Worm, Breaker, Headspin, Backflip, Zombie, Gorilla, The Wave

Pages 4–20 list the dances in `EmoteDances` by name.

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
- Keyboard and mouse only for now.

## Version history

### What is new in v0.4.1

- Turning the pages with the mouse wheel does not switch weapons any more, and a click on the wheel does not hit anybody.

### What is new in v0.4

- 133 new dances from recordings of real people, 157 in all on 20 pages.
- They are files in the folder `EmoteDances`. Take one out and it is gone, put one in and it is there (start the game again).
- Every song has its own dance and every dance its own song. N brings the next song with its dance. `SongsHaveDances=0` mixes them freely.
- An INI from before keeps working.

### What is new in v0.3

- Plays a whole folder of songs with any name instead of one per dance, in random order.
- N is the next song, and the name of the song comes up on the screen.
- `SongFolder=` in the INI: one folder anywhere on the PC for both games. `Songs=0`: only the mod's own tunes.
- An INI from v0.1 or v0.2 keeps working. War Zones v0.31 fits as it is.

### What is new in v0.2

- 24 dances on three pages instead of 8, nine new tunes.
- The music stops when you stop, and the others finish one by one. (`PartyWithoutYou=1` brings the old way back.)
- You can walk and run while you dance. People you pass join in.
- X stops everything.
- Tommy's whole crew joins: guards at the doors, workers, men on patrol and your bodyguards.
- An INI from v0.1 keeps working.

## Credits

The idea of the wheel and the party mode comes from VI Emotes by skicarver522 (MIT). No code, animation or music was taken from it.
The recorded dances: the data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217. BVH conversion by Bruce Hahne. It is free for all uses, but the recordings may not be sold as such.
MinHook by Tsuda Kageyu (BSD), minimp3 by lieff (CC0).

## Works together with

- [**GTA Gore and Ragdolls**](https://github.com/shawramaland/GTA-Gore-Ragdolls) adds physical ragdolls, stumbling, wounds and blood
- [**GTA Gang Wars**](https://github.com/shawramaland/GTA-Gang-Wars) adds turf battles, patrols and crews around the city.

Each mod also works alone.

## Licence

The mod is under the [MIT licence](LICENSE). MinHook and minimp3 keep their own licences. The recorded dances in `EmoteDances` come from the CMU database and follow its terms: free to use, but the recordings may not be sold as such.

This is a fan mod and has nothing to do with Rockstar Games.
