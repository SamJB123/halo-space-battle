# Master record

This record is for the 28th viewing edition of *The Battle of Earth*. The final assembly is `build/project31`. The initial render is `build/project29`. The two changes within individual shots are recorded below. All frame numbers start at zero. The end of an interval names the first excluded frame.

## What changed in this edition

* The Tick’s raised shoulders and its lower claw now sit clear of a segmented boarding tube. Each of the three arcs starts at a rotating electrode and ends on the actual wall at that berth. The contact heats the plate, cuts a glowing ring, ejects chips and leaves a scar. The seal extends after the cut. The [cutting test](final-checks/cutcheck.txt) samples all 14 craft that get through, with 44,766 paths and a peak endpoint error of 0.312 mm or less.
* A single new bomb design covers the insert on Malta, the launch, the flight and the switch inside Day of Jubilation. The [attachment check](final-checks/payloadcheck.txt) covers 46 extended spines, 30 retracted teeth and contact with the deck. The dark caps and glass serve as visual landmarks as the bomb rotates. Compare the assembly [entering the breach](Into-the-Breach.png) with [the switch lighting under Chief’s hand](Armed.png) in the reactor chamber.
* The reverse view through Cairo’s doors uses the switch on the near column, the lift farther inside, the runner spacing and the fall of the exterior light across the deck. It draws on the supplied closing reel. The two windows move with the doors. The [hand and deck check](final-checks/thresholdcheck.txt) covers 413 poses with the hand planted and 107 through release. The [clearance test](final-checks/gantrycheck.txt) covers 120 door positions, 158 payload positions, the jump and 588 lines of sight from outside. None of the sampled positions showed an obstruction.
* The [direction notes](../../edit/Direction.md) give the reference frames. The full-resolution stills show [the steel being cut](Tick-Cut.png), [the bomb on Malta](Bomb.png), [the arming switch](Trigger.png) and [Cairo’s airlock](Airlock.png). The [boarding](boarding.txt), [airlock](airlock.txt) and [interception](escort.txt) comparisons use the new previews and the prior escort shot. They compare each new frame against the corresponding frame and its two neighbours on either side. The 1,212 frames from the flight past the fleet through the reactor approach and the 600 from the airlock each matched their intended frame at least as closely as any neighbour. The art studies in this folder record the working shots. The final movie includes further adjustments to the wrist, boots and deck.

## Which shots were rendered again

The earlier run was stopped after frame 5959. The [reuse log](inherit.txt) identifies nine intervals with 3,529 unchanged frames. They cover the opening through frame 1728 and the battle from 3460 through 5259. Frame 3068 starts a section with the old boarding craft. The one at 5260 still used the old pressure bay. Both sections were excluded from reuse.

The [old](exposures28.txt) and [new](exposures29.txt) scene surveys compare the camera, geometry, lighting and effects at every shutter sample of the retained 3D work. The [pixel check](pixels.txt) also matches a selection of 16-bit test images. The [copy check](inherit.py) verifies the earlier movie hashes against the locked inputs. It preserves the source ProRes packets. The other 5,998 frames went through the revised renderer.

In a first full-resolution pass, the heat on the inner plate swept into sharp triangles as the electrodes rotated. A [local change to the steel shading](rim.diff) ties the scorch to the shortest distance from a completed part of the cut. The [timing check](rim.txt) locates the change at frames 2397 through 2477. I rendered those 81 frames again at full quality, together with the preceding and following exposures. The [insert check](cutter-conform.json) and [frame list](cutter-packets.tsv) compare every ProRes packet in the shot. The two control frames matched byte for byte. A [luminance comparison](Steel.txt) places the strongest differences on the plate at the contact site. The [conform script](finish.py) only carries the other 38 intervals when their original hashes and the two scene inventories match. The [original inventory](manifest.json) and the [inventory after the steel correction](final-manifest.json) differ in one shader. The source camera, geometry and soundtrack remain unchanged.

