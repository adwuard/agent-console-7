// node tools/pack_recipes.mjs path/to/2x4-square-atlas.png [2]
// Bake the gallery into RGB565. No filesystem or image codecs needed on the Pi.
import { execFileSync } from 'node:child_process';
import { mkdirSync, writeFileSync } from 'node:fs';

const atlas = process.argv[2];
if (!atlas) throw Error('Expected a square 2 by 4 contact sheet');
const out = new URL('../source/embedded/src/ces_ui/recipe_art/', import.meta.url);
mkdirSync(out, {recursive: true});
const dishes = process.argv[3] === '2' ?
    ['salmon', 'potato', 'veggies', 'croissant', 'wings', 'brownie', 'mushroom', 'apple'] :
    ['bake', 'roast', 'broil', 'pizza', 'grill', 'reheat', 'warm', 'cookies'];

for (const [i, dish] of dishes.entries()) {
    // Trim the small boundary between neighbouring photos.
    const crop = 'crop=iw/2-16:ih/4-16:iw/2*' + (i % 2) + '+8:ih/4*' + Math.floor(i/2) + '+8';
    const pixels = execFileSync('ffmpeg', ['-v', 'error', '-i', atlas, '-vf',
        crop + ',scale=420:210:flags=lanczos', '-frames:v', '1', '-pix_fmt', 'rgb565le', '-f', 'rawvideo', '-']);
    if (pixels.length !== 420 * 210 * 2) throw Error('Unexpected dimensions for ' + dish);
    writeFileSync(new URL('recipe_' + dish + '.rgb565', out), pixels);
}
