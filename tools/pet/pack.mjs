// Run with Node and sharp from the workspace root. The 3 x 4 sheets
// travel with the project. Only the packed assets go into the Pi build.
import './bill.mjs';
import {fileURLToPath} from 'node:url';
import {createRequire} from 'node:module';
import {writeFileSync, mkdirSync} from 'node:fs';
const sharp = createRequire(import.meta.url)('sharp');
const out = new URL('../../source/embedded/src/ces_ui/pet_art/',import.meta.url);
mkdirSync(out,{recursive:true});
const width=256, height=264;
const raw=(w,h)=>({raw:{width:w,height:h,channels:4}});
function sprite(name,data) {
    const n=data.length/4, bytes=Buffer.alloc(3*n);
    for(let i=0;i<n;i++) {
        const [r,g,b,a]=data.subarray(i*4,i*4+4);
        bytes.writeUInt16LE((r>>3)<<11 | (g>>2)<<5 | b>>3,2*i);
        bytes[2*n+i]=a;
    }
    writeFileSync(new URL(name+'.rgb565a8',out),bytes);
}
function u32(v){const b=Buffer.alloc(4);b.writeUInt32LE(v);return b;}
async function packFrame(image) {
    // Preserve the antialiased silhouette separately from JPEG colour.
    const runs=[];
    let last=-1;
    for(let i=3;i<image.length;i+=4) {
        const a=image[i];
        if(last===a && runs[runs.length-2]<255) runs[runs.length-2]++;
        else runs.push(1,last=a);
    }
    // Dilate colours into the transparent gutter to avoid black JPEG fringes.
    const pixels=Buffer.from(image);
    for(let pass=0;pass<3;pass++) {
        const src=Buffer.from(pixels);
        for(let i=4*width;i<pixels.length-4*width;i+=4) {
            if(src[i+3])continue;
            for(const j of [i-4,i+4,i-4*width,i+4*width]){
                if(!src[j+3])continue;
                src.copy(pixels,i,j,j+4); break;
            }
        }
    }
    const jpeg=await sharp(pixels,raw(width,height)).removeAlpha().jpeg({quality:95,chromaSubsampling:'4:4:4'}).toBuffer();
    return Buffer.concat([u32(jpeg.length),u32(runs.length),jpeg,Buffer.from(runs)]);
}

// Keep the pose order in ces_pet_frames.h. The shared changing-room album
// has three poses. The speech overlay is rendered separately in bill.mjs.
async function readSheet(sheet, frames) {
    const suit=sheet.replace(/^(moods|scenes)-/,'');
    const {data,info}=await sharp(fileURLToPath(new URL(sheet+'.png',import.meta.url))).ensureAlpha().raw().toBuffer({resolveWithObject:true});
    const w=info.width,h=info.height;
    const rows=suit==='bashful'?1:4;
    // Locate the empty gutters around the individual poses. Some antennae
    // extend a few pixels across the ideal 1/4-height boundaries.
    const edges=[0];
    for(let r=1;r<rows;r++) {
        let best=1e8,at=0;
        for(let y=Math.round(r*h/4)-40;y<=Math.round(r*h/4)+30;y++) {
            let score=Math.abs(y-r*h/4)*.05;
            for(let x=0;x<w;x++) if(data[4*(y*w+x)+3]>100)score++;
            if(score<best){best=score;at=y;}
        }
        edges.push(at);
    }
    edges.push(h);
    for(let frame=0;frame<rows*3;frame++) {
        const row=Math.floor(frame/3),col=frame%3;
        const left=Math.round(w*col/3),right=Math.round(w*(col+1)/3);
        let x1=w,y1=h,x2=0,y2=0;
        for(let y=edges[row];y<edges[row+1];y++) for(let x=left;x<right;x++){
            if(data[(y*w+x)*4+3]<84) continue;
            x1=Math.min(x1,x);x2=Math.max(x2,x);y1=Math.min(y1,y);y2=Math.max(y2,y);
        }
        if(y2-y1<200||x2-x1<125)throw Error('empty pose '+frame);
        const tall=rows===1?252:sheet!==suit?248:frame===8?219:frame===6?236:248;
        const scale=Math.min(tall/(y2-y1+1),242/(x2-x1+1));
        const tw=Math.round((x2-x1+1)*scale),th=Math.round((y2-y1+1)*scale);
        const rgba=await sharp(data,raw(w,h)).extract({left:x1,top:y1,width:x2-x1+1,height:y2-y1+1})
            .resize(tw,th,{fit:'fill'}).raw().toBuffer();
        const pixels=Buffer.alloc(width*height*4);
        const dx=Math.round((width-tw)/2),dy=257-th;
        for(let y=0;y<th;y++) for(let x=0;x<tw;x++){
            const i=(y*tw+x)*4,j=((y+dy)*width+x+dx)*4;
            const alpha=Math.round(Math.max(0,Math.min(1,(rgba[i+3]-18)/226))*15)*17;
            if(alpha){pixels[j]=rgba[i];pixels[j+1]=rgba[i+1];pixels[j+2]=rgba[i+2];pixels[j+3]=alpha;}
        }
        frames.push(await packFrame(pixels));
        if(rows===4 && sheet===suit && frame===1) {
            const portrait=await sharp(pixels,raw(width,height)).extract({left:33,top:5,width:190,height:190})
                .resize(64,64).raw().toBuffer();
            sprite('pet_'+suit,portrait);
        }
    }
    console.log(sheet,edges);
}

