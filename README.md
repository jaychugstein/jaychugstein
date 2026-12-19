# POOM BOX

![POOM BOX on a POOM, smiling in front of a speaker](pictures/header.png)

**Meet your new party buddy. He has no ears and no microphone. He has never heard a song in his life. He literally feels the vibe, and he will out-dance you anyway.**

POOM BOX is a pair of sunglasses with a face behind them, and he lives in a [POOM](https://github.com/The-POOM/the_poom) handheld. Stand him up on your speaker, or right beside it, and play something with bass. He feels it through his feet, works out the beat all by himself, and dances.

![POOM BOX on a speaker, dancing](pictures/on-a-speaker.gif)

*Really him, on a real speaker. Flashing lights, obviously.*

**Version 0.7** · [Meet him](#meet-poom-box) · [How to use him](#how-to-use-him) · [How he feels music](#how-he-feels-music) · [Put him on your POOM](#put-him-on-your-poom)

## Meet POOM BOX

**Name:** POOM BOX. Like a boom box, but he's the one dancing.

**Job:** Party buddy. Head of nodding. The POOM isn't a screen with a little man on it. The POOM *is* his head.

**Loves:** Bass. Big bass. Standing on speakers. People who pick him up and dance.

**Dislikes:** Silence. Whoever just stopped the music. Being spun around, although he did see two of you.

**Says:** "CRANK UP THE BASS!" And that's about it. He only speaks up when he can't feel enough bass. He's here to dance, not to chat.

**Wears:** Classic shades for hip-hop, rock and country, shutters for house and trap, hearts for Latin and waltzes, and a robot visor for drum and bass. He picks one pair for a song and sticks with it. He takes this very seriously.

**Signature move:** The Poom Bop. Every fourth move, whether you asked for it or not.

**Dream:** A bigger subwoofer.

![Some of his faces](pictures/faces.png)

## How to use him

1. Open **THE GAMER** on the POOM, then **POOM BOX**.
2. **Stand him up** on top of your speaker, or right beside it on the same table or shelf. He's made to be standing, so everyone can see his face and the lights.
3. Play something with bass.

![The POOM BOX title screen, with dancing speakers and lights](pictures/poom-box.gif)

That's it. He does everything else by himself. If nothing happens, he'll tell you to crank it up, and he's usually right.

![POOM BOX dancing to house, rock and drum and bass](pictures/dancing.gif)

### Things to try

- **Pick him up and dance with him.** Bounce and he bounces. Sway slowly and he slow dances.
- **Spin around.** He'll regret it.
- **Put him back down.** He misses you straight away.
- **Knock on the table.** Somebody's home.
- **Turn him face down.** Bedtime.
- **Stop the music.** Go on. Look at his face.
- **Play a song with a big drop.** When the bass cuts out he holds his breath, the lights wind up, and then it all comes back at once.

### Buttons

You never need to press anything, but these are there:

| Button | What it does |
| --- | --- |
| Up | Lights: party, rainbow or off |
| Down | Shows what he's feeling: the bass, the speed and the rhythm |
| B, twice | Leave |

### Good spots for him

He can only dance to what reaches him. Standing on top of the speaker is best. Right beside it on a wooden table or shelf is great too. Thick carpet, a heavy stone counter, or a speaker on the other side of the room won't give him much. Press **down** and watch the bass graph while you move him around, and you'll find the sweet spot.

Headphones are just rude.

## How he feels music

When we say he feels the vibe, we mean it. Here's the surprising part: **the POOM has no microphone, and POOM BOX doesn't pretend it does.** He uses the motion chip, the same kind of part that tells a phone which way up it is. Bass shakes the speaker and the table, they shake the POOM, and the chip notices. Often that's less than a thousandth of the pull of gravity.

### 1. Feeling the table

The motion chip (an LSM6DS3TR-C) measures movement in three directions, **416 times a second**. It stores its readings by itself, and he collects them every frame, so no thump gets missed while he's busy drawing his face.

He keeps only the shaking between about **36 and 105 times a second**, which is where kick drums and bass live. Gravity, footsteps and your hands are mostly slower than that, so they're filtered out. He also learns how still "still" is where he's sitting.

### 2. Catching each thump

Next he looks for moments when that shaking suddenly grows. That's a thump. He nods to the very first ones straight away, before he has any idea what the song is.

### 3. Finding the beat

While he nods, he's doing sums. He remembers up to the last ten seconds of thumps and tries more than 200 speeds, from **60 to 180 beats a minute**. For each one, he folds the song over on itself, one bar on top of another. At the wrong speed it turns to mush. At the right speed the thumps stack up into a clear pattern.

He compares that pattern with **more than 40 rhythms he knows**, from four-on-the-floor to a country two-step. He also has a feel for where big thumps usually land: hardest on the one, then the three. Two good looks in a row and he's got it, often in two to five seconds.

### 4. Staying on it

He checks the beat about twice a second and nudges himself along, so he doesn't drift. He won't jump to a different beat unless it explains what he's feeling much better, several times running. But if his beat stops matching the bass that's playing now, he lets go of it, nods along to each thump, and works out the new one.

### 5. Dancing

The face and the dance are separate. He has **35 faces** and **14 dances**, and any face can go with any dance. Nodding and turning move the middle of his face further than the edges, so a flat screen looks like a round head. He starts moving early, so the bottom of each nod lands right on the beat. His eyebrows, glasses and mouth follow a moment later, because that's what loose things do.

He starts small and gets bigger as the song goes on. Every rhythm has its own dances and faces.

### 6. Knowing when you're holding him

- **Slow movement** from the motion chip tells him he's been picked up, and how you're bouncing or swaying. He finds *your* beat the same way you'd tap along to a song.
- **The turning sensor** in the same chip knows when you spin.
- **Gravity** tells him when he's face down.
- **One sharp jolt** while he's standing still means somebody knocked.

### 7. The lights

All nine lights follow the rhythm's own thumps. There are nine patterns: some chase round him, some swap sides, some flood him with a new colour on each beat, and one is a bass meter that shows what he really feels. The colours come from the whole rainbow and change every few beats, so it never looks the same for long. They get as bright as they can without asking too much of the battery.

### What he doesn't do

- **He doesn't listen or record.** There's no microphone, and he only feels low shaking. He can't make out words.
- **He doesn't use Wi-Fi or Bluetooth.** Nothing leaves the POOM.
- **He never makes a sound.** His own buzzer would shake the chip, and he'd end up dancing to himself.

### Where he gets fooled

He only feels the low end: no snares, no singing, no guitars. In computer tests with made-up bass lines from over 50 kinds of music, he was on the beat about nine times out of ten. House, hip-hop, rock, pop, reggae and country went best.

Salsa beats him, because its bass lands between the beats. Trap and very fast metal are hit or miss. So is calling rock "rock" when there's nothing but bass to go on. He has never once admitted this.

**The lights flash in time with the music, and you can't turn that down, only off.** If flashing lights are a problem for you, or for anyone nearby, press **up** until it says LIGHTS: OFF.

![POOM BOX being picked up, bounced, swayed, spun and put down](pictures/with-you.gif)

## Put him on your POOM

You need a Mac with the [POOM firmware](https://github.com/The-POOM/the_poom) in `~/esp/the_poom`, and ESP-IDF, the way the POOM's own instructions set it up. He was built with firmware 1.0.19.

1. Download the `PoomBox` zip, `poombox-build.sh` and `poombox-flash.sh` from [Releases](../../releases) into Downloads.
2. Open Terminal, paste this, and wait for **BUILD OK**:

   ```
   bash ~/Downloads/poombox-build.sh
   ```

3. Turn the POOM off. Plug the cable into the right-side port, then hold **A** while you turn it on.
4. Paste this, and wait for **FLASH OK**:

   ```
   bash ~/Downloads/poombox-flash.sh
   ```

5. Restart the POOM and open **THE GAMER**, then **POOM BOX**.

The build keeps any other apps you've added. If space is tight, it makes room by leaving out debug messages.

## For tinkerers

| File | What's in it |
| --- | --- |
| `poombox_core.c`, `poombox_core.h` | The whole app, apart from the hardware. It also runs on a computer, which is how he was tested |
| `pb_beat.inc` | Feeling the bass and finding the beat. The rhythms he knows are in `BOOK` |
| `pb_faces.inc` | His faces, his dances and how he changes glasses |
| `pb_draw.inc` | Drawing, including the trick that makes his head look round |
| `pb_show.inc` | What he does and when, the lights, the title, and the few things he says, in `SAY` |
| `menu_poombox.c` | The motion chip, screen, lights, buttons and save |

Want to teach him a rhythm? Add a row to `BOOK`: one digit for each step of the bar, with 9 for the biggest thump.

## Licence

MIT. See [LICENSE](LICENSE) and [CREDITS.md](CREDITS.md). Made by Jay Chugstein.

*No tables were harmed. One neck was.*
