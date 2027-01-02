# PW.21: Jamie's walkthrough
For the PW.21 studio build, once there is one. Also a page to tick, with a comments field per check. What he accepted before isn't in it.

## 0. Get ready
**Wait for the PW.21 build first.** It isn't made yet: it needs ChatGPT's review and your word. Until then, use the PW.20 page. These checks take about 20 minutes.

- [ ] Keep your **RC1**, **PW.19** and **PW.20** disk images. They are the way back.
- [ ] Duplicate a song and test on the copy. A song that uses the new switches won't open in PW.20 or earlier.
- [ ] Download PW.21 from the link in the chat.
- [ ] Open the zip, then the disk image. Drag **Twisted Tracker** onto **Applications** and choose **Replace**.
- [ ] In the app, open the **☰** menu and choose **About Twisted Tracker**.

**It passes when:** The app opens, and About says 1.01.0-pw.21.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 1. Your songs sound the same
Use two or three songs that have SUB, REESE, ACID or other built-in synths.

- [ ] Open one and play it.
- [ ] Pick a synth, press **EDIT** and find **ENV START** and **OSC PHASE**.

**It passes when:** The songs sound as they always did, and both switches stand at AS NOW.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 2. Every bass hit alike
Put **SUB** or **REESE** on a track with a note on every second line, with a short **ATTACK**.

- [ ] Play it and listen to the start of each note.
- [ ] Set **OSC PHASE** to **RESTART** and **ENV START** to **FROM ZERO**.
- [ ] Play it again on headphones.
- [ ] Set both back to **AS NOW**.

**It passes when:** With the new settings every hit starts the same, punchy and without clicks.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 3. Rolls that hit
Use the same bass, or **ACID** or **TG 101**.

- [ ] Put an **R02** roll on a note.
- [ ] Play it with **ENV START** on **AS NOW**, then on **FROM ZERO**.
- [ ] Try a longer **ATTACK**, about 50 MS, both ways.

**It passes when:** FROM ZERO makes each hit of the roll start afresh. Nothing clicks.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 4. Notes that flow
Put **PAD** or **MORPH** on a track with a new note every 8 lines and a slow **ATTACK**.

- [ ] Play it on **AS NOW**.
- [ ] Set **ENV START** to **LEGATO** and play it again.
- [ ] Put an **OFF** and a gap before one note.

**It passes when:** On LEGATO the sound carries on from note to note without swelling in again. After the gap it swells in as before.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 5. Save and open again
Work on your copy.

- [ ] Set **ENV START** or **OSC PHASE** on one synth and save.
- [ ] Read what saving says.
- [ ] Quit, open the app again and load the song.

**It passes when:** The settings are still there, and saving told you the song won't open in PW.20 or earlier.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 6. A break backwards
Load a break into an empty instrument and give it a kick and a snare in **BREAK LAB**, **LAYER**. Don't cut it up.

- [ ] In the tracker, write one **C-3** with **U01** beside it.
- [ ] Play the block.

**It passes when:** The break plays backwards, and your kicks and snares land on its hits, played forwards.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 7. MIX while the song uses the break
Put the same break on track 3 of a song, with an effect on the instrument (**INSTR FX**).

- [ ] Move to an empty track and open **BREAK LAB**.
- [ ] Play the song and press **PREVIEW** with **MIX** on.
- [ ] Read the line beside **PATTERN PREVIEW**.

**It passes when:** Track 3 sounds as it did before. The page says the preview is heard through track 3.

**Result:** Passed / Problem / Skipped  
**Comment:**

## 8. Just use it
Whenever it suits you. No long session.

- [ ] Work on your music as you normally would.
- [ ] Write down anything that got in your way.

**It passes when:** Nothing gets in your way.

**Result:** Passed / Problem / Skipped  
**Comment:**