for(const suit of ['classic','lobster','panda','bashful']) {
    const frames=[];
    await readSheet(suit,frames);
    if(suit!=='bashful'){
        await readSheet('moods-'+suit,frames);
        await readSheet('scenes-'+suit,frames);
    }
    // Index into the read-only album without touching earlier JPEG pages.
    const offsets=[4*(frames.length+1)];
    for(const frame of frames) offsets.push(offsets.at(-1)+frame.length);
    const album=Buffer.concat([...offsets.map(u32),...frames]);
    console.log(suit,frames.length,album.length);
    writeFileSync(new URL(suit+'.frames',out),album);
}

// Small controls and effects rendered independently of the character.
async function icon(name,w,h,body) {
    const svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w*4+'" height="'+h*4+'" viewBox="0 0 '+w+' '+h+'">'+body+'</svg>';
    sprite('pet_'+name,await sharp(Buffer.from(svg)).resize(w,h).ensureAlpha().raw().toBuffer());
}
await icon('heart',24,24,`<defs><radialGradient id="a" cx=".34" cy=".26" r=".76"><stop stop-color="#ffaaa0"/><stop offset=".55" stop-color="#ff5c54"/><stop offset="1" stop-color="#e33046"/></radialGradient></defs>
<path fill="url(#a)" d="M12 22 C9 20 1 14 1 8 Q1 3 6 2 Q10 2 12 6 Q14 2 18 2 Q23 3 23 8 C23 14 15 20 12 22"/>
<path d="M4 8 Q4 5 7 5" fill="none" stroke="#ffe1d5" stroke-width="1.8" stroke-linecap="round"/>`);
await icon('cookie',56,56,`<defs><radialGradient id="a" cx=".33" cy=".23" r=".74"><stop stop-color="#ffe599"/><stop offset=".68" stop-color="#feb85b"/><stop offset="1" stop-color="#de7829"/></radialGradient></defs>
<circle cx="28" cy="30" r="24" fill="#a74918"/><circle cx="28" cy="27" r="24" fill="url(#a)"/>
${Array.from({length:45},(_,i)=>{let a=i*2.4,r=3.24*Math.sqrt(i+1);return '<circle cx="'+(28+Math.sin(a)*r)+'" cy="'+(27+Math.cos(a)*r)+'" r=".86" fill="#be6120" opacity=".52"/>'}).join('')}
${[[16,17,4],[31,11,3],[40,21,4.4],[25,28,4],[12,32,2.8],[35,39,4],[21,43,2.5]].map(([x,y,r])=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="#693422"/><circle cx="'+(x-1)+'" cy="'+(y-1)+'" r="'+r*.55+'" fill="#965339"/>').join('')}`);
function softSpot(name,w,h,falloff) {
    const spot=Buffer.alloc(w*h*4);
    for(let y=0;y<h;y++) for(let x=0;x<w;x++){
        const j=(y*w+x)*4;
        spot[j]=spot[j+1]=spot[j+2]=255;
        spot[j+3]=Math.round(255*falloff(2*x/w-1,2*y/h-1));
    }
    sprite('pet_'+name,spot);
}
softSpot('pool',224,64,(x,y)=>Math.max(0,1-x*x-y*y)**2);
softSpot('shadow',210,38,(x,y)=>.58*Math.max(0,1-x*x-y*y)**3+.42*Math.max(0,1-x*x*3-y*y*6)**3);

// Tiny, antialiased reaction marks are independent of the outfit and pose.
await icon('spark',32,32,`<defs><radialGradient id="glow"><stop stop-color="#fffbd3"/><stop offset=".5" stop-color="#ffcf48" stop-opacity=".42"/><stop offset="1" stop-color="#f8931c" stop-opacity="0"/></radialGradient></defs>
<circle cx="16" cy="16" r="16" fill="url(#glow)"/>
<path fill="#fff8aa" stroke="#ffb637" stroke-width="1.1" d="M16 2 Q18 14 28 16 Q18 18 16 30 Q14 18 4 16 Q14 14 16 2Z"/>`);
await icon('temper',40,40,`<g transform="rotate(12 20 20)" fill="none" stroke-linecap="round" stroke-linejoin="round">
<path id="p" stroke="#cf3f24" stroke-width="6" d="M16 6 Q16 16 6 16 M24 6 Q24 16 34 16 M6 24 Q16 24 16 34 M34 24 Q24 24 24 34"/>
<path transform="translate(0 -1)" stroke="#ff8061" stroke-width="3.5" d="M16 6 Q16 16 6 16 M24 6 Q24 16 34 16 M6 24 Q16 24 16 34 M34 24 Q24 24 24 34"/></g>`);
