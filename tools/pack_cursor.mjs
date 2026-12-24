// node tools/pack_cursor.mjs  (requires sharp only when rebuilding the artwork)
// Round duck and independent toy mallet. The LVGL animator pivots at the fist.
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
  <radialGradient id="eye" cx=".32" cy=".2" r=".88">
    <stop stop-color="#694337"/><stop offset=".6" stop-color="#221426"/>
    <stop offset=".84" stop-color="#1b1323"/><stop offset="1" stop-color="#834025"/>
  </radialGradient>
  <linearGradient id="cheek" x2="0" y2="1">
    <stop stop-color="#ff9455"/><stop offset="1" stop-color="#ff5c28"/>
  </linearGradient>
  <linearGradient id="beak" x2=".3" y2="1">
    <stop stop-color="#ffb43e"/><stop offset=".48" stop-color="#ff6c16"/><stop offset="1" stop-color="#e4410e"/>
  </linearGradient>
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

function eyes(mood) {
    return [32, 64].map((x, i) => {
        const closed = mood === 'bonk' || (mood === 'wink' && !i);
        if (closed) return stroke(i ? 'M69 43 L60 48 L69 52' : 'M27 43 L36 48 L27 52', ink, 4.2);
        if (mood === 'grin') return stroke(`M${x-5} 49 q5 -9 10 0`, ink, 4);
        const y = mood === 'ready' ? 49 : 47;
        const brow = mood === 'ready' ? stroke(i ? 'M58 40 l10 -4' : 'M26 36 l10 4', ink, 3.4) : '';
        return `<ellipse cx="${x}" cy="${y}" rx="5.8" ry="7" fill="url(#eye)"/>
            <circle cx="${x-1.7}" cy="${y-2.2}" r="2.1" fill="white"/>
            <circle cx="${x+2.2}" cy="${y+2.5}" r="1" fill="#ffdeb1"/>${brow}`;
    }).join('');
}

function face(mood) {
    const head = 'M23 26 C13 23 17 13 26 16 C24 5 38 5 37 18 C66 10 91 25 93 52 C96 77 79 87 51 87 C21 87 4 79 7 54 Q8 37 23 26 Z';
    const signal = 'M68 9 Q86 5 90 24 M67 17 Q78 15 81 25';
    const mouth = mood === 'ready' ?
        '<ellipse cx="48" cy="61" rx="4.6" ry="5.5" fill="#862125"/>' :
        mood === 'drag' ?
        '<path d="M40 59 Q47 65 56 58" stroke="#862125" stroke-width="3" fill="none"/><path d="M49 62 C48 72 57 70 55 60Z" fill="#ff8490" stroke="#952737" stroke-width="1.6"/>' :
        '<path d="M40 58 Q47 61 56 58 C54 71 42 71 40 58Z" fill="#681827"/><path d="M43.5 65 Q48 61 52.5 65 Q48 71 43.5 65" fill="#ff7891"/>';
    return `
    ${stroke(head, edge, 7)}
    ${stroke(signal, edge, 9)}
    <path d="${head}" fill="url(#sun)" stroke="${ink}" stroke-width="2.7"/>
    ${stroke('M13 48 Q16 36 26 31 M41 22 Q52 19 61 21', '#fff9aa', 3)}
    ${stroke(signal, ink, 5.3)}
    <path d="M17 69 Q28 82 51 80 Q77 81 88 66 Q83 84 51 85 Q22 85 17 69" fill="#e68312" opacity=".35"/>
    <g fill="url(#cheek)" stroke="#f78023" stroke-width="1">
        <ellipse cx="22" cy="61" rx="9.8" ry="10.3"/>
        <ellipse cx="76" cy="61" rx="10.3" ry="10.7"/>
    </g>
    ${stroke('M16.8 59 L18.7 55.8 M69.5 59 L72 55.8', '#ffc07c', 1.8)}
    ${eyes(mood)}
    <path d="M35 59 C35 54 40 55 42 52 C46 47 51 47 55 52 C58 55 62 53 62 59 C62 63 58 62 56 66 C52 74 43 74 39 66 C38 64 34 63 35 59Z" fill="url(#beak)" stroke="#b73716" stroke-width="1.7"/>
    ${mouth}
    ${stroke('M43 54 Q46 50 49 51', '#ffca76', 2.4)}
    `;
}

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

async function pack(name, width, height, body) {
    const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${width*4}" height="${height*4}" viewBox="0 0 ${name === 'mallet' ? '70 48' : '100 100'}" stroke-linecap="round" stroke-linejoin="round">${defs}${body}</svg>`;
    const data = await sharp(Buffer.from(svg)).resize(width, height).ensureAlpha().raw().toBuffer();
    const pixels = Buffer.alloc(width * height * 3);
    for (let i = 0; i < width * height; ++i) {
        const j = i * 4;
        pixels.writeUInt16LE((data[j] >> 3) << 11 | (data[j+1] >> 2) << 5 | data[j+2] >> 3, i * 2);
        pixels[width * height * 2 + i] = data[j+3];
    }
    writeFileSync(new URL('duck_' + name + '.rgb565a8', out), pixels);
}

for (const mood of ['fly', 'ready', 'bonk', 'drag', 'grin', 'wink'])
    await pack(mood, 84, 84, face(mood));
await pack('mallet', 70, 48, mallet);
