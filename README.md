# GTA Emotes

**Classic Emotes v0.4.1** for **GTA Vice City** and **GTA III** on PC.

**[Download v0.4.1 for both games (ZIP)](https://github.com/shawramaland/GTA-Emotes/releases/download/v0.4.1/GTA-Emotes-v0.4.1.zip)** · [Clean setup](#recommended-setup-for-clean-installations) · [Install](#install) · [Controls](#keys) · [Troubleshooting](#troubleshooting) · [Music](#your-own-songs)

Pick one of 157 dances and watch the street join in. Keep moving and pedestrians you pass can join the party too.

| GTA Vice City | GTA III |
| :---: | :---: |
| ![Tommy dancing with his crew between two cars outside Sunshine Autos](Pictures/vice-city.gif) | ![Claude dancing with nearby gang members in Liberty City](Pictures/gta-iii.gif) |

*Recorded in both games with [GTA Gang Wars](https://github.com/shawramaland/GTA-Gang-Wars). Emotes also works on its own.*

## Recommended Setup for Clean Installations

Use the **classic English Windows PC 1.0** release. Changing the menu language does not change the executable version. The Definitive Edition, mobile and console versions are unsupported.

Launch the unmodified game once, then close it. Right-click the game shortcut and choose **Open file location**. The game folder contains `gta-vc.exe` for Vice City or `gta3.exe` for GTA III. Back up your saves and any files you plan to replace.

### 1. Install one ASI loader (required)

If ASI mods already work, keep your loader. Otherwise, download [Ultimate ASI Loader for Win32 (x86)](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/Win32-latest/dinput8-Win32.zip), even on 64-bit Windows. Extract `dinput8.dll` beside the game executable. If that file already exists, check the [loader guide](https://github.com/ThirteenAG/Ultimate-ASI-Loader) before replacing it.

One ASI loader per game runs Gang Wars, Gore and Ragdolls, and Emotes, separately or together. You can run all three without CLEO or Mod Loader.

### 2. Add SilentPatch (recommended)

This optional patch fixes bugs in the original games. Download both ZIPs in the row for your game.

| Game | Executable | SilentPatch downloads |
| --- | --- | --- |
| Vice City | `gta-vc.exe` | [SilentPatch VC](https://github.com/CookiePLMonster/SilentPatch/releases/latest/download/SilentPatchVC.zip) + [DDraw](https://github.com/CookiePLMonster/SilentPatch/releases/latest/download/SilentPatchDDraw.zip) |
| GTA III | `gta3.exe` | [SilentPatch III](https://github.com/CookiePLMonster/SilentPatch/releases/latest/download/SilentPatchIII.zip) + [DDraw](https://github.com/CookiePLMonster/SilentPatch/releases/latest/download/SilentPatchDDraw.zip) |

Extract both ZIPs into the game folder. If you already have a `ddraw.dll`, check which mod uses it before replacing it. Launch the game to check that it starts, then close it. See the [SilentPatch setup guide](https://silentsblog.com/setup-instructions/) for help.

### 3. Check the character models

- **Vice City** works with the original characters.
- **GTA III** — **Dancing requires skinned models** for Claude and any pedestrians you want to join in. The original jointed models cannot dance.

For skinned GTA III characters, one option is [Skin and Bones 3.0](https://libertycity.net/files/gta-3/114469-skin-and-bones-v3.0-v2.0.html). Check whether your pack needs Mod Loader (step 4) before you install it. Follow the pack’s instructions for both [III_Anim.asi](https://github.com/aap/iii_anim) and the matching models. Test the pack before adding another mod.

### 4. Set up Mod Loader only if a model pack needs it

Skip this step if you’re using the original characters. For Mod Loader, use Ultimate ASI Loader from step 1. Download [Mod Loader (ZIP)](https://github.com/thelink2012/modloader/releases/latest/download/modloader.zip) and follow the [Vice City and GTA III instructions](https://github.com/thelink2012/modloader/blob/master/doc/readme/Readme.md#installing-mod-loader).

- Put `modloader.asi` in the game’s `scripts` folder. Create it if needed.
- Put the supplied `modloader` folder beside the game executable. Each replacement pack goes in its own subfolder there.

## Install

You’ll need an ASI loader for either game. GTA III also requires skinned characters to dance. See [clean setup](#recommended-setup-for-clean-installations) if you’re starting from scratch. Install and test one mod at a time.

1. [Download the mod ZIP](https://github.com/shawramaland/GTA-Emotes/releases/download/v0.4.1/GTA-Emotes-v0.4.1.zip) and choose **Extract All** in Windows.
2. Find `Install` inside the extracted files. Open the folder for your game.
3. Copy **everything inside that game folder** beside the executable. Leave the outer `Install` folder outside the game. If you own both games, repeat with the other folder.

| Open in the ZIP | Files to copy plus the two folders below | Put beside |
| --- | --- | --- |
| [Install/Vice City](Install/Vice%20City) | `ViceCityEmotes.asi`, `ViceCityEmotes.ini` | `gta-vc.exe` |
| [Install/GTA III](Install/GTA%20III) | `GTAIIIEmotes.asi`, `GTAIIIEmotes.ini` | `gta3.exe` |

**Also copy both folders** from the same game directory. Keep `EmoteDances` and `EmoteMusic` intact beside the plugin. Built-in tunes work immediately. To play your own songs, add MP3 or WAV files to `EmoteMusic`.

For example, in Vice City the same folder should contain `gta-vc.exe`, your loader, `ViceCityEmotes.asi` and `ViceCityEmotes.ini`, plus the two Emote folders. Install only one copy of each plugin.

### Check that it works

Stand on foot in free roam, outside a mission. Hold **B**, point at a dance or press 1 to 8, then release B. Scroll while holding B to change pages. Press **X** to stop everyone.

With [GTA Gang Wars v0.31 or newer](https://github.com/shawramaland/GTA-Gang-Wars), guards, workers, bodyguards and friendly gangs can join and return to their posts afterward. In GTA III, hostile gangs stay out of the party.

## Troubleshooting

- **Nothing happens.** Look for `ViceCityEmotes.log` or `GTAIIIEmotes.log` beside the ASI after launching. If the log is missing, check the loader, folder location, write access and logging settings. Enable file name extensions in Explorer to spot duplicate extensions.
- **Unsupported executable.** Check that the game is the original English PC 1.0 build.
- **The wheel will not open.** Check `Enabled=1` and `WheelKey=66` in the INI. Try on foot outside a mission.
- **The wheel opens but Claude stands still.** Check that Skin and Bones and compatible models are both installed.
- **Only three pages.** Check that `EmoteDances` contains 133 `.dance` files. Restart the game for all 157 dances across 20 pages.
- **The game closes on launch.** Move just this mod’s ASI outside the game folder, check for duplicate copies, and try the game with only the loader and one mod at a time.

**Updating or removing the mod** — Close the game. Keep backups outside its directory. Preserve your INI, custom dances and music when updating. To uninstall, remove only the files you added for this mod and restore your backups. Leave shared dependencies in place for other mods.

[Plain text installation guide](START-HERE.txt)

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
