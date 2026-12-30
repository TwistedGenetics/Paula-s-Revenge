# Drum Lab: export, bounce and stems

Scroll down the Drum Lab's page for **EXPORT**. It shows what will be made before it makes anything.

![EXPORT, with its plan](m_drum_export)
@ TO TRACKER | **TO TRACKER** writes ordinary notes and instruments. **AS AUDIO** makes sound.
@ EACH LANE ITS OWN TRACK | How the drums are shared out over tracks. Press to change.
@ 200,308 | What it needs. Here, six tracks and none are free, so nothing can be written yet.
@ ADD TRACKS | Adds the tracks it needs.
@ 720,566 | The notes it will write.

## To the tracker

| Choice | What you get |
|---|---|
| **EACH LANE ITS OWN TRACK** | Every drum on its own track. The most control in the mixer |
| **KICK + SNARE** | Kick and snare together on the cursor's track. The percussion on as few tracks after it as it fits on |
| **ALL ON ONE TRACK** | Everything on one track, only if it sounds exactly the same |

**KICK + SNARE** needs to know which lane is which. The key beside the lane's name says **KICK**, **SNARE** or **PERCUSSION**. A `?` means the app guessed from the sample's name: press it to correct it.

:::limits When it says no
One track plays one sound at a time. If a kick is still ringing when the snare comes, putting them on one track would cut it. The app says so and writes nothing. Then you can:
- shorten the kick with **DECAY** or **END**;
- give each lane its own track;
- or export **AS AUDIO**.

A roll that fades can be written out when each of its hits has a line of its own, such as 8 hits over 8 steps. Several fading hits inside one line can't be: no tracker command gives each its own level. The app says so. **AS AUDIO** always works.
:::

With **FOLLOW SONG GROOVE** on, the notes are written plain, and the song's **GROOVE** moves them. A roll on a line the groove moves can't be written that way: the app says so.

Export again without changing anything and the same instruments are used, so they don't pile up.

## As audio

- **A new instrument:** the pattern as one sample, ready to chop.
- **A WAV file** of the whole pattern.
- **A file for each lane:** stems, all the same length and lined up.
- **Only the soloed lanes.**

## Which should I use?

- Still writing? Leave it in the Drum Lab. One note changes everything.
- Want to chop it like a break? **AS AUDIO**, into a new instrument, then slice it.
- Want each drum on its own fader? **TO TRACKER**, each lane its own track.
