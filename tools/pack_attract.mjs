// Repack the brochure atlas and transparent cutouts for LVGL, offline.
// node tools/pack_attract.mjs Brochure-1.jpg path/to/layers
// The firmware only needs the resulting little-endian pixel planes.
import {execFileSync} from 'node:child_process';
import {writeFileSync} from 'node:fs';
import {join} from 'node:path';

const [, , brochure, layers] = process.argv;
if (!brochure || !layers) throw Error('Expected Brochure-1.jpg and the PNG layer directory');
const dest = new URL('../source/embedded/src/ces_ui/attract_art/', import.meta.url);

function pack(name, width, height, region) {
    const src = region ? brochure : join(layers, name + '.png');
    const filters = region ? ['crop=' + region.join(':')] : [];
    filters.push('scale=' + width + ':' + height + ':flags=lanczos');
    const rgba = execFileSync('ffmpeg', ['-v', 'error', '-i', src, '-vf', filters.join(','),
        '-frames:v', '1', '-pix_fmt', 'rgba', '-f', 'rawvideo', '-']);
    const count = width * height;
    if (rgba.length !== count * 4) throw Error('Wrong dimensions for ' + src);
    const data = Buffer.alloc(count * (region ? 2 : 3));
    for (let i = 0; i < count; ++i) {
        const p = i * 4;
        const rgb = ((rgba[p] >> 3) << 11) | ((rgba[p + 1] >> 2) << 5) | (rgba[p + 2] >> 3);
        data.writeUInt16LE(rgb, i * 2);
        if (!region) data[count * 2 + i] = rgba[p + 3];
    }
    const format = region ? '.rgb565' : '.rgb565a8';
    writeFileSync(new URL(name + format, dest), data);
}

// Original brand artwork in the 4151 x 2858 JPEG atlas (width, height, x, y).
pack('logos', 274, 36, [990, 130, 2618, 224]);
pack('title', 388, 86, [1092, 242, 2560, 428]);
pack('tagline', 388, 24, [1644, 102, 2292, 724]);
pack('display', 432, 350);
pack('board', 174, 142);
pack('robot', 206, 304);
pack('dog', 324, 216);
