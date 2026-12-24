// Pre-render a small articulated duck bill. One atlas fits all three costumes.
// Coordinates are local to the hinge, +y is down and +z faces the camera.
import {writeFileSync} from 'node:fs';
const size = 64, frames = 32, aa = 4;
const clamp = x => Math.max(0, Math.min(1, x));
const sq = x => x*x;
const dome = x => Math.sqrt(Math.max(0, 1-x*x));
const gauss = (x,y) => Math.exp(-x*x-y*y);
const mix = (a,b,t) => a.map((c,i) => c+(b[i]-c)*t);

function section(x, open) {
    const u = Math.abs(x);
    const cap = dome(Math.max(u-15,0)/7.8);
    const ridge = Math.exp(-Math.pow(Math.abs(x/8.2),2.35));
    const arch = dome(x/(14+open*.3));
    const lift = open*2.6*sq(dome(x/22.8));
    const seam = (3.55-1.65*ridge)*cap - lift;
    const top = -(6.3+6.2*ridge)*cap - lift - 2*open*ridge;
    const edge = seam - arch*(.48+open*4.4);
    const lip = seam + arch*(.48+open*(15.4+3.6*arch));
    const base = (6.3 + 6.45*sq(dome(x/17)))*cap + open*(15.2*sq(dome(x/17)));
    return {top,edge,lip,base,cap};
}

// Convex upper shell and a rolled lower rim. Recompute surface normals at
// each jaw angle for a broad softbox highlight and warm reflected fill.
function surface(x,y,open,upper) {
    const {top,edge,lip,base,cap} = section(x,open);
    const t = upper ? (y-top)/(edge-top) : (y-lip)/(base-lip);
    return dome(t*2-1)*cap*(upper ? 6.1 : 3.5) + 2*dome(x/23);
}
function shade(x,y,open,upper) {
    const z = surface(x,y,open,upper);
    const dx = (surface(x-.12,y,open,upper)-z)/.12;
    const dy = (surface(x,y-.12,open,upper)-z)/.12;
    const r = 1/Math.sqrt(dx*dx+dy*dy+1);
    const light = clamp((-.32*dx-.78*dy+.54)*r);
    const spec = Math.pow(clamp((-.19*dx-.445*dy+.875)*r),21);
    const fill = clamp(.22+r*.53+light*.47);
    const rgb = mix([146,36,6], [255,120,24], fill);
    const glint = .22*spec + .23*gauss((x+3)/3.3, (y+7+open*5)/1.35)
        + .38*open*gauss((x+1)/6,(y-4.5-open*17)/1.1);
    return mix(rgb,[255,222,162],glint);
}

function sample(x,y,open) {
    const {top,edge,lip,base,cap} = section(x,open);
    if (!cap || y<top || y>base) {
        // Contact shadow on the flocked cheeks.
        const h = Math.max(0,y-base-1.4);
        const a = y>0 ? .22*gauss(x/17,h/3.2) : 0;
        return [128,55,3,a];
    }
    if (y<=edge) {
        const rgb = shade(x,y,open,true);
        return [...mix(rgb,[159,37,0],.42*Math.exp(-(edge-y)*.8)),1];
    }
    if (y>=lip) {
        const rgb = shade(x,y,open,false);
        const shadow = (.8-.7*open)*Math.exp(-(y-lip)/2.8);
        return [...mix(rgb,[163,40,6],shadow),1];
    }
    const depth = clamp((y-edge)/Math.max(1,lip-edge));
    let inside = mix([66,10,4],[161,42,21],.25+depth*.7);
    const tongue = dome(x/11.6);
    const tip = 4.8 + 13.8*open - (2.5+9.6*open)*tongue + .8*open*gauss(x/2,0);
    if (tongue && y>tip) {
        const t = clamp((y-tip)/(3+7*open));
        const shine = .25*gauss((x+4)/4,(t-.65)*3);
        inside = mix([162,39,38],[255,132,118],.25+.57*t+shine);
    }
    const occlusion = Math.min(y-edge,lip-y);
    return [...mix(inside,[151,43,5],Math.exp(-occlusion*.85)),1];
}

// LVGL RGB565A8 is planar. Supersample in premultiplied alpha.
const pixels = size*size;
const atlas = Buffer.alloc(pixels*3*frames);
for (let f=0; f<frames; f++) {
    const start = f*pixels*3;
    for (let i=0; i<pixels; i++) {
        let R=0, G=0, B=0, A=0;
        for (let j=0; j<aa*aa; j++) {
            const x = i%size-size/2+(j%aa+.5)/aa;
            const y = Math.floor(i/size)-size/2+(Math.floor(j/aa)+.5)/aa;
            const [r,g,b,a] = sample(x,y,f/(frames-1));
            R+=r*a; G+=g*a; B+=b*a; A+=a;
        }
        if (!A) continue;
        atlas.writeUInt16LE((R/A>>3)<<11 | (G/A>>2)<<5 | (B/A>>3),start+i*2);
        atlas[start+2*pixels+i] = Math.round(255*A/(aa*aa));
    }
}
writeFileSync(new URL('../../source/embedded/src/ces_ui/pet_art/bill.frames',import.meta.url),atlas);
