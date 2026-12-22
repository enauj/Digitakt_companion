# Project parts, engine presets and recorder meters

## Sixteen parts per project

The Home page has sixteen numbered buttons below the eight track cards.
Click a button to request a part. The filled button is the current part;
a flashing outline marks a queued part. The status line shows its remaining
beat wait. Click the current part to cancel a queued change. Newest request wins;
repeated requests for the same queued part retain its original deadline.

Edits stay with the current part automatically when you leave it. The first
time you enter an empty part it copies the part you leave, so you can start
with a working groove and make a variation. Right-click a part and choose
**Copy current settings here** to replace another part with the current sound.
Use the project **SAVE** button to persist all sixteen parts to disk. In a DAW,
the bank is included in the plugin state saved by the host. This is not a
background autosave of your project file.

Each part contains all four internal engines' sound parameters, engine choices,
filter slopes and voice/glide settings, plus both curves' vertices, rates,
directions, routes, amounts, four LFOs and MIDI-output settings. Curves restart
when a part activates. Held native notes continue through ordinary sound and
engine changes; changing poly/mono voice mode can retrigger its held voice.
A short 4 ms transition correction smooths the track output at the change.

MIDI input channels for sound tracks, the mixer, hardware controls, input
assignments and loaded plugin/insert chains are project settings. Parts do not
load plugin files or replace plugin presets; a plugin source stays selected
until you choose a different source. Its saved native-engine sound can still
vary across parts. Insert instances and their tails remain running.

Older projects open as Part 1 with their current sound. All other parts start
empty. The current part and complete bank are stored in layout version 11.

## Switching timing and MIDI Program Change

Right-click a part and choose **Switch timing / Program Change**, or click the
status line below the part buttons. Set:

- **Immediate:** apply at the next audio buffer.
- **Next beat grid:** wait for the next multiple of 1–64 quarter-note beats
  in the active transport. Four beats is the next 4/4 bar; three, five and six
  are useful uneven grids.
- **After this many beats:** wait 1–64 beats from the request position.

The default is a four-beat grid. Timing uses incoming Digitakt clock,
Companion clock, or the DAW's transport. When transport is stopped or a clock
is unavailable, selection applies immediately. A backward seek or loop
reschedules a pending wait from the new position. Changes happen at audio
buffer boundaries, within one buffer of a beat boundary; they are not
sample-accurate intra-buffer program changes. Audio and recording keep running.
When PC and first-step note/CC messages arrive together, the part is selected
before routing that buffer's notes, parameter locks and MIDI-triggered LFOs.

Program Change defaults to **channel 16**, displayed programs **1–16**.
You can disable it, change its channel, and choose a first displayed program
from 1–113. The next sixteen programs address the sixteen parts. Displayed
program 1 is MIDI wire value 0; displayed 128 is wire value 127. Out-of-range
and off-channel messages do not select parts. Program Change uses the same
timing mode as clicking. The DAW program API exposes the same sixteen parts;
host program selection does not have a MIDI channel.

## Named presets for Synth, Metallic and FM

Right-click a sound card, click its **...**, or right-click the sound page's
title. Choose **Engine presets**:

- **Save sound as named preset:** type your own filename. The name is saved
  inside the JSON preset as well.
- Select a saved sound under **Synth**, **Metallic** or **FM**, or choose
  **Load preset file** to open one from another folder.
- Each engine also has an **Init** entry.

The default library is `Documents/DTX Companion/Presets/`, with separate
`Synth`, `Metallic` and `FM` subfolders. The app uses your Windows Documents
location, including redirected Documents folders. Files saved in those folders
appear by name the next time you open the preset menu.

A sound preset includes its internal engine choice, oscillator, filter, amp,
slope and voice/glide settings. You can load it into any of the four sound
tracks. Mixer levels, MIDI receive channels, modulation curves, hardware FX
and plugin chains stay with the project. Loading a sound changes the current
part; save the project to keep it there. Native presets cannot save third-party
plugin sounds. Invalid files are rejected before the sound is changed.

## Twelve meters in the recorder

Track 8's **REC** page shows eight hardware input meters and four Companion
stem meters. They work before and during recording.

The eight hardware meters follow the first eight lanes in **INPUTS**. Name
them DT 1–8 and assign the corresponding device inputs there. Stereo lanes
show the louder of their left/right inputs. With no lanes configured, the
meters show the device's first eight physical inputs with their driver names.
Disabled, missing or unassigned sources show `--`; they never silently borrow
another active input. Input meters follow physical channel mappings even
when the driver compacts the enabled channels.

These meters require the audio driver to expose the individual tracks. They
cannot separate eight tracks from a stereo USB return. Main and external inputs
can be allocated in INPUTS alongside track lanes, and all configured recording
lanes remain supported. The four Companion meters show post-insert/output
stems before the master level, matching the recorder's stem capture path.
