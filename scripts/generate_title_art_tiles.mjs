// Full-screen Starport Trader splash using the canonical glyph source.
// GPL-2.0-or-later.
import {readFileSync,writeFileSync} from "node:fs";
import {CONSOLE_GLYPHS,HEADING_GLYPHS} from "./ui_glyphs.mjs";
const W=160,H=144,pixels=new Uint8Array(W*H),attrs=new Uint8Array(360).fill(1);
const p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)pixels[y*W+x]=c;};
function rect(x,y,w,h,c){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);}
function line(x,y,X,Y,c){let dx=Math.abs(X-x),dy=-Math.abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,e=dx+dy;while(true){p(x,y,c);if(x===X&&y===Y)break;let q=e*2;if(q>=dy){e+=dy;x+=sx;}if(q<=dx){e+=dx;y+=sy;}}}
function ramp(x,y,w,h,a){for(let j=y/8;j<(y+h)/8;j++)for(let i=x/8;i<(x+w)/8;i++)attrs[j*20+i]=a;}
function centered(word,glyphs,y,scale,gap,color,metal=false){
 const widths=[...word].map(c=>glyphs[c][0].length*scale);
 let x=Math.floor((W-widths.reduce((a,b)=>a+b,0)-(word.length-1)*gap)/2);
 for(let k=0;k<word.length;k++){
  const glyph=glyphs[word[k]];
  // Preserve canonical glyphs; a restrained offset shadow and two-tone face.
  if(metal)for(let j=0;j<glyph.length;j++)for(let i=0;i<glyph[j].length;i++)if(glyph[j][i]==="1")rect(x+i*scale+1,y+j*scale+1,scale,scale,1);
  for(let j=0;j<glyph.length;j++)for(let i=0;i<glyph[j].length;i++)if(glyph[j][i]==="1")rect(x+i*scale,y+j*scale,scale,scale,metal&&j>=3?2:color);
  x+=widths[k]+gap;
 }
}
// Exact canonical medium capital geometry at 2x, open sky, no frame.
ramp(0,8,160,40,2);
centered("STARPORT",HEADING_GLYPHS,14,2,3,3,true);
centered("TRADER",HEADING_GLYPHS,33,2,4,3,true);
for(const [x,y,c] of [[7,6,1],[145,6,2],[13,21,1],[148,35,1],[25,55,2],[12,77,1],[57,62,1],[79,53,2],[148,53,1],[33,113,1],[7,118,1],[52,119,2],[70,70,1],[4,92,1]])p(x,y,c);
line(25,53,25,57,2);line(23,55,27,55,1);p(25,55,3);
// Reuse the actual frontier approach artwork. Crop the planet and viewfinder
// corner marks; preserve the native-width architecture and apron, with
// 40 screen rows of nearest-neighbor vertical projection.
const vista=readFileSync(new URL("../src/arrival_vista_0_tiles.h",import.meta.url),"utf8");
function numbers(name){
 const m=vista.match(new RegExp("static const uint8_t "+name+"\\[\\d+u?\\]=\\{([\\s\\S]*?)\\};"));
 if(!m)throw Error("Missing vista data "+name);
 return [...m[1].matchAll(/\d+/g)].map(x=>Number(x[0]));
}
const vp=numbers("vista_common").concat(numbers("vista_extra_0"));
if(vp.length<175*16||vp.length%16)throw Error("Frontier tile patterns are missing");
const vm=[...vista.match(/vista_maps\[5\]\[280\]=\{\s*\{([\s\S]*?)\}/)[1].matchAll(/\d+/g)].map(x=>Number(x[0]));
if(vm.length!==280)throw Error("Frontier map dimensions");
function terrainPixel(x,y){
 // The source arrival viewfinder is not part of the scenery. Replace
 // just its edge strips with neighboring real landing-apron pixels.
 if(y>=101&&x<16)x+=16;
 if(y>=101&&x>=144)x-=16;
 const t=vm[(y>>3)*20+(x>>3)]*16+(y&7)*2,bit=7-(x&7);
 return ((vp[t]>>bit)&1)|(((vp[t+1]>>bit)&1)<<1);
}
const ridge=[[0,77],[10,70],[24,65],[37,66],[49,76],[63,68],[77,77],[96,67],[116,64],[135,69],[159,72]];
function ridgeAt(x){for(let k=1;k<ridge.length;k++)if(x<=ridge[k][0]){
 const [a,b]=ridge[k-1],[c,d]=ridge[k];return Math.ceil(b+(d-b)*(x-a)/(c-a));
}return 72;}
ramp(48,48,112,40,3);
for(let y=88;y<128;y++){
 const sy=64+Math.floor((y-88)*48/40);
 for(let x=0;x<160;x++){
  if(sy<ridgeAt(x))continue;
  p(x,y,terrainPixel(x,sy));
  attrs[(y>>3)*20+(x>>3)]=y>=120?5:4;
 }
}
if(pixels.slice(88*W,128*W).filter(v=>v).length<1800)throw Error("Frontier scenery was not rendered");
// The primary action has its own warm base ink (palette 0). The
// secondary prompt keeps the approved blue-to-gold glint unchanged.
ramp(0,128,160,8,0);ramp(0,136,160,8,1);
const prompts=["PRESS START","START: RESUME","VIEW LAST RESULT","SAVE UNREADABLE"];
// Align native canonical thin lettering to reusable 8px cells. Keep
// every prompt variant while freeing tiles for the full-color terrain.
function promptLine(word,y,color){
 const x=Math.floor((20-word.length)/2)*8;
 for(let k=0;k<word.length;k++){
  const g=CONSOLE_GLYPHS[word[k]],start=x+k*8+Math.floor((8-g[0].length)/2);
  for(let j=0;j<g.length;j++)for(let i=0;i<g[j].length;i++)if(g[j][i]==="1")p(start+i,y+j,color);
 }
}
promptLine(prompts[0],129,3);
promptLine("SELECT: MENU",137,2);
// Rotation uses longitude on a sphere, not rotation of the disk or ring.
const moonPhases=16,moonBackdrop=pixels.slice();
function moon(phase){
 pixels.set(moonBackdrop);
 const cx=119,cy=68,R=20,angle=phase*2*Math.PI/moonPhases;
 function orbit(front){
  for(let x=78;x<160;x++){
   const dx=(x-118)/41;if(Math.abs(dx)>1)continue;
   const y=Math.round(69-(x-118)*0.24+(front?1:-1)*8*Math.sqrt(1-dx*dx));
   if(y>=48&&y<88){p(x,y,front?3:1);if(front&&y+1<88)p(x,y+1,2);}
  }
 }
 orbit(false);
 for(let y=48;y<88;y++)for(let x=88;x<152;x++){
  const dx=x-cx,dy=y-cy,d=dx*dx+dy*dy;if(d>R*R)continue;
  const light=-dx*2-dy*2;
  let c=light>23?2:1;
  if(light>=17&&light<=29)c=((x+y)&1)?2:1;
  // Uneven continents and cloud bands move across the lit hemisphere,
  // projected into foreshortened longitudes toward the edges.
  const lat=dy/R,lon=Math.atan2(dx,Math.sqrt(Math.max(0,R*R-d)))+angle;
  const surface=Math.sin(2*lon+lat*4)+0.55*Math.sin(3*lon-lat*5)+0.25*Math.cos(5*lon+lat*2);
  const band=Math.sin(lat*11+0.65*Math.sin(lon*2));
  if(d<(R-3)*(R-3)&&light>25){
   if(surface>0.55&&band>0.15)c=3;
   else if(surface<-0.7)c=1;
  }
  if(d>=(R-2)*(R-2)&&light>8)c=3;
  else if(d>=(R-1)*(R-1)&&light<=8)c=2;
  p(x,y,c);
 }
 orbit(true);
}
// Intern mirrored static patterns. Animated cells have one reserved tile
// each, with stable map IDs and sixteen complete pattern frames.
const raw=(x,y)=>{let t=[];for(let j=0;j<8;j++){let l=0,h=0;for(let i=0;i<8;i++){let c=pixels[(y+j)*W+x+i];l=l*2+(c&1);h=h*2+(c>>1);}t.push(l,h);}return t;};
const frames=[];
for(let phase=0;phase<moonPhases;phase++){
 moon(phase);
 frames.push(Array.from({length:360},(_,i)=>raw((i%20)*8,Math.floor(i/20)*8)));
}
moon(0);
const moving=[];
for(let i=0;i<360;i++)if(frames.some(f=>f[i].join(",")!==frames[0][i].join(",")))moving.push(i);
if(moving.some(i=>i<120||i>=220))throw Error("Moon escaped its tile rows");
const movingSet=new Set(moving);

const data=[],map=[],outAttrs=[],lookup=new Map();
function flip(t,f){let a=[];for(let y=0;y<8;y++){let src=(f&64)?7-y:y;for(let j=0;j<2;j++){let v=t[src*2+j];if(f&32){let n=0;for(let k=0;k<8;k++)n=(n<<1)|((v>>k)&1);v=n;}a.push(v);}}return a;}
function intern(x,y){let t=raw(x,y),k=t.join(",");if(!lookup.has(k)){let n=data.length;data.push(t);for(let f of [0,32,64,96]){let q=flip(t,f).join(",");if(!lookup.has(q))lookup.set(q,[n,f]);}}let [n,f]=lookup.get(k);if(flip(data[n],f).join(",")!==k)throw Error("tile mismatch");return [n,attrs[y/8*20+x/8]|8|f];}
for(let y=0;y<H;y+=8)for(let x=0;x<W;x+=8){let i=map.length;if(movingSet.has(i)){map.push(-1);outAttrs.push(attrs[i]|8);continue;}let [n,a]=intern(x,y);map.push(n);outAttrs.push(a);}
const promptTiles=[],promptAttrs=[];
for(const prompt of prompts){rect(0,128,160,8,0);promptLine(prompt,129,3);for(let x=0;x<W;x+=8){let [n,a]=intern(x,128);promptTiles.push(n);promptAttrs.push(a);}}
const moonFirst=data.length;
for(const i of moving){map[i]=data.length;data.push(frames[0][i]);}
const moonPatterns=frames.flatMap(f=>moving.flatMap(i=>f[i]));
// Only actual small amber lamp clusters on the original landing apron
// may flicker. Palette 7 replaces ink 3 alone, so no terrain changes.
const lightCols=[6,7,9,10,12,13,15,17];
for(const col of lightCols){
 const i=15*20+col,pattern=frames[0][i];
 let lit=0;
 for(let y=0;y<8;y++)for(let x=0;x<8;x++)
  if(((pattern[2*y]>>(7-x))&1)&&((pattern[2*y+1]>>(7-x))&1))lit++;
 if((outAttrs[i]&7)!==5||lit<1||lit>3)throw Error("Invalid apron lamp "+col);
}
if(data.length>=224||map.length!==360)throw Error("Title bank budget "+data.length);
if(!moving.length||moving.length>32)throw Error("Moon upload budget "+moving.length);

function array(n,a){return "static const uint8_t "+n+"["+a.length+"] = {\n"+Array.from({length:Math.ceil(a.length/16)},(_,i)=>"    "+a.slice(i*16,i*16+16).map(v=>"0x"+v.toString(16).padStart(2,"0")).join(", ")+",").join("\n")+"\n};\n";}
writeFileSync(new URL("../src/title_art_tiles.h",import.meta.url),"/* Generated by scripts/generate_title_art_tiles.mjs. GPL-2.0-or-later. */\n\n"+array("title_patterns",data.flat())+"\n"+array("title_tiles",map)+"\n"+array("title_attrs",outAttrs)+"\n"+array("title_prompt_tiles",promptTiles)+"\n"+array("title_prompt_attrs",promptAttrs)+"\n#define ST_TITLE_MOON_FIRST "+moonFirst+"u\n#define ST_TITLE_MOON_COUNT "+moving.length+"u\n#define ST_TITLE_MOON_PHASES "+moonPhases+"u\n"+array("title_moon_patterns",moonPatterns)+"\n#define ST_TITLE_LAMP_COUNT "+lightCols.length+"u\n"+array("title_lamp_cols",lightCols));
