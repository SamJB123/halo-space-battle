# The Battle of Earth · edition 29

The [film](../../README.md) runs 5:17.884 at 30000/1001 fps. Frame numbers start at zero. A range written with two endpoints starts on the first frame and ends just before the second.

## The pressure room

The opening and lift are timed to the supplied `03_Cairo_Closing_1080p.mp4`. Add 3,480 frames to a source frame to locate it here. The first camera move comes in from the station. It passes through the blast doors, rounds the post, drops towards the weapon and exits in the same take. The exterior view follows our battle plan. The carrier stays in the position established in the wider action.

[Compare the leap at quarter speed](Source-and-remaster.mp4). The upper picture is the supplied cinematic cropped to the active image. Below is the new shot. Both keep their own colour and exposure. The comparison starts at source frame 2556. Each pair is displayed for four native frame periods without frame interpolation.

* **Brace.** Source frames 2159–2165 show the fingers closing over a horizontal handle. Chief [braces on the protected side of the column](Pressure-bar-4K.png). The left shoulder plate rotates independently so the forearm can follow the bar without folding the wrist back.
* **Release.** The red beacon sweeps over the raised visor. The charge rises clear of its cradle and moves down the rails [past the post](At-the-post-4K.png). It accelerates through the opening as the camera turns. The [motion report](Motion.txt) gives the trajectory measured in the room.
* **Catch.** Chief pushes off at 6070. His [right hand takes the rear spine](Catch-4K.png) at 6078. His hips [swing behind the bomb](Swing-4K.png), travelling another 0.87 m aft relative to it. The original view obscures the next contact. In this reconstruction the left glove catches at 6122, after 44 frames (1.47 seconds) on the right arm alone. The left hand takes the weight at 6127, freeing the right to move up. Both hands are forward at 6182. See [attachment distances](take/Grip.txt), [triangle contacts](take/Catch.txt), [limb clearances](take/Reach.txt) and [the rail and deck](checksjoint35/thresholdcheck.txt).
* **Light.** The Earth keeps its original geography. The launch has stronger blue atmospheric scatter, a bright edge to the planet, a glint through the opening and a soft flare across the image. The sunlight for the station exterior is independent of the key light through the hatch. This prevents the hard sweep of shadow at frames 6130–6131 and the smaller flash at 6137–6139. The [before and after measurements](Shadow-review.txt) follow a small patch of metal at the left edge of the frame. In the [final 4K film](Junctions-film.txt) the largest single step across the casing at 3:24.538 is 0.80 on a scale of 0 to 255. The earlier preview jumped by 101 on the same patch. The [short 4K extract](Junctions-clip.txt) and the [10-bit master](Junctions-1.txt) were tested separately.
* **Camera.** The [lens survey](take/Lens.csv) samples the camera sixteen times per frame. It tests the view to the helmet through the moving leaves and against the actual post, shell and surrounding structure. After the exterior handoff, the camera rejoins the approved flight path.

## The Tick

The [earlier](Original-Release-4K.png) and [current](Release-4K.png) launch frames show the same instant, 1:03.430. The new well uses shaped liner panels, relief around the moving jaws and fixed work lights. Their reflections travel along the tube before ignition. The [moving clearance tests](checksjoint35/transfercheck.txt) follow the craft through the jaws.

The approach follows one curve through the bank, the brief gun cutaway and the return to the craft. The largest old speed increase occurred behind that cutaway. The more visible changes were in the two turns. The peak changes in angle per frame fell from 0.314 to 0.020 degrees/frame² in the first turn and from 0.408 to 0.066 in the second. The suspension absorbs the inbound velocity as the hooks seat. Each of the [three cutting beams](checksjoint35/cutcheck.txt) hits the surface of the station. The largest measured gap at the wall is 0.32 mm or less across 44,766 sampled paths. [Flight data](take/Flight.csv) and [previous flight](boarding/Flight28.csv) are sampled at the same times.

## How much of the film changed

The renderer produced **1,813 new frames** (1:00.494). The other 7,714 frames (4:17.390) retain their approved ProRes picture data.

| Film interval | Frames rendered again | Reason |
| --- | ---: | --- |
| 0:57.691–1:23.350 | 769 | Tick launch bay, departure, approach and contact with the station |
| 3:05.152–3:35.649 | 914 | Approach to Cairo, release, catch and move back into the fleet |
| 4:28.702–4:33.039 | 130 | The distant airlock can reappear during the approach to In Amber Clad |

The [visibility test](port-96.csv) follows the room and a margin around it at each shutter sample. The last section covers the full shot up to the landing, including the few seconds when Cairo is visible in the distance.

## Assembly and verification

* The 4K renderer accumulates 96 shutter samples at 3840 × 1608, with a 0.47-frame shutter and a 6144-pixel shadow map. The sealed [input manifest](delivery-manifest.json) records the renderer, shader source, assets, frame clock and mix. [Source archive](scene35.tar.gz) and [source hashes](scene35.sha256) preserve the production code and editorial notes.
* [Thirty sections](Carry.tsv) containing 7,613 approved ProRes frames came directly from edition 28. The nine sections scheduled for replacement contained 1,914 frames. In one of those the approach runs into a shot of the departing craft. From frame 2498 onward the scene inputs and all 31 meshes for that shot matched the previous edition. The [last 101 frames of that section](Withdrawal-packets.tsv) retain their original ProRes packets. Separate checks cover the joins at the [boarding](Junctions-0.txt), [launch](Junctions-1.txt) and [return to the frigate](Junctions-2.txt).
* [The assembly ledger](Spans.tsv) and [ProRes verification](Verification-ProRes.txt) cover every frame. [The 4K](Packets-4K.json) and [HD](Packets-HD.json) packet records check closed groups of pictures against the prior edition. Encoding complete groups also covers a few frames of unchanged picture around the edges. Both MP4s retain all 14,901 audio packets and their original timestamps. The continuous mix matches edition 28.
* [Scene checks](tests.txt) cover flight paths, doors and mechanisms, poses, sightlines, hulls, editorial timing and music. [4K playback](Native-4K.txt), [HD playback](Native-HD.txt) and [ProRes playback](Native-ProRes.txt) cover presentation timing and native seeking. The [4K encode](Compression-4K.txt) and [HD encode](Compression-HD.txt) are compared to the full master.
* The [boarding](Match-boarding.txt) and [launch](Match-launch.txt) checks compare the timing of each 4K review frame with the corresponding HD preview. The [4K](Match-4K.txt) and [HD](Match-HD.txt) checks compare the full films against those reviews. The [master check](Match-ProRes.txt) lists the picture changes at the joins. There are no black or repeated frames in the animated action between the opening transition and the end credits.
* [Delivery checksums](Checksums.sha256) include the films, short reviews, three thumbnails, captions and description. The review clips have a brief audio fade at each end. The film keeps the uninterrupted mix.

For older material and the earlier approval records, see the [edition 28 record](../threshold/Release.md). The supplied movies are untouched. The user-provided cinematic is a visual and timing reference for the launch. The geometry and animation are reconstructed without original studio production files.

