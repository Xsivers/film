# «8 300 000 000»: a 15-second 3D infographic

One film, one continuous shot without cuts: 1920x1080, 30 fps, 450 frames (F0–F449). The same film is made three times, by three artists who do not see each other's work, each with a different tool. Story, camera, timing, data, texts and sound are identical; the picture is yours. The three will be compared side by side with a wipe, so the camera must match to the pixel.

**The idea.** All of humanity fits into one cube 1440 m wide. One person waves at us from the edge of a roof. The camera pulls back: he stands on 800 floors packed with people, every living human being. The cube is a chart: coloured layers are the parts of the world. Next to it Burj Khalifa looks small. We rocket into space: the planet is dark, because everybody is in one place, one dot is glowing. Then the dot bursts and lights run over the whole Earth.

**The bar.** A stranger must stop scrolling, watch twice and send it to a friend. It must look like an expensive film, not like a chart and not like a programming exercise. Look at `storyboard.jpg` (grey-box version: the camera, sizes, texts and timing are right, everything else is a placeholder).

## Shared data, read-only: `3-code/data/`
- `camera.csv`: one row per frame. Position, target, up (world metres), vertical field of view 36°, unit vector towards the sun, `wave_rad`, `counter`. **Use it exactly.** For motion blur interpolate linearly between neighbouring rows.
- World: metres, X east, Y north, Z up. Origin = centre of the cube's base on the ground, at latitude 24.75° N, longitude 55.35° E. Earth is a sphere of radius 6 371 000 m centred at (0, 0, −6 371 000). Axes at the origin in Earth coordinates (lat φ, lon λ): E = (−sin λ, cos λ, 0), N = (−sin φ cos λ, −sin φ sin λ, cos φ), U = (cos φ cos λ, cos φ sin λ, sin φ). Sizes go from an eye of 2 cm to 24 000 km in one shot: plan for numeric precision.
- `cities.bin`: uint32 count (237 907), then per city float32 lat, float32 lon, float32 population, uint32 region (0 Oceania, 1 Northern America, 2 Latin America, 3 Europe, 4 Africa, 5 Asia). The same in `cities.csv`. Sorted by population.
- `land_8192x4096.raw` (uint8, 255 land, 0 water, row 0 = 90° N, column 0 = 180° W), the same as `.png`.
- `font/Unbounded-ExtraBold.ttf` for numbers, `font/Unbounded-SemiBold.ttf` for labels.

## The cube
2880 people along X × 3600 along Y × 800 floors = 8 294 400 000. One cell is 0.5 × 0.4 × 1.8 m, one person in each. Cell (i, j, k): x = −720 + 0.5 i, y = −720 + 0.4 j, floor k from the ground up; the top floor has no ceiling, people stand on the roof level in the open. Each floor is a light slab about 6 cm thick, people stand on it. No walls.
Layers from the top: Oceania 5 floors `#46D6C5`, Northern America 37 `#78A8FF`, Latin America 65 `#BE78FF`, Europe 72 `#FFD65C`, Africa 152 `#FF5C5C`, Asia 469 `#FF963C`. The colour lives in the clothes: hue ±12°, brightness ±20 %, about one in ten wears white or dark. From afar the layer must read as its colour, and the surface must shimmer like a living crowd (stadium waves of raised arms, camera flashes, blocks that differ a little), not like plastic or a painted box. No moiré, no flicker, no popping: this is the hardest part.
**People** are vinyl toy figures: big head, short body, simple friendly face (eyes, smile), arms, legs, shoes. Height 1.05–1.72 m, one in five is a child. Six skin tones, at least six hair shapes, some caps and hoods. Everything about a person comes from a hash of his cell, so he is always the same. They face the camera side (azimuth 145° ± 30°), sway and breathe a little, blink, a few percent wave.
**The hero** is the corner cell i = 2879, j = 0, k = 799: adult, 1.62 m, sunny yellow hooded raincoat, the only yellow one around. Looks into the lens, blinks at F8, smiles, raises his hand and waves F14–F46, then follows the camera with his eyes. He is the first thing the viewer sees: give him charm and close-up quality.
Be honest about numbers: say in your report how many people are real geometry and what stands in for the rest.

