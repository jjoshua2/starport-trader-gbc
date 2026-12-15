// Original native pixel art; GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function eventArt(){
const W=144,H=32;
function draw(k){
const a=new Uint8Array(W*H),p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c;};
const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)};
function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
function circle(x,y,r,c){for(let j=-r;j<=r;j++)for(let i=-r;i<=r;i++)if(i*i+j*j<=r*r)p(x+i,y+j,c)}
function poly(q,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
function star(x,y){p(x,y,3);p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1)}
function deck(){rect(8,26,128,3,1);line(8,26,135,26,2)}
function crate(x,y){rect(x,y,24,15,1);rect(x+1,y+1,22,12,2);rect(x+3,y+3,18,8,1);line(x+1,y+1,x+22,y+1,3);line(x+8,y+2,x+8,y+12,2);line(x+15,y+2,x+15,y+12,2);rect(x+10,y+5,4,3,3)}
for(const [x,y] of [[12,8],[26,19],[41,6],[118,8],[132,22]])star(x,y);
if(k===0){
circle(96,23,20,1);circle(94,21,17,2);circle(90,17,12,3);circle(88,15,3,2);circle(99,24,4,1);rect(83,22,6,3,1);rect(90,21,5,4,1);rect(95,17,1,8,1);rect(96,17,4,2,3);poly([[29,18],[43,11],[59,17],[64,20],[43,23]],1);poly([[37,17],[44,13],[55,17],[59,19],[40,20]],3);line(25,20,32,20,2);star(71,11);
}else if(k===1){
deck();rect(32,6,24,16,1);rect(34,8,20,12,0);star(44,13);poly([[62,27],[68,18],[75,16],[91,16],[100,20],[106,27]],1);poly([[70,26],[76,18],[89,18],[96,26]],2);circle(82,10,8,2);circle(81,9,6,3);rect(76,8,11,5,1);rect(78,9,3,2,2);rect(81,16,4,4,3);rect(77,23,10,3,1);rect(81,23,3,2,3);
}else if(k===2){
deck();crate(32,11);crate(56,8);crate(80,11);rect(87,13,10,9,1);rect(91,13,3,9,3);rect(88,16,9,3,3);line(20,4,123,4,1);
}else if(k===3){
deck();rect(32,8,24,16,1);rect(34,10,20,12,0);line(35,17,39,17,2);line(39,17,42,12,3);line(42,12,45,20,3);line(45,20,49,16,2);line(49,16,52,16,2);rect(80,4,24,22,1);rect(82,6,20,17,2);rect(84,8,16,13,0);circle(92,14,5,1);circle(91,13,3,3);line(82,14,101,14,2);rect(85,23,14,3,3);line(56,24,80,24,2);
}else if(k===4){
poly([[32,18],[42,12],[52,12],[62,17],[66,21],[53,25],[38,24]],1);poly([[40,18],[45,14],[53,15],[59,19],[44,21]],3);line(22,20,34,20,2);poly([[80,15],[91,8],[110,7],[122,15],[116,22],[103,25],[87,22]],1);poly([[89,15],[98,10],[109,10],[115,15],[103,19]],2);rect(101,13,6,3,3);poly([[70,4],[78,12],[62,12]],3);rect(69,7,2,3,0);p(70,11,0);
}else if(k===5){
deck();rect(32,13,32,13,1);rect(34,15,28,9,2);line(34,15,61,15,3);for(let x=39;x<60;x+=8)rect(x,17,5,5,1);for(let x=88;x<=104;x+=8){circle(x,18,6,1);circle(x,17,4,2);p(x,15,3)}rect(81,25,31,2,2);star(75,10);
}else{
deck();rect(48,4,48,22,1);rect(50,6,44,18,2);rect(52,8,40,14,0);circle(72,15,6,1);line(68,15,71,18,3);line(71,18,77,11,3);line(56,23,88,23,2);
}
line(0,0,143,0,1);line(0,31,143,31,1);line(0,0,0,31,1);line(143,0,143,31,1);
for(const [x,y,sx,sy] of [[1,1,1,1],[142,1,-1,1],[1,30,1,-1],[142,30,-1,-1]]){line(x,y,x+7*sx,y,2);line(x,y,x,y+4*sy,2)}
return a;
}
function drawSpecial(k){
 const W=144,H=32,a=new Uint8Array(W*H);
 function p(x,y,c){if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c}
 function rect(x,y,w,h,c){for(let yy=y;yy<y+h;yy++)for(let xx=x;xx<x+w;xx++)p(xx,yy,c)}
 function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
 function disk(x,y,r,c){for(let j=-r;j<=r;j++)for(let i=-r;i<=r;i++)if(i*i+j*j<=r*r)p(x+i,y+j,c)}
 function poly(q,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
 function star(x,y){p(x,y,3);p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1)}
 function floor(){rect(8,27,128,3,1);line(8,27,135,27,2);line(20,29,120,29,1)}
 function frame(){line(0,0,143,0,1);line(0,31,143,31,1);line(0,0,0,31,1);line(143,0,143,31,1);for(const [x,y,sx,sy] of [[1,1,1,1],[142,1,-1,1],[1,30,1,-1],[142,30,-1,-1]]){line(x,y,x+7*sx,y,2);line(x,y,x,y+4*sy,2)}}
 function crate(x,y,w,h){rect(x,y,w,h,1);rect(x+1,y+1,w-2,h-3,2);rect(x+3,y+3,w-6,h-7,0);line(x+1,y+1,x+w-2,y+1,3);rect(x+3,y+h-5,w-6,2,1);rect(x+(w>>1)-2,y+4,4,4,2);p(x+(w>>1),y+5,3)}
 for(const [x,y] of [[11,8],[27,19],[43,5],[117,8],[132,22]])star(x,y);
 if(k===7){
  // Wild: shadowed passenger in a long coat at an orbital transfer gate.
  floor();rect(19,5,36,19,1);rect(22,7,30,14,0);line(22,7,51,7,2);star(32,13);star(46,17);
  poly([[67,27],[72,19],[81,15],[98,16],[107,21],[113,27]],1);
  poly([[73,26],[82,17],[89,21],[86,27]],2);poly([[94,20],[99,17],[105,25],[97,26]],2);
  disk(89,10,8,1);poly([[82,12],[85,5],[95,5],[97,11],[94,16],[86,16]],2);
  rect(82,7,16,3,3);rect(78,10,24,2,1);rect(84,11,12,3,0);p(88,12,3);p(94,12,3);
  line(91,16,91,24,3);rect(112,18,13,8,1);rect(114,20,9,4,2);
 }else if(k===8){
  // Three sealed crates; no medical, hazard or content markings.
  floor();crate(27,12,27,15);crate(56,8,32,19);crate(90,12,27,15);
  line(12,6,131,6,1);for(let x=18;x<130;x+=27)rect(x,5,8,2,3);
  line(20,9,20,25,1);line(124,9,124,25,1);
 }else if(k===9){
  // Reactor: massive cylindrical containment and explicit hazard chevrons.
  floor();rect(29,9,24,16,1);rect(31,11,20,11,0);line(33,16,38,16,2);line(38,16,41,12,3);line(41,12,44,20,3);line(44,20,49,16,2);
  poly([[65,10],[74,5],[109,5],[119,10],[119,22],[109,27],[74,27],[65,22]],1);
  rect(74,7,35,18,2);rect(78,10,27,12,0);disk(91,16,6,2);disk(91,16,3,3);
  line(74,7,109,7,3);for(let x=70;x<=113;x+=8)line(x,25,x+3,22,3);
  rect(59,13,6,8,2);rect(120,12,6,10,1);
 }else if(k===10){
  // Invasion warning: planetary horizon and silhouettes in formation.
  disk(95,35,23,1);disk(96,34,20,2);line(78,19,114,20,3);
  for(const [x,y,w] of [[38,8,15],[70,11,19],[104,7,15]]){
   poly([[x-w,y],[x-5,y-4],[x,y-2],[x+5,y-4],[x+w,y],[x+4,y+4],[x-4,y+4]],1);
   line(x-w+3,y,x+w-3,y,2);rect(x-3,y-2,6,2,3);
  }
  poly([[47,18],[54,28],[40,28]],3);rect(46,21,2,4,0);p(47,26,0);
 }else if(k===11){
  // Monster: organic asymmetric leviathan rather than another stock ship.
  poly([[71,17],[80,7],[97,4],[112,8],[120,15],[116,22],[103,25],[91,23],[78,27],[65,23]],1);
  poly([[80,17],[88,8],[102,7],[114,14],[109,20],[97,21],[85,24]],2);
  for(let j=0;j<3;j++){line(87+j*8,20,77+j*13,28,1);p(76+j*13,28,2)}
  disk(105,12,4,1);disk(105,12,2,3);line(94,8,110,10,3);
  poly([[20,18],[33,12],[47,15],[56,19],[38,23],[26,22]],1);
  line(29,18,46,17,3);line(12,20,26,20,2);
 }else if(k===12){
  // Dragonfly: swept wings and slender illuminated hull.
  poly([[60,16],[76,3],[88,9],[102,2],[116,5],[108,14],[132,16],[108,18],[116,27],[102,30],[88,23],[76,29]],1);
  poly([[69,16],[78,6],[88,12],[103,5],[111,6],[99,14],[125,16],[99,18],[111,25],[103,27],[88,20],[78,26]],2);
  line(71,16,126,16,3);rect(86,14,18,4,3);rect(94,14,6,2,1);
  line(24,15,55,15,2);line(29,19,51,19,1);star(35,8);
 }else if(k===13){
  // Scarab: armored, beetle-like wedge with visible shell plates.
  poly([[66,16],[75,7],[89,4],[111,7],[128,16],[111,25],[89,28],[75,25]],1);
  poly([[72,16],[83,8],[91,7],[109,10],[122,16],[109,22],[91,25],[83,24]],2);
  line(78,12,118,12,1);line(78,20,118,20,1);line(91,7,91,25,1);
  line(73,16,123,16,3);rect(103,14,10,4,1);rect(106,15,4,2,3);
  line(20,16,59,16,2);line(30,20,57,20,1);star(33,9);
 }else if(k===14){
  // Daled experiment: a ringed singularity inside a lab, not a future reward.
  floor();rect(22,7,28,17,1);rect(24,9,24,13,0);line(26,17,31,17,2);line(31,17,35,11,3);line(35,11,39,21,3);line(39,21,44,16,2);
  rect(68,4,46,23,1);rect(71,6,40,19,2);rect(74,8,34,15,0);
  disk(91,15,9,1);disk(91,15,7,3);disk(91,15,5,2);disk(91,15,3,0);
  line(76,21,106,9,2);line(77,22,107,10,1);disk(91,15,3,0);
  rect(115,13,9,11,1);rect(117,15,5,2,3);rect(117,19,5,2,2);
 }else throw Error("Unknown special art "+k);
 frame();return a;
}
function packScene(tiles){const local=[],seen=new Map(),map=[];for(const t of tiles){const key=t.join(",");if(!seen.has(key)){seen.set(key,local.length);local.push(t)}map.push(seen.get(key))}
if(local.length>72||map.length!==72)throw Error("invalid tile count");
return {data:local.flat(),count:local.length,map}}
const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
// In the all-art cartridge only the unavailable and completed cards
// need the compact renderer. Comparison ROMs still use the full set.
function output(scenes){
 const declaration=(s,k)=>`static const uint8_t event_${k}[${s.data.length}u]={
${fmt(s.data,16)}
};`;
 function table(ids){
  return `#define ST_EVENT_SCENES ${ids.length}u
static const uint8_t *const event_patterns[ST_EVENT_SCENES]={${ids.map(k=>"event_"+k)}};
static const uint8_t event_counts[ST_EVENT_SCENES]={${ids.map(k=>scenes[k].count)}};
static const uint8_t event_maps[ST_EVENT_SCENES][72]={
${ids.map(k=>"{\n"+fmt(scenes[k].map,18)+"\n}").join(",\n")}
};`;
 }
 const all=scenes.map((_,k)=>k), common=[5,6];
 return `/* Original native event tiles. Generated by scripts/generate_event_tiles.mjs.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_EVENT_TILES_H
#define ST_EVENT_TILES_H
${common.map(k=>declaration(scenes[k],k)).join("\n")}
#ifdef ST_ALL_QUEST_ART
${table(common)}
#else
${all.filter(k=>!common.includes(k)).map(k=>declaration(scenes[k],k)).join("\n")}
${table(all)}
#endif
#endif
`;
}
const scenes=[];
for(let k=0;k<15;k++){
 const a=k<7?draw(k):drawSpecial(k),tiles=[];
 for(let ty=0;ty<4;ty++)for(let tx=0;tx<18;tx++){
  const t=[];
  for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let v=a[(ty*8+y)*W+tx*8+x];lo=lo*2+(v&1);hi=hi*2+(v>>1)}t.push(lo,hi)}
  tiles.push(t);
 }
 scenes.push(packScene(tiles));
}
return {header:output(scenes)};
}
writeFileSync(new URL('../src/event_tiles.h',import.meta.url),eventArt().header);
