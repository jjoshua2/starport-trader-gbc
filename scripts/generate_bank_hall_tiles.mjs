// Original brass teller and vault window; GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function makeHall(){
 const W=160,H=56, pixels=new Uint8Array(W*H);
 const put=(x,y,v)=>{if(x>=0&&x<W&&y>=0&&y<H)pixels[y*W+x]=v;};
 const rect=(x,y,w,h,v)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)put(i,j,v)};
 function line(x,y,X,Y,v){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){put(x,y,v);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
 // Two glazed wings frame the teller. Repeat the ribs, transoms and
 // counter across both wings so the entire scene fits below tile 96.
 for(const x of [0,112]){
  rect(x,0,48,40,1);
  for(let i=0;i<48;i+=8){
   rect(x+i,0,8,3,0);rect(x+i+1,1,6,1,2);
   rect(x+i,4,8,1,2);
  }
  for(const i of [0,40]){
   rect(x+i,5,8,35,0);rect(x+i+1,6,6,32,1);
   rect(x+i+2,6,1,32,2);
   for(const y of [7,32,35])rect(x+i+1,y,6,1,2);
   rect(x+i+3,12,2,10,3);
   rect(x+i+5,12,1,10,2);
  }
  rect(x+8,5,32,30,0);
  rect(x+9,6,30,27,1);
  for(let i=0;i<8;i++){
   rect(x+9+i,6,1,8-i,0);rect(x+38-i,6,1,8-i,0);
   put(x+9+i,14-i,2);put(x+38-i,14-i,2);
  }
  rect(x+17,6,14,1,2);
  rect(x+9,26,30,7,2);
  for(const [i,y] of [[10,24],[14,29],[18,21],[22,25],[26,27],[30,23],[34,19]]){
   rect(x+i,y,4,33-y,0);rect(x+i,y,1,2,1);
   for(let j=y+2;j<32;j+=3)put(x+i+2,j,2);
  }
  rect(x+9,33,30,1,2);
  rect(x+9,35,30,3,0);
  for(let i=10;i<38;i+=4)rect(x+i,36,2,1,2);
 }
 // A crescent and a distant orbital station, seen through the two windows.
 for(let y=-6;y<=6;y++)for(let x=-6;x<=6;x++)
  if(x*x+y*y<=36)put(24+x,16+y,(x-3)**2+(y-2)**2<=27?1:x+y< -1?3:2);
 line(130,19,144,19,2);line(137,14,137,24,2);
 rect(134,16,7,6,0);rect(135,16,5,2,2);line(128,19,146,19,3);
 for(const x of [0,112]){
  for(const [i,y] of [[13,17],[16,12],[31,10],[32,20],[23,8],[29,23],[15,20],[37,16]])put(x+i,y,3);
  rect(x+9,12,30,1,0);rect(x+9,13,30,1,2);
 }
 // Brass vault, recessed combination ring and paired door bolts.
 rect(48,0,64,40,1);
 for(const x of [48,104]){
  rect(x,0,8,40,0);rect(x+1,0,6,40,1);
  rect(x+2,0,1,40,2);
  for(const y of [4,20]){rect(x+1,y,6,9,0);rect(x+2,y+1,4,6,2);rect(x+2,y+1,4,1,3)}
 }
 for(let y=0;y<39;y++)for(let x=56;x<104;x++){
  const dx=x-79.5,dy=y-24,d=Math.hypot(dx,dy);
  if(d<24)put(x,y,d>=23?0:d>=21?(dx+dy<0?3:2):d>=20?0:d>=16?2:d>=15?3:0);
 }
 for(const [x,y] of [[62,19],[67,11],[75,6],[84,6],[92,11],[97,19],[97,27],[62,27]]){
  rect(x-1,y-1,3,3,1);rect(x-1,y-1,2,1,3);
 }
 // Countertop, steel trim and the inset center drawer.
 rect(0,40,160,16,0);
 for(let x=0;x<160;x+=8){
  rect(x,41,8,1,3);rect(x,42,8,3,2);rect(x,45,8,2,1);
  rect(x,48,8,1,2);rect(x+1,49,6,5,1);rect(x+1,49,6,1,2);
 }
 rect(64,48,32,7,0);rect(65,49,30,5,1);
 rect(67,50,26,1,2);rect(74,51,12,2,0);
 // Brass automaton with an enamel visor, collar, tie and articulated arms.
 for(let j=0;j<2;j++){
  const x=j?85:64;
  rect(x,33,11,8,0);rect(x+1,34,9,6,2);rect(x+3,34,5,1,3);
  rect(x+2,37,8,3,1);
 }
 rect(72,31,16,10,0);rect(74,33,12,7,2);
 for(let i=0;i<5;i++){rect(75+i,34+i,10-2*i,1,3);rect(79,35+i,2,1,1)}
 rect(76,34,3,2,0);rect(81,34,3,2,0);
 rect(79,36,2,4,0);
 rect(79,9,2,6,0);rect(78,8,4,3,1);rect(79,8,2,2,3);
 for(const x of [66,90]){rect(x,19,4,9,0);rect(x+1,20,2,6,3)}
 for(let y=0;y<21;y++){
  const pad=[6,4,2,2,1,1,0,0,0,0,0,0,0,0,0,1,1,2,3,5,7][y];
  rect(68+pad,12+y,24-pad*2,1,0);
  if(y&&y<20)rect(69+pad,12+y,22-pad*2,1,y<3?3:y<17?2:1);
 }
 rect(73,15,4,1,3);rect(71,16,2,1,3);
 rect(70,20,20,6,0);rect(71,19,18,8,0);rect(73,18,14,10,0);
 for(const x of [75,83]){rect(x,21,2,4,3);put(x,20,2);put(x+1,25,2)}
 rect(77,29,6,1,3);
 for(const x of [65,87]){
  rect(x-1,39,10,5,0);
  for(let k=0;k<3;k++){rect(x+3*k,39,2,4,2);rect(x+3*k,39,2,1,3)}
 }
 // Coin stacks and a sloped counter terminal.
 for(const [x,h] of [[48,6],[55,10]]){
  for(let i=0;i<h;i+=2){rect(x,42-i,7,2,0);rect(x+1,42-i,5,1,2);put(x+2,42-i,3)}
 }
 for(let y=0;y<8;y++){
  const x=98+(y>>1);
  rect(x,34+y,10,1,0);if(y>0&&y<6)rect(x+1,34+y,8,1,2);
  if(y===2||y===4)rect(x+2,34+y,y===2?6:4,1,3);
 }
 rect(100,42,11,1,0);
 const encode=(f)=>{const out=[];for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let v=f(x,y);lo=(lo<<1)|(v&1);hi=(hi<<1)|(v>>1)}out.push(lo,hi)}return out};
 // Tile zero: side rail on the left; horizontally flipped on the right.
 const rail=encode((x,y)=>x===1?2:x===2?(y===1||y===5?3:1):x===3?1:0);
 const tiles=[rail],lookup=new Map([[rail.join(","),0]]),map=[],attrs=[];
 for(let ty=0;ty<7;ty++)for(let tx=0;tx<20;tx++){
  const bytes=encode((x,y)=>pixels[(ty*8+y)*W+tx*8+x]);let key=bytes.join(",");if(!lookup.has(key)){lookup.set(key,tiles.length);tiles.push(bytes)}map.push(lookup.get(key));attrs.push(tx>=6&&tx<14?14:15);
 }
 if(tiles.length>96||map.length!==140||attrs.length!==140)throw Error("Bank hall geometry/medium heading overlap");
 const array=(name,v)=>`static const uint8_t ${name}[${v.length}u]={\n${Array.from({length:Math.ceil(v.length/16)},(_,i)=>"    "+v.slice(i*16,i*16+16).join(",")+",").join("\n")}\n};\n`;
 return "/* Generated by scripts/generate_bank_hall_tiles.mjs. GPL-2.0-or-later. */\n#ifndef ST_BANK_HALL_TILES_H\n#define ST_BANK_HALL_TILES_H\n#define ST_BANK_HALL_COUNT "+tiles.length+"u\n"+array("bank_hall_patterns",tiles.flat())+array("bank_hall_map",map)+array("bank_hall_attrs",attrs)+"#endif\n";
}
writeFileSync(new URL('../src/bank_hall_tiles.h',import.meta.url),makeHall());
