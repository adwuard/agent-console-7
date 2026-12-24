// node tools/pack_camera.mjs
// Keep a single, bounded memory JPEG decoder on the Pi. The MCP snapshot
// is sampled from the final frame of the exact same 24 fps source video.
import { execFileSync } from 'node:child_process';
import { writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

const folder = new URL('../source/embedded/src/ces_ui/camera_art/', import.meta.url);
for (const name of ['pizza', 'cookies']) {
    const mp4 = fileURLToPath(new URL('../docs/oven/video/' + name + '.mp4', import.meta.url));
    const encode = (filter, quality) => execFileSync('ffmpeg', ['-loglevel', 'error',
        '-i', mp4, '-vf', filter, '-fps_mode', 'passthrough', '-pix_fmt', 'yuvj420p',
        '-q:v', String(quality), '-huffman', 'default', '-f', 'mjpeg', '-'], {maxBuffer: 4000000});
    const video = encode('fps=12,scale=576:324:flags=lanczos', 6);
    const frames = [];
    for (let pos = 0; pos < video.length;) {
        const end = video.indexOf(Buffer.from([255,217]), pos);
        if (end < 0 || video.readUInt16BE(pos) !== 0xffd8) throw Error('Bad JPEG stream');
        frames.push(video.subarray(pos, end + 2));
        pos = end + 2;
    }
    if (frames.length !== 39) throw Error('Expected 3.25s of footage');
    let key;
    for (let q = 4; q <= 20; q++) {
        key = encode('reverse,trim=end_frame=1,scale=288:162:flags=lanczos', q);
        if (key.length <= 5400) break;
    }
    if (key.length > 5400) throw Error('MCP snapshot exceeds base64 budget');
    // Length-prefixed JPEGs. Snapshot first, then preview frames.
    const data = [key, ...frames].flatMap(frame => {
        const size = Buffer.alloc(4);
        size.writeUInt32LE(frame.length);
        return [size, frame];
    });
    writeFileSync(new URL(name + '.frames', folder), Buffer.concat(data));
    console.log(name, frames.length, video.length, key.length);
}
