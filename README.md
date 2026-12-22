# The Battle of Earth

A fan remaster of the original Halo 2 space battle. Edition 29 follows the surviving orbital guns and Fifth Fleet outside Cairo Station, then carries the fight to New Mombasa.

## Source checkout

This repository includes the engine, camera editor source, production scripts, Earth textures, edit notes, captions and selected release records. Movie, thumbnail, app and cache links below refer to the local production workspace.

On macOS with the Apple developer tools installed, run `bash production/compile.sh` and `bash production/editor.sh` from the project root to build the renderer and editor. Playback also needs the local preview cache. The original inputs for the film are `Halo Space Battle.mp4`, `02_Cairo_1080p.mp4` and `03_Cairo_Closing_1080p.mp4` in the project root. These stay outside Git.

## Watch or upload

| File | Intended use |
| --- | --- |
| [4K MP4](film/29-The-Battle-of-Earth-4K.mp4) | Upload copy. 2.82 GB, H.264 High with stereo AAC. |
| [HD MP4](film/29-The-Battle-of-Earth-HD.mp4) | 541 MB viewing copy of the same master. |
| [ProRes 422 HQ](film/29-The-Battle-of-Earth-ProRes.mov) | 26.89 GB, 10-bit picture with 24-bit stereo PCM for editing. |
| [English captions](film/29-The-Battle-of-Earth.en.srt) | Optional timed dialogue and sound cues. |
| [Title, description and chapters](film/29-YouTube-draft.txt) | Optional draft for the upload. |

All three movies use the same 9,527 frames at 30000/1001 fps and 48 kHz stereo mix. Running time is 5:17.884. The picture is 3840 × 1608 in the master and upload, 1920 × 804 in the smaller copy. The original widescreen composition fills the frame without encoded black bars. The new animation was rendered at full resolution. Material from the supplied HD opening retains its source detail.

## Thumbnail choices

[Local thumbnail comparison](reference/threshold/Thumbnails.png) · [Full-size frames](film/29-Thumbnails)

Each one uses a 16:9 crop scaled to 3840 × 2160 with no added titles or imagery. My pick is **Cairo Stands**. Earth, Cairo and the two lost stations are still clear at a small size.

| File | Film time | What it shows |
| --- | --- | --- |
| [Cairo Stands](film/29-Thumbnails/01-Cairo-Stands.jpg) | 1:37.731 | Cairo over daylight Earth with the other stations burning. |
| [Super MAC](film/29-Thumbnails/02-Super-MAC.jpg) | 1:56.583 | The round exits through a Covenant cruiser’s shield. |
| [Through the Fire](film/29-Thumbnails/03-Through-the-Fire.jpg) | 3:57.170 | The breach reflected in Chief’s visor. |

## Moments to look for

| Film time | Action |
| --- | --- |
| 1:02 | The first Tick drops from its berth. Watch the two engines catch as it clears the carrier. |
| 1:19 | Three claws take the load. The cutting beams trace a breach around the boarding tube. |
| 1:26 | The charge arms aboard Malta. Its flash carries through to the station’s destruction. |
| 1:31 | Malta and Athens fall. The camera pulls back to Cairo and the two surviving supporting stations. |
| 1:46 | Cairo fires last. The round crosses the human formation and the fighter screen. |
| 2:38 | Regret’s carrier heads for Earth. The lens widens to find Canberra. |
| 2:50 | Canberra fires twice. The view opens over her stern until both sides of the firing line fit in the shot. |
| 3:10 | Cortana asks the question on the approach to the airlock. |
| 3:14 | The doors part. The camera enters past the release post and turns back towards Earth. |
| 3:22 | Chief catches the rear spike with one hand and swings behind the bomb. |
| 3:37 | The energy projector hits Feeling Lucky. Watch the last drive fail just before the cut to the Longswords. |
| 4:33 | Chief makes contact with In Amber Clad. The surface flight follows at 4:43. |

[Launch with sound](film/29a-The-Catch.mp4) runs 12.6 seconds. [Boarding with sound](film/29b-The-Boarding.mp4) runs 21.5 seconds. Both are short 4K extracts. The [quarter-speed comparison](reference/kinetic/Source-and-remaster.mp4) pairs the supplied closing reel with the launch at the same moment in the finished film. [File checksums](reference/kinetic/Checksums.sha256) cover the films and upload materials.

## Project

Keep the [camera editor](Space%20Battle%20Camera%20Editor.app) beside `production`, `build` and `edit`. It uses the local Metal renderer and the finished film’s preview cache. Space plays or pauses. Left and right step through frames. Up and down change timeline markers. K adds a camera key. Command-S saves adjustments to `edit/cameras.tsv`. Camera adjustments stay separate from the finished film.

The [direction notes](edit/Direction.md) track the creative decisions and continuity fixes. The [closing reel](edit/Closing-reel.md) maps the supplied action to the exterior staging, including a constant 3,480-frame offset from the source. The [timeline](reference/threshold/timeline.tsv) uses zero-based frames and exclusive end points. Markers can sit inside a continuous take.

The [release record](reference/kinetic/Release.md) covers the launch, Tick, lighting, camera and delivery checks. The [earlier record](reference/threshold/Release.md) documents the fleet, shields and score. Earlier review movies and scene snapshots remain available in `film` and `reference`.

## Sources

The three original MP4 files remain untouched. A custom C++ and Metal engine stages the battle, animates the characters and ships, and renders the new shots. The old fan film supplied the structure and its musical cues. The two Cairo Station reels supplied opening footage, dialogue, sound and visual references. The new models and rig are reconstructions from those references. The original studio meshes and animation data were unavailable.

The anniversary cinematics are credited to Blur Studio by [Xbox Wire](https://news.xbox.com/en-us/2014/10/29/games-halo-master-chief-cinematic-trailer/). Earth uses [Greg Shirah’s projection and Reto Stöckli’s Blue Marble data at NASA Goddard](https://science.nasa.gov/svs/equirectangular-projected-earth-for-largest-3/) and the [NASA Earth Observatory October topography](https://science.nasa.gov/earth/earth-observatory/blue-marble-next-generation/base-topography/).

This project has no publication or licensing clearance attached. The original fan MP4 has no artist or track credit in its embedded metadata.
