// node tools/pack_cursor.mjs  (requires sharp only when rebuilding the artwork)
// Round duck and independent toy mallet. The LVGL animator pivots at the fist.
import {fileURLToPath} from 'node:url';
import {createRequire} from 'node:module';
import {mkdirSync, writeFileSync} from 'node:fs';

const sharp = createRequire(import.meta.url)('sharp');
const out = new URL('../source/embedded/src/ces_ui/cursor_art/', import.meta.url);
mkdirSync(out, {recursive: true});

const defs = `<defs>
  <radialGradient id="sun" cx=".36" cy=".23" r=".78">
    <stop stop-color="#fff994"/><stop offset=".45" stop-color="#ffe24a"/>
    <stop offset=".79" stop-color="#ffca17"/><stop offset="1" stop-color="#f39413"/>
  </radialGradient>
  <linearGradient id="red" x2="1" y2=".1">
    <stop stop-color="#ce1f22"/><stop offset=".23" stop-color="#ff5f37"/>
    <stop offset=".54" stop-color="#ff4931"/><stop offset="1" stop-color="#c41b36"/>
  </linearGradient>
  <linearGradient id="gold" x2="0" y2="1">
    <stop stop-color="#fff1a4"/><stop offset=".42" stop-color="#ffd949"/><stop offset="1" stop-color="#ee7a11"/>
  </linearGradient>
</defs>`;
const ink = '#4a2330';
const edge = '#fff9e7';
const stroke = (d, color, width) => `<path d="${d}" fill="none" stroke="${color}" stroke-width="${width}"/>`;

const mallet = `
    <path d="M3 10 Q3 6 9 6 H24 Q30 6 30 11 V19 H42 Q49 11 58 15 Q68 17 65 26 Q64 37 52 35 Q45 35 43 29 H30 V37 Q30 42 24 42 H9 Q3 42 3 37Z" fill="${edge}" stroke="${edge}" stroke-width="4"/>
    <rect x="19" y="19" width="44" height="10" rx="5" fill="url(#gold)" stroke="${ink}" stroke-width="2"/>
    <rect x="5" y="9" width="22" height="29" rx="7" fill="url(#red)" stroke="${ink}" stroke-width="2.5"/>
    <g stroke="${ink}" stroke-width="2.3" fill="url(#red)">
        <rect x="2.8" y="5" width="26.5" height="10.5" rx="5"/>
        <rect x="2.8" y="32.5" width="26.5" height="10.5" rx="5"/>
    </g>
    ${stroke('M8 8.6 H15 M8 36 H15 M9 19 V25', '#ffb090', 2.3)}
    <path d="M16 16 L18.8 21 L24 22 L20.1 26 L20.8 31 L16 28.5 L11 31 L12 26 L8 22 L13.3 21Z" fill="#ffe477" stroke="#b63819" stroke-width="1"/>
    <path d="M53 15 Q65 11 66 23 Q67 35 55 35Z" fill="#4973ff" stroke="${ink}" stroke-width="2.2"/>
    <path d="M43 22 C42 13 55 10 59 18 Q62 24 58 32 C53 39 41 34 43 28 Q38 24 43 22Z" fill="url(#sun)" stroke="${ink}" stroke-width="2.2"/>
    ${stroke('M43 22 Q45 21 48 22 M43 28 L47 28', '#be550f', 1.6)}
    ${stroke('M47 18 Q49 16 52 17', '#fff595', 2.2)}
`;

function pack(name, width, height, data) {
    const pixels = Buffer.alloc(width * height * 3);
    for (let i = 0; i < width * height; ++i) {
        const j = i * 4;
        pixels.writeUInt16LE((data[j] >> 3) << 11 | (data[j+1] >> 2) << 5 | data[j+2] >> 3, i * 2);
        pixels[width * height * 2 + i] = data[j+3];
    }
    writeFileSync(new URL('duck_' + name + '.rgb565a8', out), pixels);
}

// Keep the original 84 px pivot and a narrow ivory edge on dark controls.
const sheet = sharp(fileURLToPath(new URL('./pet/cursor.png', import.meta.url)));
const {width, height} = await sheet.metadata();
const cell = width / 3;
if (!Number.isInteger(cell) || height !== cell * 2) throw Error('Expected a 3 x 2 cursor sheet');
const moods = ['fly', 'ready', 'bonk', 'drag', 'grin', 'wink'];
for (const [i, mood] of moods.entries()) {
    const face = await sheet.clone().extract({
        left: (i % 3) * cell, top: Math.floor(i / 3) * cell, width: cell, height: cell
    }).resize(84, 84).ensureAlpha().png().toBuffer();
    // Eroding the black background expands the white alpha mask by one pixel.
    const alpha = await sharp(face).extractChannel('alpha').erode(1).raw().toBuffer();
    const rim = await sharp({create: {width: 84, height: 84, channels: 3, background: edge}})
        .joinChannel(alpha, {raw: {width: 84, height: 84, channels: 1}}).png().toBuffer();
    const data = await sharp(rim).composite([{input: face}]).raw().toBuffer();
    pack(mood, 84, 84, data);
}

const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="280" height="192" viewBox="0 0 70 48" stroke-linecap="round" stroke-linejoin="round">${defs}${mallet}</svg>`;
pack('mallet', 70, 48, await sharp(Buffer.from(svg)).resize(70, 48).ensureAlpha().raw().toBuffer());
