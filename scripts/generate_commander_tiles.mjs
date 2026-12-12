// Starport Trader · First flight. Original 160x48 CGB tile art.
// SPDX-License-Identifier: GPL-2.0-or-later
import {writeFileSync} from "node:fs";

const w=160,h=48;
const pixels=Array.from({length:h},()=>Array(w).fill(0));
const ink=Array.from({length:h/8},(_,y)=>Array.from({length:w/8},(_,x)=>{
 if(x<12)return y===2 || y===3 || y===4 ? 5 : 2;
 // Helmet shell, brass cheek guard and the cool glass inset.
 if(x<15 && y>=2 && y<=3)return 2;
 if(x===16 && y===2)return 2;
 if(y===5 && (x<14 || x>17))return 2;
 return 6;
}));
function dot(x,y,c){
 if(y>=0 && y<h && x>=0 && x<w)pixels[y][x]=c;
}
function box(x,y,width,height,c){
 for(let j=y;j<y+height;j++)for(let i=x;i<x+width;i++)dot(i,j,c);
}
function stroke(c,...points){
 for(let i=2;i<points.length;i+=2){
  const x=points[i-2],y=points[i-1],dx=points[i]-x,dy=points[i+1]-y;
  const n=Math.max(Math.abs(dx),Math.abs(dy),1);
  for(let t=0;t<=n;t++)dot(x+Math.round(t*dx/n),y+Math.round(t*dy/n),c);
 }
}
function poly(c,...v){
 for(let y=0;y<h;y++){
  const cuts=[];
  for(let i=0,j=v.length-2;i<v.length;j=i,i+=2){
   if((v[i+1]>y)!==(v[j+1]>y))
    cuts.push(v[i]+(v[j]-v[i])*(y-v[i+1])/(v[j+1]-v[i+1]));
  }
  cuts.sort((a,b)=>a-b);
  for(let i=0;i<cuts.length;i+=2)
   box(Math.ceil(cuts[i]),y,Math.ceil(cuts[i+1])-Math.ceil(cuts[i]),1,c);
 }
 stroke(c,...v,v[0],v[1]);
}
function disc(x,y,r,c){
 for(let j=-r;j<=r;j++){
  const width=Math.floor(Math.sqrt(r*r-j*j));
  box(x-width,y+j,width*2+1,1,c);
 }
}
// The last stars above a mountain spaceport.
for(const [x,y] of [[2,5],[23,7],[13,12],[37,4],[51,8],[70,2],[88,10],[91,3],[29,14],[61,13],[76,7],[99,6]]){
 dot(x,y,2);
}
for(const [x,y] of [[14,5],[42,10],[82,4]]){
 box(x-1,y,3,1,1);box(x,y-1,1,3,1);dot(x,y,3);
}
poly(1,0,15,7,14,14,15,22,13,31,15,40,14,58,15,76,14,89,15,95,15,95,38,0,38);
box(0,24,96,16,2);
for(const [x,y,n] of [[1,18,15],[6,17,7],[21,21,22],[8,22,25],[45,18,8],[71,23,25],[63,24,25],[31,27,28],[0,26,9]])box(x,y,n,1,2);
disc(34,26,10,3);
box(19,22,15,1,2);box(37,26,15,1,2);box(24,29,23,1,2);
box(0,31,96,2,3);
poly(1,0,30,9,26,14,28,23,23,36,34,50,29,53,30,65,24,78,31,90,26,95,29,95,40,0,40);
stroke(3,20,26,23,23,25,25);stroke(3,59,27,65,24,69,26);
poly(0,0,30,12,35,16,32,23,35,31,34,37,37,48,33,57,35,70,29,78,32,85,30,95,32,95,45,0,45);
// Landing beacons, tower and lit windows. Sky gaps between buildings.
for(const [x,y,n] of [[1,29,4],[6,23,8],[15,36,8],[27,37,5],[35,39,8],[48,34,5],[56,32,9],[68,36,5],[76,29,6],[85,23,8]]){
 box(x,y,n,h-y,0);box(x,y,n,1,1);
 for(let j=y+2;j<43;j+=3)for(let i=x+1;i<x+n-1;i+=3)box(i,j,2,1,(i+j)%3?2:1);
}
box(9,14,1,11,0);dot(9,13,3);box(4,20,12,4,0);box(5,21,10,1,3);
box(88,14,1,12,0);dot(88,13,3);box(83,20,12,3,0);box(84,21,10,1,2);
box(0,42,96,6,0);box(0,43,96,1,1);box(12,44,36,1,2);
for(let x=2;x<94;x+=11)box(x,46,3,1,2);
// A departing courier, with two separated swept wings.
stroke(2,24,15,57,11);stroke(1,34,15,54,13);
poly(2,54,10,48,6,55,6,64,9,72,8,79,10,68,12,60,12,51,15);
stroke(3,51,6,55,6,64,9,72,8,77,10);
stroke(1,55,10,68,10,64,12,54,14);box(67,9,5,1,0);box(51,11,4,1,3);
// Brass flight helmet in three-quarter profile.
poly(1,103,15,110,7,119,3,134,3,144,9,149,19,146,31,136,39,115,40,105,34,103,27);
poly(2,103,15,110,7,119,3,134,3,143,9,145,16,133,13,123,16,108,15);
poly(3,104,14,112,6,120,3,134,3,140,7,129,5,121,6,115,10,113,14);
stroke(1,124,3,117,8,114,13);stroke(1,137,8,142,13);
poly(0,100,18,106,13,120,12,128,15,123,26,114,32,103,30,99,26);
stroke(3,103,15,108,13,119,13,125,15);
poly(1,101,19,106,16,118,16,122,18,118,26,111,30,104,28,101,25);
poly(2,101,21,106,17,117,17,112,20,106,22,102,25);
stroke(3,102,20,106,17,114,17);stroke(3,105,22,109,19);
stroke(2,104,26,111,25,116,22);box(110,27,4,1,2);
poly(0,117,29,128,15,140,14,146,19,146,27,131,39,122,38,110,41,103,36,103,30);
poly(2,103,31,111,33,118,31,122,25,128,26,127,32,120,36,110,39,104,36);
stroke(3,104,32,112,34,118,32,122,26);box(107,35,5,1,0);
disc(132,21,9,0);disc(132,21,8,2);disc(132,21,6,1);disc(132,21,5,0);
disc(132,21,3,2);box(131,19,2,4,3);
stroke(3,125,18,128,14,134,13);box(142,18,3,8,2);box(143,19,1,5,3);
stroke(2,141,26,138,30,138,35,143,39);
poly(1,125,36,135,30,134,35,126,40,137,39,144,35,153,38,159,44,159,47,97,47,103,42,113,42);
stroke(3,102,44,113,42,119,43,134,40,144,35,153,38,159,44);
stroke(2,119,46,134,42,144,38,151,40);stroke(0,132,47,145,41,155,44);
box(149,13,2,20,1);box(149,12,2,2,3);box(147,25,6,10,1);box(148,25,4,2,2);
for(let y=29;y<=33;y+=2)box(148,y,4,1,0);

const tiles=[],map=[],attrs=[],unique=new Map();
for(let y=0;y<h;y+=8)for(let x=0;x<w;x+=8){
 const data=[];
 for(let j=0;j<8;j++){
  let a=0,b=0;
  for(const c of pixels[y+j].slice(x,x+8)){a=a*2+(c&1);b=b*2+(c>>1);}
  data.push(a,b);
 }
 const key=data.join();
 if(!unique.has(key)){unique.set(key,tiles.length/16);tiles.push(...data);}
 map.push(unique.get(key));
 attrs.push(8|ink[y/8][x/8]);
}
function bytes(name,values,n){
 const rows=[];
 for(let i=0;i<values.length;i+=n)rows.push("    "+values.slice(i,i+n).join(",")+",");
 return "static const uint8_t "+name+"["+values.length+"u]={\n"+rows.join("\n")+"\n};\n";
}
writeFileSync(new URL("../src/commander_tiles.h",import.meta.url),
 "/* Generated by scripts/generate_commander_tiles.mjs. GPL-2.0-or-later. */\n"+
 bytes("deck_tiles",tiles,16)+bytes("deck_map",map,20)+bytes("deck_attrs",attrs,20));