## The film by frames
| Frames | What |
|---|---|
| 0–46 | Close-up of the hero on the edge of the roof, low warm sun from the left, crowd behind him out of focus, sky. Shallow depth of field that opens up as we leave. |
| 46–130 | The camera pulls back faster and faster. The hero and the corner of the roof stay in the upper third of the frame, sky above them. Surprise: there is a floor below him, and another, dozens, hundreds; colour after colour unfolds from the top down. Motion blur. |
| 130–262 | The whole cube in the desert, golden hour, long soft shadows, haze at the horizon. Burj Khalifa (828 m, true silhouette with setbacks and spire) stands at (−1390, −1033), around it a small district of 40–70 plain towers 60–350 m high. Labels come one by one, the number slams at F208–F214 with a kick of sand. |
| 262–320 | Rocket up: desert, the real coastline of the Gulf, thin clouds rush by, the horizon bends and stays in the upper part of the frame with the blue line of the atmosphere, stars. The sun itself enters the frame at the upper left (F292–F306) and sets behind the edge of the Earth: a sunset seen from space. The cube shrinks to one warm glowing dot that never leaves the frame. |
| 320–366 | The night side. Dark planet, barely visible moonlit continents, clouds, thin blue rim. One warm dot. Silence. |
| 366–420 | The dot bursts. City lights switch on when the great-circle angle from the cube is below `wave_rad`: a light flashes in the colour of its region, within about 10 frames it settles to warm gold. Brightness and size by population. |
| 420–449 | The Earth shines. The sun rises at the right edge: crescent, flare. The last frame is the poster. |

## Texts (Russian, exactly these)
RT = (0.866, 0.5, 0) is "right", NR = (0.5, −0.866, 0) faces the camera. World texts stand vertically in the RT–Z plane. Sizes are the font's em size.
- **Counter**, screen text: F6–F206, bottom centre (centre at x 960, y 976), 92 px ExtraBold, white, thousands separated by a space, value from `counter`; fades out F200–F206.
- **Layer labels**, 120 m SemiBold in the layer's colour, left edge at RT·1215, heights z = 1500 − 215·n for n = 0…5: «Океания», «Сев. Америка», «Лат. Америка», «Европа», «Африка», «Азия». A thin line leads from the layer's middle height at RT·990 to RT·1190 at the label's height. Label n appears at F156 + 7n, all leave by F262.
- **«828 м»** centred above the tower at z = 930, **«1440 м»** right-aligned at RT·−1090, z = 1040, with a dimension line at RT·−1050 from z = 0 to 1440; both 120 m SemiBold, white, F176–F262.
- **«8 300 000 000»**: solid extruded digits, 265 m ExtraBold, centre at NR·1230, standing on the sand, lit by the sun, with real shadows. Fall into place F208–F214 and stay there.
- **«все мы»**: screen text 60 px SemiBold, white, F334–F366, 52 px to the right of the dot, with a thin ring of radius 32 px around the dot.
All texts must be readable on a phone, never fight with the background, and move with a sense of weight.

## Look
Physically believable light: a warm low sun, blue skylight in the shadows, soft shadows, contact shadows between people, bounce from the sand. Filmic tone mapping, gentle bloom, a trace of grain, no black bars. Colours joyful, not neon. Nature, clouds, water and the atmosphere are procedural: no pictures from outside, only the land mask and the cities.

## Machine and rules
- <your computer: system, processor, memory, video card>. Use Git Bash with absolute paths.
- Write only inside your own folder (named in your task). Do not open the folders of the other two versions. No downloads except what your task allows, no ready models or textures, no AI generators. Do not start other agents, ask no questions, decide yourself.
- Test pictures small (480x270 to 960x540), each test run under a minute, longer ones in the background. Look at your pictures with the Read tool, contact sheets at most 1600 px wide. Judging by code alone is not checking.
- A final 1080p frame must cost at most 20 s on the free machine (whole film under 2.5 h), better under 10.

## Order of work
1. All 450 frames in the simplest form, check the camera against `storyboard.jpg`.
2. Key frames 0, 40, 72, 100, 150, 235, 285, 345, 386, 449 until each could be a poster. At least three rounds of "render, look, name the three weakest things, fix".
3. Motion: look at neighbouring frames for flicker, moiré, popping, jumps of texts.
4. Draft of the whole film at 640x360 or 960x540, contact sheets of every sixth frame, fix.
Then stop and report. The director answers with notes; there are two rounds of notes at most. The director starts the final render.

## What you hand over
- `render.sh`: one command that renders any frame range at any size: `bash render.sh <from> <to> <width> <height> <quality> <out folder>`; writes `f0000.png` … and continues after a stop (skips frames that exist). Final quality is named `final`.
- **Every render launch adds a line by itself** to `runs.csv`: `start,kind,width,height,quality,first,last,frames,seconds,device,threads`. Each finished frame adds a line to `<out folder>/frames.csv`: `frame,seconds`. These numbers go into a film about you, so they must be true.
- `draft.mp4` and `keys.jpg` (the ten key frames), `NOTES.md`: how it is made (15 lines), what was hard, what failed and how you fixed it, what this tool gave you for free and what you had to build yourself. Facts only.
- First action: write the time to `time.log`, last action of each round: write the time again.
- Final message at most 150 words: what is ready, the three weakest places, seconds per final frame.
