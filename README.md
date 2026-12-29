# TamaPoke Duo

![Firmware](https://img.shields.io/badge/firmware-v1.1-8A2BE2)
![Board](https://img.shields.io/badge/board-ESP32--S3%20round%20AMOLED-E7352C)
![Code](https://img.shields.io/badge/code-MIT-blue)

TamaPoke Duo is a virtual pet for a round touchscreen the size of a watch face.
You hatch a Pokémon, feed it, train it, battle with it and one day say goodbye,
in real time, whether the screen is on or not.

The "Duo" is for two things this version is about: a second Pokémon can come out
to keep yours company, and two boards can battle each other wirelessly.

It runs on the **Waveshare ESP32-S3-Touch-AMOLED-1.75** and installs from a web
page, with nothing to set up on your computer:

**[Install TamaPoke Duo](https://megalag16.github.io/TamaPoke-Duo/)** (Chrome or Edge on a computer)

| Your Pokémon | With a friend visiting | Thirty mini games | Out in the wild |
|---|---|---|---|
| <img src="docs/screens/main.png" width="200"> | <img src="docs/screens/friend.png" width="200"> | <img src="docs/screens/mini.png" width="200"> | <img src="docs/screens/wild.png" width="200"> |

## Contents

- [What is new in 1.1](#what-is-new-in-11)
- [What is new in Duo](#what-is-new-in-duo)
- [What you need](#what-you-need)
- [Installing](#installing)
- [Updating](#updating)
- [How to play](#how-to-play)
- [Game guide](#game-guide)
- [When something is wrong](#when-something-is-wrong)
- [For developers](#for-developers)
- [Where this comes from](#where-this-comes-from)
- [Licence](#licence)

## What is new in 1.1

- **Seventeen more mini games**, seven of them played with claps, blowing or shouting, and
  hurdles that go on until you lose.
- **Clap to call your Pokémon** on the main screen.
- **A step counter.** Carry the board and your walks earn XP, joy and finds.
- **Daily missions**: three small tasks a day.
- **SWAP**: bring any Pokémon from your party back out, as often as you like.
- **Easier care**: the bars drop more slowly, and an energy drink helps between naps.
- **XP, mastery and stars**: playing raises the level, and training goes on after the maximum.
- **Stay together** after the farewell is ready, for as long as you want.
- **Safer saves**: spare copies in the board and on the card, and a backup button on the
  install page.
- **Longer battery life**, a clock that never needs Wi-Fi, and NEW GAME in SETTINGS.

The first update from 1.0 changes how the board's storage is divided. Your save stays where
it is, but [save a copy first](#updating).

## What is new in Duo

TamaPoke Duo is built on [DylanPDao's TamaPoke](https://github.com/DylanPDao/TamaPoke),
which is itself built on [the original by Quique Tortosa](https://github.com/socquique/TamaPoke).
This is what Duo adds:

- **A visiting friend.** Invite a Pokémon from your party or box onto the main
  screen. The two play, nap and spar together, and become friends over time.
- **Thirty mini games**, some for training and some just for fun. Seven of them listen to
  you clap, blow or shout.
- **Call your Pokémon** with a clap on the main screen.
- **Wild battles** against Pokémon from the region you are playing in.
- **Volume on the BOOT button**, on every screen.
- **SAVE in the menu**, which checks that the save was really stored.
- **New scenery**: six places at four times of day on the main screen, new battle
  backgrounds, and scenes for the training games.
- **Smoother and quicker**: faster drawing, screens that slide, and buttons that
  react as soon as they are touched.
- **RUN asks first**, so a slip of the finger no longer ends a battle.
- **Fixes**: LAN battles no longer drop while you are both choosing a move, evolutions are
  no longer lost after a restart, battle sound no longer stutters, and losing one
  Pokémon after a switch no longer ends a battle you could still win.

## What you need

- **The board**: [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75).
  The 1.75**C** is a different board. If you plan to use the 3D-printed case, avoid
  the "-B" version, whose own case does not fit inside it.
- **A microSD card** for the sprites. The board formats it if needed.
- **A USB-C cable that carries data.** Charge-only cables are a common cause of trouble.
- **A computer with Chrome or Edge**, for installing.
- Optional: a small speaker for the board's connector, a battery, a second board for
  LAN battles, and the [3D-printed Pokéball case](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi).

## Installing

1. Plug the board into your computer and open the
   **[install page](https://megalag16.github.io/TamaPoke-Duo/)** in Chrome or Edge.
2. **Is the board new?** It will not show up until you put it in download mode:
   hold **BOOT**, tap **RESET**, then let go of BOOT. The screen does not change.
3. Press **Install TamaPoke Duo**, pick the board's port and wait about a minute.
4. Close the install window, put the microSD card in, press **Connect board** and
   choose a region. Its sprites are copied over USB, which takes 10 to 15 minutes for
   Kanto. One region is enough to start, and you can add others later.
5. Restart the board with the PWR button, pick a region and choose your starter.

Regions without sprites on the card stay locked, and unlock as soon as you add them.

## Updating

Open the install page and install again. When it offers **Erase device**, **leave the
box unticked** and press Next. Your Pokémon, party, Pokédex and badges are kept. If you
tick it, they are deleted for good. The sprites on the card stay either way.

- Coming from the original TamaPoke fork or an earlier test version of this one? Your
  save carries over in the same way, and so does your sprite card.
- **Update both boards** if you play LAN battles. Boards on different versions may not
  be able to play each other.
- The install page has a button that saves a copy of your game on your computer, and one
  that puts it back. It works with Duo 1.0 too, so use it before you update.
- With a microSD card in, the game keeps copies on it by itself: the last three hours you
  played and one for each day of the week. The install page lists them.
- If the board loses all power, the clock goes on from your last save and asks you for the
  time. No Wi-Fi is needed for anything.

## How to play

### Buttons and gestures

| On the main screen | |
|---|---|
| Tap your Pokémon | pet it |
| Tap its name | open the menu |
| Swipe up | its card: profile, stats, moves and progress |
| Swipe down | your trainer card: badges and medals |
| Swipe left | gyms and LAN battles |
| Swipe right | your party and box |
| Hold your Pokémon for 3 seconds | release it (it asks first) |

| Side buttons | |
|---|---|
| BOOT, short press | volume up |
| BOOT, hold | volume down |
| PWR, short press | screen on or off. Two quick taps on the glass also turn it on |
| PWR, hold 4 seconds | power off. Time still passes |

Swiping also takes you back out of most screens.

The four buttons at the bottom are **food**, **light** (sleep and wake), **bath** and
**training**. Mini games are under training. The **menu** has STATS, POKEDEX, WILD
BATTLE, SAVE, SETTINGS and RETIRE. Settings holds the clock, sound, volume and
language: English, Spanish, French, German, Italian and Portuguese.

| Menu | Training | Gyms | Party |
|---|---|---|---|
| <img src="docs/screens/menu.png" width="200"> | <img src="docs/screens/train.png" width="200"> | <img src="docs/screens/gympick.png" width="200"> | <img src="docs/screens/party.png" width="200"> |

### Your first days

1. Tap the egg three times, or wait three minutes, and it hatches.
2. Keep an eye on the four bars: **FOOD**, **JOY**, **ENE** (energy) and **HYG**
   (hygiene). Feed it, play with it, let it sleep and give it baths.
3. Set the clock in SETTINGS, so that day, night and bedtime match yours.
4. It gains a level every hour. When it is ready to evolve, a red button appears.
   Tap it to watch.
5. After three days in its final form you can say goodbye. It joins your party, and
   the next egg is a luckier one.

### Inviting a friend

You need a Pokémon in your party or box, so this starts after your first goodbye.

1. Swipe right, tap a Pokémon and press **INVITE**. To invite one from the box, the
   party needs a free slot.
2. Tap the **heart button** on the main screen to play together, have a training
   battle or send your friend home.

A friend needs no care, costs your Pokémon no energy and cannot be lost. See
[the visiting friend](#the-visiting-friend) for what it brings.

### Wild battles

Open the menu and choose **WILD BATTLE**. You meet a Pokémon from your current region
at about your level. It is only a battle: wild Pokémon cannot be caught and do not
count for the Pokédex.

### Battling another board

1. On both boards, swipe left and press **LAN BATTLE**.
2. Press **HOST** on one board and **JOIN** on the other. Each of you picks a team.
3. When the boards have found each other, press **FIGHT**.

No Wi-Fi network is needed: the boards talk to each other directly.

| Finding a rival | The fight | Choosing a move | Run asks first |
|---|---|---|---|
| <img src="docs/screens/lanready.png" width="200"> | <img src="docs/screens/btlmenu.png" width="200"> | <img src="docs/screens/btlmoves.png" width="200"> | <img src="docs/screens/btlrun.png" width="200"> |

## Game guide

The numbers here come from the code.

### Time and levels

- One real minute is one minute in the game, and every hour is one level, up to 100.
- Playing earns **XP** on top: 60 XP are one more level, up to 600 XP (10 levels) a day.
  Training gives up to 20 XP, a mini game up to 15, a wild win 20, and a gym win 40, or 60 on hard.
- The farewell goes by age, not by level: three days, however much you play.
- Time passes with the board switched off too, for up to two weeks.
- With the screen off, your Pokémon goes to sleep by itself between midnight and 6 AM,
  and stays asleep until you turn the screen back on.

### Needs

Each bar goes from 0 to 100. This is how long a full one lasts while your Pokémon is awake:

| Bar | Lasts | Faster when |
|---|---|---|
| FOOD | 3 hours | |
| JOY | 5 hours | twice as fast if FOOD or HYG is under 30, three times if both are |
| ENE | 100 minutes | twice as fast if it is overweight |
| HYG | about 3 hours | each mess on screen adds a quarter. One comes about every 45 minutes, three at most |

- **Screen off** (press PWR) or **switched off**: everything drops at half speed and stops at 20.
- On the battery the screen turns off by itself after five minutes.
- **Asleep**: energy comes back at 6 a minute, and the other bars drop slowly and never to zero.

Letting any bar fall to 10 is a **slip-up**, which delays evolution by a level. If all four
stay at zero for an hour with the screen on, your Pokémon may run away.

| Care | Effect |
|---|---|
| Berry | FOOD +25. The favourite flavour gives FOOD +35, JOY +10 and ENE +5 |
| Candy | FOOD +10, JOY +12, and weight +12 |
| Energy drink | ENE +30, three a day, plus the ones you earn by [walking](#walking) |
| Bath | clears the poops, HYG back to 100 |
| Petting | JOY +5 |

### Walking

The board counts your steps while it is on, with the screen on or off. Carry it in a
pocket. It does not count while it is powered off.

| Steps | What you get |
|---|---|
| every 250 | 5 XP, within the daily limit, and JOY +2 |
| every 1,000 | your Pokémon finds something: a berry or a wild Pokémon |
| 3,000 in a day | an extra energy drink, kept until you use it |

A round button at the top right of the main screen shows how many finds are waiting, up to
three of each. A berry gives as much as its favourite one. Fighting a found wild
Pokémon costs no energy. Today's steps are on the progress page of its card.

A walk starts counting after eight steps in a row, and those eight are included.

### Training

| Game | Trains | Per round |
|---|---|---|
| Punching bag | Strength | up to 18 |
| Speed targets | Speed | up to 18 |
| Ball game | Defense | up to 18, and JOY |

Defense also grows on its own, by 1 for every hour your Pokémon is well.

Each Pokémon has a talent (IV) for each stat, which sets its maximum between 77 and 100.
The last 20 points before it go at half speed. After that:

- **Mastery**: 20 more points raise the talent by one, and the maximum with it, up to 100.
- **Stars**: at 100, every 100 points earn a star, five for each stat. They are for show and
  change nothing in battle.

### Mini games

They are behind the **MINI GAMES** button in the training screen, on five pages.

| Game | What you do | Reward |
|---|---|---|
| Pattern | repeat the growing sequence | joy |
| Berries | catch the falling berries | Defense |
| Who's it | name the Pokémon from its silhouette | joy |
| Rhythm | tap the circles in time with the music | Strength |
| Maze | tilt the board to roll the ball to the middle | Defense |
| Hurdles | tap to hop, hold to jump high; it gets faster until you lose three hearts | Speed |
| Fishing | tap when it bites, then hold to reel it in | Defense |
| Pairs | find the matching cards | joy |
| Surfing | tilt to steer between the rocks | Speed |
| Rocks | rub the rock away to find what is inside | Strength |
| Toss | flick the ball at the target | Strength |
| Slots | ten play coins a round, none kept | joy |
| Diglett | tap the Digletts, but not the ones in a helmet | Speed |
| Cave | clap to light the maze for a moment, but Zubat hear it too | Speed |
| Ember | blow gently to grow a fire without blowing it out | Defense |
| Boards | shout when the marker is in the middle | Strength |
| Tug | shout on the beat of the drum | Strength |
| Potato | clap to throw the bomb back | Strength |
| Roar | roar louder than your rival | Strength |
| Boulders | clap once to punch left, twice to punch right | Strength |
| Pinball | tap left or right to flip | Strength |
| Flip | flip the cards worth 2 and 3, and stop before a Voltorb | joy |
| Stack | drop Snorlax on Snorlax | Defense |
| Safari | take pictures when they pose | joy |
| Slice | swipe through the berries, not the Voltorb | Strength |
| Flight | tap to flap through the gaps | Speed |
| Ditto | find the one that is not quite right | joy |
| Shells | follow the ball under the moving Shellder | Defense |
| Wires | turn the pieces until everything is lit | joy |
| Bricks | tilt to move the paddle and break the wall | Speed |

A round gives at most 9 points to a stat. In the maze, surfing and bricks, the first game on
each board asks you to tilt it right once, so that it learns which way is up. If the
motion sensor does not answer, you steer with your finger. To leave a game early, swipe
down (in Rocks, start from the very edge). You keep what you earned.

**The microphones.** The games with clapping, blowing and shouting first listen to your
room for a second. The game itself is silent while you play them. Nothing is recorded: the
sound is turned into one number, how loud it is, and forgotten.

**Calling your Pokémon.** Clap on the main screen and it looks up. Clap again and it runs
over. It does not listen while the screen is off, while your Pokémon sleeps or while a
friend is visiting. The microphone button in SET TIME turns this off.

| Fishing | Surfing | Maze | Hurdles |
|---|---|---|---|
| <img src="docs/screens/mini6.png" width="200"> | <img src="docs/screens/mini8.png" width="200"> | <img src="docs/screens/mini4.png" width="200"> | <img src="docs/screens/mini5.png" width="200"> |

| Rocks | Slots | Diglett | Who's it |
|---|---|---|---|
| <img src="docs/screens/mini9.png" width="200"> | <img src="docs/screens/mini11.png" width="200"> | <img src="docs/screens/mini12.png" width="200"> | <img src="docs/screens/mini2.png" width="200"> |

### The visiting friend

- **Joy** goes up by 1 a minute instead of down, for up to 30 points a day and to no
  more than 80. After that it drops at half speed.
- **Training** gives 1 extra point if the friend's level is higher than your Pokémon's, 2 if it is
  15 levels higher, and 3 at 30 levels.
- **Friendship** starts at 30 and grows by up to 10 a day, or 15 for Pokémon of the same
  type or family. It only falls while your own Pokémon is hungry or dirty during a visit.

| Friendship | What they do |
|---|---|
| under 15 | they do not get on, and start one battle a day |
| 40 | play ball and share berries |
| 60 | nap together, and the friend stays the night |
| 100 | dance |

**Training battles** run by themselves in about 20 seconds. Winning gives 3 points to a
random stat and losing gives 1. Three a day count. In a battle between two that do not get
on, winning gives 3 points, losing costs 10 joy, and friendship goes up to 20 either way.

### Battles

Battles are turn-based, with up to four moves for each Pokémon, all 18 types, critical
hits, status problems and the bonus for moves of its own type. Moves are learned by level, and from level
40 you can also choose TMs on the card's MOVES page.

**Gyms.** Seven regions (Kanto, Johto, Hoenn, Sinnoh, Unova, Kalos and Alola), each with
eight leaders, an Elite Four and a champion, on easy and hard. Alola has no gyms, so its
trial captains and kahunas take their place. Beating one leader opens the next. Your team is held to
the level of the leader's strongest Pokémon, and hard mode also limits its size.

A win trains a random stat of your current Pokémon, if it fought: 3 to 5 points on easy
and 6 to 10 on hard, and more for later leaders.

**Wild battles** cost 5 energy, and need at least 15 to start. Opponents are from 3 levels
below yours to 1 above. Legendaries are rare, and only appear from level 50. Winning
gives 1 point to a random stat. Losing or running costs nothing more.

### Eggs and evolution

- Every egg has a rarity. A goodbye makes rare ones likelier, and so do your daily streak
  and your bond. Legendaries appear once you have 25 Pokémon in the Pokédex.
- About 1 egg in 48 is shiny, 1 in 24 after a goodbye, and 1 in 8 at the very best.
- The button under an egg chooses its region. You can change it freely, but the rarity
  stays the same.
- Every Pokémon hatches with its own talents (IVs, from 8 to 31), which set how strong it is and
  how far each stat can be trained.
- To evolve, it must reach the right level with every bar at 40 or more. Slip-ups add to
  that level. You can also say no, and it will ask again.
- Eevee evolves into one of its eight forms that you do not have yet.
- The Pokédex has 809 entries, Kanto to Alola. Nineteen have no artwork and never hatch.

### Goodbyes

| | When | What happens |
|---|---|---|
| Farewell | final form and at least three days old | joins your party, and blesses the next egg |
| Release | hold it for 3 seconds | joins your party, and the next egg is a normal one |
| Retire | any time, from the menu | before it has earned its farewell, it is gone for good and the next Pokémon evolves a day later. After that, it is the same as a farewell |
| Running away | every bar at zero for an hour | a button appears. Any care stops it. If it leaves, it is gone and the next egg is a common one |

The party holds 6 and the box holds 18. Pokémon there stop ageing and keep their level, moves and
training.

### Trading places

Swipe right, tap a Pokémon in your party and tap SWAP. It comes out, and the one that was
out rests in its place. You can swap as often as you like.

- A resting Pokémon needs nothing and does not age. It goes on exactly where it left off,
  so its three days towards the farewell only count while it is out.
- One that has already said goodbye or been released is grown up: its level is final. It can still be cared
  for, trained and taken into battle.
- To get a new egg while a grown-up one is out, hold it for 3 seconds and release it. It
  goes back to your party.

### Daily missions

The list button on the left of the main screen shows three small tasks: one of care, one of
play and one of battle. New ones come at midnight. Each pays 20 XP, and doing all three
pays 40 more. A Pokémon whose level is final gets training points instead.

### Streak, bond and medals

Caring for your Pokémon every day builds your **streak**. Petting, feeding and training
build its **bond**. Both improve the next egg. There are eight **medals** to
earn with each Pokémon. They are on your trainer card.

## When something is wrong

| Problem | Try this |
|---|---|
| The board is not in the list of ports | hold BOOT, tap RESET, let go of BOOT. Then try another cable, plugged straight into the computer |
| "Connect board" fails | close the install window first. Only one program can use the port |
| Pokémon show up as numbers | that region's sprites are not on the card. Load them from the install page |
| No sound | check SND ON in SETTINGS, then press BOOT a few times |
| It seems very quiet | press BOOT to turn it up. Level 1 is made to be really quiet |
| Tilting does nothing in the maze | leave the game and start it again. If that fails, hold PWR for 4 seconds to power off, then turn it back on |
| The boards do not find each other | install the same version on both, and put them close together |

Everyday actions are saved a few seconds after your last touch. Before you cut the power,
use **SAVE** in the menu. It shows SAVED! once the save has been read back.

## For developers

### Building the firmware

You need the ESP32 core for Arduino and three libraries: **GFX Library for Arduino**
(moononournation), **SensorLib** and **XPowersLib** (both by Lewis He). Release 1.1 was
built with ESP32 core 3.3.11.

In the Arduino IDE choose **ESP32S3 Dev Module**, Flash Size **16MB**, PSRAM **OPI PSRAM**,
Partition Scheme **Custom** (it uses `partitions.csv`) and USB CDC On Boot **Enabled**. Or:

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=custom"
arduino-cli compile --fqbn "$FQBN" .
arduino-cli upload -p YOUR_PORT --fqbn "$FQBN" .
```

The folder must be named `TamaPoke-Duo`, like the sketch. If you downloaded a ZIP from
GitHub, rename `TamaPoke-Duo-main` first.

### Publishing a new version

1. Change `FW_VERSION` in `TamaPoke-Duo.ino`, and the badge at the top of this page.
2. Run `bash tools/build_web.sh`. It builds the firmware, puts it in `docs/`, and stops if
   the installer could erase a save.
3. Push. GitHub Pages serves the install page from the `docs` folder of `main`.

To try the page on your own computer, run `python3 -m http.server 8000` in `docs` and open
`http://localhost:8000`.

**Sprite packs.** The seven `sprites-….pak` files, one per region, are in `docs/`, and the
install page loads them from there. They come to about 240 MB, so cloning takes a while.
If one is missing, the page falls back to
[DylanPDao's site](https://dylanpdao.github.io/TamaPoke/web/). The packs were made for that
version of TamaPoke from PMD SpriteCollab artwork, for non-commercial use only.

### Emulator and tests

`tools/emu/` runs the real firmware in a window on macOS or Linux, with only the hardware
replaced. It needs SDL2.

```bash
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2 --fast 60    # an hour passes every minute
bash tools/emu/tests/run.sh                   # the tests, which need the sprites
bash tools/make_screens.sh                    # the pictures on this page
```

More in [`tools/emu/README.md`](tools/emu/README.md).

### Making the sprites yourself

```bash
python3 tools/pack_pmd.py       # download and convert the sprites
python3 tools/make_thumbs.py    # the small Pokédex pictures
python3 tools/send_sd.py        # send them to the board over USB (macOS)
python3 tools/pack_bundle.py    # or make the packs for the install page
```

### Serial console

At 115200 baud. The most useful commands:

| Command | |
|---|---|
| `EXPORT` | prints the whole save as text. Paste it back to restore it |
| `SAVE` | saves now |
| `STATS` | everything about the current Pokémon |
| `HEALTH` | uptime, memory and sound gaps |
| `VER`, `COPIES`, `COPYUSE <name>` | used by the install page: version, the copies on the card, restore one |
| `TIME <epoch>` | sets the date and time and keeps the streak |
| `RTCSET <epoch>` | sets the clock |
| `WIPE` | deletes the save and starts over |

### Where things are

| | |
|---|---|
| `TamaPoke-Duo.ino` | the screens, touch, gestures and serial console |
| `pet`, `party`, `friends` | the rules: needs, evolution, eggs, party and box, visiting friend |
| `battle`, `moves.h`, `trainers.h`, `dex.h` | battles and their data |
| `link`, `linknow` | LAN battles |
| `minigames`, `minigames2` to `minigames6`, `tilt.h`, `imu` | mini games and the motion sensor |
| `micin`, `mic.h` | the microphones |
| `visit` | drawing the visiting friend |
| `display`, `uitouch.h` | the panel and touch |
| `audio`, `audioseq`, `gbsynth`, `music.h` | sound |
| `docs/` | the install page, the firmware and sprite packs it installs, and the pictures on this page |
| `tools/` | art, data and build scripts |
| `CLAUDE.md` | detailed development notes |

## Where this comes from

- **[TamaPoke](https://github.com/socquique/TamaPoke)** by **Quique Tortosa** is the original: the
  firmware, the sprite tools, the six languages and the web installer.
- **[DylanPDao's fork](https://github.com/DylanPDao/TamaPoke)** added the battle system,
  gyms, party and box, LAN battles and the regions beyond Kanto.
- **TamaPoke Duo** continues from there.

Sprites are by the artists of [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab).
Species data comes from [PokéAPI](https://pokeapi.co). Gym badges are by Stephen Griffiths
(CC BY 3.0) and MarillTachiquin. The full list is in [`CREDITS.md`](CREDITS.md).

## Licence

- **Code**: [MIT](LICENSE), © 2026 Quique Tortosa.
- **Sprites**: CC BY-NC 4.0, for non-commercial use only.
- **3D-printed case**: a remix of ["Pokeball" by yoyothechicken](https://makerworld.com/es/models/839922-pokeball),
  CC BY-NC-SA.
- **Trainer avatars**: Nintendo / Game Freak artwork, not covered by any of these licences.
  See [`CREDITS.md`](CREDITS.md).

TamaPoke Duo is an unofficial, non-commercial fan project. It is not affiliated with or
endorsed by Nintendo, Game Freak or The Pokémon Company, who own Pokémon.
