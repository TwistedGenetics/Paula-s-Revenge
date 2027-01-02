# PW.21: Jamie's one walkthrough
Everything that is still open, from PW.19, PW.20 and PW.21. Also a page to tick, with a comments field per check; it replaces the PW.20 page. What he accepted before isn't in it.

### 0. Get ready
This page has everything that is still open, from PW.19, PW.20 and PW.21. Nothing you have accepted is in it. Most checks take two or three minutes. Do a few at a time, in any order, while you work.

- [ ] Keep your **RC1** and **PW.20** disk images. They are the way back.
- [ ] Duplicate a song and test on the copy.
- [ ] Sign in to GitHub, then download PW.21.
- [ ] Open the zip, then the disk image. Drag **Twisted Tracker** onto **Applications** and choose **Replace**.
- [ ] In the app, open the **☰** menu and choose **About Twisted Tracker**.

**It passes when:** The app opens, and About says 1.01.0-pw.21.

**Result:** Passed / Problem / Skipped  
**Comment:**

## New in PW.21

### 1. Save a song with a stretched sample
Work on your copy. Load a break or loop into an instrument. This is the important one: PW.20 and earlier refused to save such a song.

- [ ] In **PARAMS**, switch on **BEAT SYNC** and then **KEEP PITCH**. Change **LINES** or **SEMI** until it sounds stretched.
- [ ] Save the song under a new name. Save it again.
- [ ] In the **☰** menu, choose **Collect All & Save...** and finish it.
- [ ] Quit, open the app again and load the song. Play it.

**It passes when:** Every save works, with no warning. The sample is still stretched and sounds the same.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 2. Your songs sound the same
Use two or three songs that have built-in synths.

- [ ] Open each one and play it.

**It passes when:** They sound as they always did.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 3. Bass hits and rolls
Load **SUB** or **REESE** (**LOAD**, **BUILT-IN SYNTH**). Put it on a track with a note on every second line, and an **R02** roll on one of them.

- [ ] Play it and listen to the start of each note.
- [ ] In **EDIT**, set **OSC PHASE** to **RESTART** and **ENV START** to **FROM ZERO**.
- [ ] Play it again on headphones.

**It passes when:** Every hit and every step of the roll starts the same, punchy and without clicks.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 4. Notes that flow
Load **PAD** or **MORPH** (**LOAD**, **BUILT-IN SYNTH**). Put it on a track with a new note every 8 lines and a slow **ATTACK**.

- [ ] Play it with **ENV START** on **AS NOW**, then on **LEGATO**.
- [ ] Put an **OFF** and a gap before one note.

**It passes when:** On LEGATO the sound carries on from note to note without swelling in again. After the gap it swells in as before.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 5. Fast rolls on PAD
PAD is a built-in synth: **LOAD**, **BUILT-IN SYNTH**, **PAD**, then **EDIT**. Pick a bright **PAD** preset with a long **RELEASE**. Write a run of fast notes, more than 12.

- [ ] Play it with **STEAL** on **AS NOW**. It is on the **SPACE** tab, in the **OUTPUT** box.
- [ ] Set **STEAL** to **FADE** and play it again.

**It passes when:** FADE takes the clicks out of the run. The start of each new note is as sharp as before.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 6. Automate a switch
Use the bass from check 3, with **ENV START** back on **AS NOW**.

- [ ] Right-click **ENV START** and choose **AUTOMATE**.
- [ ] Put one point at the top line and a higher one halfway down the block.
- [ ] Play the block, then save and read what saving says.
- [ ] Load the song again.

**It passes when:** The sound changes halfway, with the first new note. Saving said the song won't open in PW.20 or earlier, and the lane is still there.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 7. GRANULAR in a small window
GRANULAR is a built-in synth. Pick an empty instrument, press **LOAD**, choose **BUILT-IN SYNTH**, then **GRANULAR**. Press **EDIT**. If the modulation panel at the bottom is folded up, press the **+** at its right end.

- [ ] Leave full screen (**Ctrl+Cmd+F**), then drag a corner of the window in until it stops.
- [ ] Go through its tabs: **GRAINS**, **LFOS + FILTER** and **AMP + FX**.
- [ ] Make the window large again.

**It passes when:** Every dial and name can be read and used, at both sizes.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 8. MIX while the song plays
Put a break on track 3 of a song, with a long delay on the instrument (**INSTR FX**).

- [ ] Move to an empty track and open **BREAK LAB**.
- [ ] Play the song and press **PREVIEW** with **MIX** on. Read the line beside **PATTERN PREVIEW**.
- [ ] Stop the song and press **PREVIEW** again, then stop it while the delay rings.

**It passes when:** Track 3 sounds as it did before, and the page says the preview is heard through it. The delay rings out where it was, without a jump or a click.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 9. The pattern's columns line up
Go to the tracker page.

- [ ] In the **BLOCK** panel, open **VIEW** and try each one.
- [ ] Try **Cmd+Option+1** to **4**.
- [ ] Move the cursor across the two FX columns and type a command.

**It passes when:** Dots, characters and the cursor line up in every view.