The [source track](launch-track.csv) measures the bomb relative to the surrounding deck in the supplied closing reel. It begins to rise at about frame 2523, before it accelerates forward. The [new movement](lift.diff) starts on frame 6003 of the film. It gives the charge an initial 63 mm of lift by frame 6014. This distance is a staging choice for this set. The [motion check](lift-track.csv) follows it into the original path before the jump. The jump, catch and crossing remain on frames 6070, 6081 and 6098. The soundtrack and camera are unchanged.

The [second insert](lift.py) compares the sealed sources and checks both ends of the new motion at frames 6002 and 6041. The [packet list](lift-packets.tsv) records all 110 frames in that span. The [result](lift-conform.json) identifies all 38 changed frames and records the two matching control frames. The [image test](Lift.txt) compares the two versions after decoding. The [final pass](Delivery-spans.txt) checks all 39 intervals against their inventories. The [short HD review](../../film/28d-Boarding-and-Release.mp4) uses these frames from the finished 4K render. The brief fades and the jump between excerpts are confined to the review. The [sound check for the excerpt](review-audio.txt) found zero samples of delay on both channels using FFmpeg and the Mac’s native decoder.

## Final salvo

The approved edit, the camera revision and the final shield fit are three distinct checks.

1. [Camera comparison](../master/compare-camera.txt) covers frames 5000–5587. The serialized placements and active weapon paths match before and after the new wide move. The camera changes between frames 5188 and 5514. There is no new edit or music splice. The lighting of unresolved trails also responds to how far the camera has pulled back.
2. Canberra and Day of Jubilation share the picture for 5.305 seconds with a 2% margin at the centres. At frames 5375–5415 the mean projected count goes from 2.4 to 41.9 UNSC ship centres. MAC rounds rise from 1.4 to 11.5, and Archers from 73.8 to 316.1. These are heads and centres inside the frame. Distance, occlusion and overlapping trails affect how many can be distinguished by eye.
3. [Contact comparison](../master/compare-shields.txt) checks the same sequence after the cruiser refit. Across 588 exposures all 52,992 non-missile placements, 817 tagged first appearances, release positions and camera settings match. The corrected surface catches one background round 13.07 metres sooner along its course. At 5,103 m/s that is about 2.56 milliseconds of simulated flight. The round is gone at the centre of frame 5536. The carrier shield failure, the lead ship and the score are unchanged.

The [locked camera comparison](volley.txt) rechecks the revised boarding and airlock build against the approved salvo, including the updated shield. The camera file and all 151,852 placements match byte for byte. The [salvo frame comparison](allguns.txt) covers 614 frames from the previous framing review. The [wide frame at 2:59](Combined-Fire.png) shows the fleet firing together.

## Timing and camera movement

The HD preview borrowed parts of an older review. The [clock comparison](return-clock.txt) checks all 1,325 presentation times from frame 3649 to 4973 and the simulated time at each one. The earlier print used a sharper camera shake. In the final version the lens settles more gradually after a hit. Over this passage, the root mean square of the change in lens motion measured 0.236 pixels per frame squared at a width of 432 pixels, down from 2.784. This measures the shift applied by the virtual lens. It excludes ship movement and cuts.

The comparison also shows a change in the camera path between 4118 and 4257. During that part of the shot the lens follows the corrected path of the middle plasma torpedo as it clears the launch tube. Both the eye and its target move by the same amount. Field of view, roll, focus and timing match. The [archived scene](../horizon/scene24.tar.gz) and final scene were measured independently with [the same program](return-clock.cpp).

## Field geometry

The old Ket surface followed the hull but predated the aft weapons. Its closest point was 25.74 m inside one of the new housings. The rebaked field extends over these housings. [All nine tests](../master/shields/installed.txt) include three levels of detail for each class. They test both the distance field at hull vertices and the triangular surfaces for intersection. The carrier and Seraph retain their approved fields. The renderer checks for protruding vertices when loading the models.

The Ket field first contributes to a scene at frame 3228. The three fields in this edition have the same hashes as those in the previous master.

## Picture and sound

