// Full-screen Starport Trader splash using the canonical glyph source.
// GPL-2.0-or-later.
import {writeFileSync} from "node:fs";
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
// Single clean planet silhouette and orbit; one shared atmospheric ramp.
ramp(48,48,112,80,3);
const cx=119,cy=79,R=30;
function ellipse(front){
 for(let x=76;x<=159;x++){
  const dx=(x-118)/42;if(Math.abs(dx)>1)continue;
  const y=Math.round(80-(x-118)*0.26+(front?1:-1)*9*Math.sqrt(1-dx*dx));
  p(x,y,front?3:1);if(front)p(x,y+1,2);
 }
}
ellipse(false);
for(let y=48;y<128;y++)for(let x=48;x<160;x++){
 const dx=x-cx,dy=y-cy,d=dx*dx+dy*dy;if(d>R*R)continue;
 const light=-dx*2-dy*2;
 // Keep the dark side legible against space. Soften the terminator in
 // a narrow band; no noisy full-field dithering.
 let c=light>33?2:1;
 if(light>=24&&light<=43)c=((x+y)&1)?2:1;
 const band=y+Math.floor(dx*dx/100)+Math.floor(dx/8);
 if(light>55&&((band>=66&&band<69)||(band>=86&&band<88)))c=3;
 if(d>=(R-2)*(R-2)&&light>8)c=3;
 else if(d>=(R-1)*(R-1)&&light<=8)c=2;
 p(x,y,c);
}
ellipse(true);
// Grounded starport: layered horizon, low terminal, broad landing apron.
ramp(0,104,160,24,5);
const ridge=[[0,109],[12,105],[21,108],[34,104],[44,108],[57,106],[67,109],[82,106],[96,110],[112,105],[124,108],[139,104],[159,109]];
for(let k=0;k<ridge.length-1;k++){
 const [x,y]=ridge[k],[X,Y]=ridge[k+1];
 for(let u=x;u<=X;u++){const z=Math.round(y+(Y-y)*(u-x)/(X-x));rect(u,z,1,112-z,1);}
}
rect(0,112,160,16,1);line(0,112,159,112,2);
rect(7,106,22,5,2);line(7,106,29,106,3);
rect(12,108,4,2,0);rect(20,108,5,2,0);
line(18,106,18,104,3);
line(0,123,38,116,2);line(38,116,89,116,2);line(89,116,130,123,2);
line(0,124,159,124,2);
for(const x of [9,35,62,89,116,143]){rect(x,123,3,1,3);p(x+1,122,2);}
line(38,117,22,122,1);line(89,117,105,122,1);
ramp(0,128,160,8,2);ramp(0,136,160,8,1);
const prompts=["PRESS START","PRESS START TO RESUME","VIEW LAST RESULT","SAVE UNREADABLE"];
centered(prompts[0],CONSOLE_GLYPHS,129,1,1,3);
centered("SELECT: MENU",CONSOLE_GLYPHS,137,1,1,2);
// Intern mirrored patterns. The runtime owns bank-1 224..251 for ship/effects.
const data=[],map=[],outAttrs=[],lookup=new Map();
function flip(t,f){let a=[];for(let y=0;y<8;y++){let src=(f&64)?7-y:y;for(let j=0;j<2;j++){let v=t[src*2+j];if(f&32){let n=0;for(let k=0;k<8;k++)n=(n<<1)|((v>>k)&1);v=n;}a.push(v);}}return a;}
function intern(x,y){let t=[];for(let j=0;j<8;j++){let l=0,h=0;for(let i=0;i<8;i++){let c=pixels[(y+j)*W+x+i];l=l*2+(c&1);h=h*2+(c>>1);}t.push(l,h);}let k=t.join(",");if(!lookup.has(k)){let n=data.length;data.push(t);for(let f of [0,32,64,96]){let q=flip(t,f).join(",");if(!lookup.has(q))lookup.set(q,[n,f]);}}let [n,f]=lookup.get(k);if(flip(data[n],f).join(",")!==k)throw Error("tile mismatch");return [n,attrs[y/8*20+x/8]|8|f];}
for(let y=0;y<H;y+=8)for(let x=0;x<W;x+=8){let [n,a]=intern(x,y);map.push(n);outAttrs.push(a);}
const promptTiles=[],promptAttrs=[];
for(const prompt of prompts){rect(0,128,160,8,0);centered(prompt,CONSOLE_GLYPHS,129,1,1,3);for(let x=0;x<W;x+=8){let [n,a]=intern(x,128);promptTiles.push(n);promptAttrs.push(a);}}
if(data.length>=224||map.length!==360)throw Error("Title bank budget "+data.length);
function array(n,a){return "static const uint8_t "+n+"["+a.length+"] = {\n"+Array.from({length:Math.ceil(a.length/16)},(_,i)=>"    "+a.slice(i*16,i*16+16).map(v=>"0x"+v.toString(16).padStart(2,"0")).join(", ")+",").join("\n")+"\n};\n";}
writeFileSync(new URL("../src/title_art_tiles.h",import.meta.url),"/* Generated by scripts/generate_title_art_tiles.mjs. GPL-2.0-or-later. */\n\n"+array("title_patterns",data.flat())+"\n"+array("title_tiles",map)+"\n"+array("title_attrs",outAttrs)+"\n"+array("title_prompt_tiles",promptTiles)+"\n"+array("title_prompt_attrs",promptAttrs));