**Result:** Passed / Problem / Skipped  
**Comment:**

## Still open from PW.20

### 10. Load four samples
Load your break into an instrument and pick it. You need two kicks and two snares.

- [ ] Press **Cmd+6** for **BREAK LAB**, then open the **LAYER** tab.
- [ ] Press **BROWSE** on **KICK 1**, **KICK 2**, **SNARE 1** and **SNARE 2**, and load one in each.
- [ ] Press **PREVIEW**.
- [ ] On one slot change **VOLUME**, **COARSE**, **DECAY** and **FILTER**. Try **M** and **S**.

**It passes when:** Your kicks and snares sound under the break's own. Each change is heard at once, and only on its own slot.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 11. The layers follow the notes
Go to an empty track on your copy.

- [ ] In **BREAK LAB**, press **CHOP HERE** and play the block.
- [ ] In the tracker, move a kick note and copy a snare note.
- [ ] Back in **BREAK LAB**, apply a roll in **PATTERN** and a groove in **GROOVE**.
- [ ] In **LAYER**, turn **ALIGN** on the kick a little later, then earlier.

**It passes when:** The layers go with their notes, rolls and groove. No extra notes appear. ALIGN moves only the layer.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 12. The whole break from one note
Load the break into an **empty** instrument and give it a kick and a snare in **LAYER**. Don't cut it up.

- [ ] In the tracker, write one **C-3** and play the block.
- [ ] Write it higher, for example **G-3**.
- [ ] Put **U01** beside the note.

**It passes when:** Each kick and snare has its layer, tight on the hit, at both speeds. With U01 the break runs backwards and the layers still land on its hits, played forwards.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 13. Long samples and clicks
Use a long sample in one slot, such as an open 808 kick. Listen on headphones.

- [ ] Set **MODE** to **ONE SHOT**, then to **GATED**.
- [ ] While it plays, take a sample out with **×** and load another.
- [ ] Press **M** on and off a few times. Stop in the middle of a long layer.

**It passes when:** ONE SHOT rings on over the next hits, GATED stops with its hit. The hits are sharp, and nothing clicks.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 14. DRY against MIX
Put an AU or VST effect you know on that track in the **MIXER**.

- [ ] Press **PREVIEW** with **MIX** on, then **DRY**, then **MIX**.
- [ ] Play the song and change the tempo while the preview plays.

**It passes when:** DRY is without the effect, MIX has it. MIX stays in time with the song.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 15. Keep a layered break
Work on your copy.

- [ ] Save the song, quit, open the app and load it again.
- [ ] Save the layered instrument as a file and load it into an empty slot.
- [ ] In **BREAK LAB**, press **SAVE NEW** once with **KEEP THEM LIVE** and once with **BAKE THEM IN**.

**It passes when:** The song and the instrument come back with all their layers. The live copy sounds exactly the same, the baked one close to it.

**Result:** Passed / Problem / Skipped  
**Comment:**

## Still open from PW.19

### 16. Find and change the hits
Pick your break and open **BREAK LAB**, the **SLICE** tab.

- [ ] Look at the letters on the wave: K, S, H and O. Click a few slices.
- [ ] On one slice turn **PITCH**, **STRETCH** and **FILTER**.
- [ ] Open **LENGTH** and try **1/8T** and **1/8D**.
- [ ] Press **RESET ALL**.

**It passes when:** The hits are named right, or nearly. You hear every change, each length lasts as long as its name says, and RESET ALL brings the break back.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 17. Write beats and take a groove
Look at **PATTERN PREVIEW**, under the wave, and press **PREVIEW**.

- [ ] Pick a **STYLE** and press **WRITE BEAT**. Try two or three, and **MUTATE**.
- [ ] Open **GROOVE**, press **GET GROOVE**, then **APPLY TO PREVIEW**.
- [ ] Open **LAYER**, choose **MATCHED BREAK** and pick a kick from another instrument.

**It passes when:** It loops in time while you change it, the beats are worth using, and the kick sits under the break's own as one hit.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 18. Into a track with notes
Go to a block with notes on a spare track, on your copy.

- [ ] Open **BREAK LAB** and press **CHOP HERE**.
- [ ] Read what it asks, then choose **REPLACE THE WHOLE TRACK**. Play the block.
- [ ] Press **Cmd+Z** until the old notes are back.

**It passes when:** It asks before it replaces anything. The notes play as the preview did, and undo brings yours back.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 19. Anti-click for one instrument
Use a song with drums and a sampled bass. Choose the **CLEAN** machine.

- [ ] In the bass's **PARAMS**, set **ANTI-CLICK** to **2 MS**, beside **POLY**.
- [ ] Set the drums' to **OFF**. Play the song.

**It passes when:** The bass clicks are gone, and the drums are as sharp as before.

**Result:** Passed / Problem / Skipped  
**Comment:**

### 20. Just use it
Whenever it suits you. No long session.

- [ ] Work on your music as you normally would.
- [ ] Write down anything that got in your way.

**It passes when:** Nothing gets in your way.

**Result:** Passed / Problem / Skipped  
**Comment:**