The render uses 96 samples across 47% of a frame, a 6144-pixel shadow map and a 3840 × 1608 film gate at 30000/1001 fps. Each of the 39 verified ProRes spans joins without a second picture encode. Both MP4 encoders read the verified 10-bit ProRes intervals in order. Each encoder runs continuously across all 39 intervals, with a single unbroken soundtrack. The same source packets form the picture in the archive. Both use progressive H.264 High, BT.709, square pixels, 4:2:0 chroma and AAC-LC stereo. The upload copy follows the [YouTube encoding guidance](https://support.google.com/youtube/answer/1722171?hl=en) for closed groups of pictures, two B-frames, no edit lists and the index at the front of the file.

The two MP4s use a 240000 Hz movie clock. Each frame spans 8008 ticks and each sound sample spans five. Picture timestamps use signed composition offsets. The encoder's 1024-sample priming packet is removed before muxing. The iTunSMPB tag declares the actual sample count, zero leading delay and 181 samples of trailing packet fill. Without this declaration, QuickTime assumed a [legacy 2112-sample delay](https://developer.apple.com/documentation/quicktime-file-format/historical_solution_implicit_encoder_delay) and advanced the soundtrack 44 ms in the test file. Both native and FFmpeg decoding are checked against the original mix. The editor’s local range exports can use regular AAC trim instructions with the same precise clock.

The stereo mix contains 15,258,443 samples per channel at 48 kHz. [Music checks](final-checks/scorecheck.txt) compare the supplied waveforms, gain curves, sample offsets and the combined master. Regret’s passage keeps the original cue. The unused experimental score in the working directory is absent from the mix. Dialogue from the closing cinematic retains a constant offset of 5,573,568 samples. The optional subtitle file includes the question and answer, off-screen dialogue and selected sound cues.

## Delivery checks

The [file list](Media.json) gives the exact sizes, stream information and checksums. The [checksum record](Checksums.txt) comes from a second read of the finished files. Run `shasum -a 256 -c reference/threshold/Checksums.sha256` from the project root to check the copies.

| Film | Mac playback and seeks | Sound and timing | Full decode | Picture |
| --- | --- | --- | --- | --- |
| 4K | [Native](Native-4K.txt) | [Timing](Verification-4K.txt) | [Decode](Decode-4K.txt) | [Comparison to master](Compression-4K.txt) |
| HD | [Native](Native-HD.txt) | [Timing](Verification-HD.txt) | [Decode](Decode-HD.txt) | [Comparison to master](Compression-HD.txt) |
| Archive | [Native](Native-ProRes.txt) | [Timing](Verification-ProRes.txt) | [Decode](Decode-ProRes.txt) | [ProRes packet comparison](Verification-ProRes.txt) |

The [motion report](Motion-HD.txt) ranks image movement within individual takes for inspection. A burst of light or a passing fighter can also produce a strong result. The [review comparison](compared.log) lists places that differ from the previous HD preview. The [frame data](comparison.csv) use luma at 432 × 180 to track changes. Lighting, geometry and lens adjustments can all change the result for a given frame.

The render and edit are locked to 9,527 frames. Both MP4 encoders reported zero dropped or duplicated frames. AVFoundation made 34 exact seeks in each film, including the last frame. Both decoders returned 15,258,443 sound samples per channel. All 158 measured windows per channel in each MP4 had zero delay against the mix.

The largest changes in the motion report were checked against consecutive frames. The flash on the fractured cruiser at frame 3706 and the impact near frame 4665 change lighting in moving shots. The changes at 7065 and 8118 are the authored cuts into the breach and onto In Amber Clad’s bow. The dark intervals come from the supplied opening, the move outside after the shutters close, and the end title. A check on the HD and 4K decodes found no black frames or identical consecutive reduced pictures from frames 1731 to 9329.

The camera editor was rebuilt against the corrected scene. The local playback cache indexes all 9,527 pictures. Its self-check exercised 57 shots, sound length, camera saves, undo and isolation of keyframes across cuts. The [airlock export](Editor-release.txt) covers 45 frames from 5999 to 6043. Each matched its own frame in the film more closely than its neighbours. Its 72,072 stereo samples had no measured delay. A separate export ending at frame 9526 gave 33 frames and 52,853 stereo samples with no discontinuities. The [archived file list](scene31.sha256) covers 209 project files.

The ProRes assembly preserved all 9,527 video packets and all 24-bit PCM samples. For the H.264 checks the master was brought to each output’s frame size and chroma format and compared with the delivered picture. Mean structural similarity (SSIM) was 0.988094 in 4K and 0.990557 in HD. The numbers measure compression against each version’s own reference. The [visual comparison](Compression-review.png) shows central crops of the archive on the left and the corresponding MP4 on the right. Rows one and two use 4K frames 4963 and 6475. Rows three and four use HD frames 6502 and 7022. These cover the lowest SSIM and peak signal-to-noise ratio results for each export.

## Thumbnails

The [crop record](thumbnails.tsv) identifies the three source exposures, their clocks, crop coordinates and file hashes. Each is a frame of the film, without added titles or changes to the lighting. The 3840 × 1608 cinema frame is reframed to 16:9, then scaled to 3840 × 2160 with Lanczos sampling. The JPEGs follow [YouTube’s recommendations](https://support.google.com/youtube/answer/72431?hl=en) for video thumbnails.

## Revisiting the scene

For the separate time-sensitive [HD preview](../../film/27-The-Battle-of-Earth-Preview-HD.mp4) I combined the first 3,649 finished frames with the revised salvo and breach in the earlier review. That copy has the final sound. Choose the 4K or HD release for the complete picture updates.

Use the [scene archive](scene31.tar.gz) and [shield data](../master/shields/fields.tar.gz) with the supplied source movies and the existing `assets` folder. The [locked inventory](delivery-manifest.json) records the hashes for the completed project. Rebuild in a separate working directory to keep the checked master intact. The existing project includes the renderer, media cache, editor, audio and environment.

The [working environment](../master/environment.txt) lists the versions used. On macOS the native tools are Clang with Metal, FFmpeg and FFprobe. The Python tools use NumPy, SciPy, OpenCV, Pillow and SoundFile. In a fresh working copy use `production/compile.sh`, then `production/textures.py`, `production/lettering.py`, `production/displays.py`, `production/plates.py` and `production/mix.py` with the project Python environment. Restore the three shield fields under `build` before rendering. The archived fields can also be checked with `production/envelopecheck.cpp`. For a future change to a battlecruiser, `production/envelope.sh ket` rebuilds that hull alone.

For a new run with a different root, the following commands use the authored camera and the native clock. Change the output filenames for a separate edition.

```sh
.venv/bin/python production/master.py --root build/new-master
.venv/bin/python production/master.py --root build/new-master --join film/new-master.mov
.venv/bin/python production/verify_delivery.py film/new-master.mov --compare-spans build/new-master
.venv/bin/python production/delivery.py film/new-master.mov film/new-4K.mp4
.venv/bin/python production/delivery.py film/new-master.mov film/new-HD.mp4 --hd
.venv/bin/python production/verify_delivery.py film/new-4K.mp4
.venv/bin/python production/verify_movie.py film/new-4K.mp4 0 9527
```

For concurrent encoding, run the following commands in separate shells after the first span is sealed. These commands produce the two MP4s in place of the delivery.py commands above. Each process waits for the next span and validates its checksum. No partial render can enter the picture.

```sh
.venv/bin/python production/encode_spans.py build/new-master film/new-4K.mp4 --threads 4
.venv/bin/python production/encode_spans.py build/new-master film/new-HD.mp4 --hd --threads 3
```

The [30 scene checks](final-checks/summary.tsv) include formation spacing, paths through hidden sections, weapon origins, shutter boundaries, door clearance, armour movement, contact with the deck and the ground action. The [test ledger](scene-report-delivery.txt) records each result and the checksum of the associated measurements. An intentionally engaged grapple, a boot landing or the Scarab’s foot crushing the trailer is a real contact.

