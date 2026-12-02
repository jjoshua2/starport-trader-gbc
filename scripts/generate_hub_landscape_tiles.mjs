// Original native port panorama; GPL-2.0-or-later.
import {writeFileSync,readFileSync} from 'node:fs';
import {UI_GLYPHS} from './ui_glyphs.mjs';
import {frontierPort} from './frontier_port_art.mjs';
import {regionalPort} from './regional_port_art.mjs';
import {orbitalSky} from './future_port_art.mjs';
function hubLandscape(){
 const W=64,H=72;
 function render(t,g){
  const a=new Uint8Array(W*H),p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c};
  const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)};
  function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
  function poly(q,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
  function planet(cx,cy,r){for(let y=cy-r;y<=cy+r;y++)for(let x=cx-r;x<=cx+r;x++){let dx=x-cx,dy=y-cy;if(dx*dx+dy*dy<=r*r){let v=1+(dx+dy<-1)+(dx+dy<-7);if((y+Math.floor(x/4))%7===0&&v>1)v--;p(x,y,v)}}}
  function hut(x,y,w,h){rect(x,y,w,h,1);poly([[x-2,y],[x+(w>>1),y-6],[x+w+2,y]],2);line(x-2,y,x+(w>>1),y-6,3);rect(x+2,y+3,3,3,3);rect(x+w-5,y+5,3,h-5,0)}
  function tower(x,y,w,end,style){rect(x,y,w,end-y,1);line(x,y,x+w-1,y,3);line(x,y,x,end-1,2);for(let yy=y+4;yy<end-2;yy+=4)for(let xx=x+3;xx<x+w-1;xx+=4)p(xx,yy,3);if(style)line(x+w-1,y+2,x+w-1,end-1,2)}
  // Consistent night sky, varying local built environments.
  for(const [x,y] of [[5,5],[14,10],[22,4],[38,7],[55,4],[60,18]]){p(x,y,2);if(x%2===0)p(x+1,y,1)}
  planet(48,13,t===7?10:9);
  if(t===0){
   poly([[1,27],[10,15],[19,11],[28,22],[38,14],[45,22],[54,17],[62,23],[62,32],[1,32]],1);
   line(10,15,19,11,3);line(19,11,28,22,2);line(38,14,45,22,2);
   poly([[1,31],[8,25],[19,24],[32,29],[43,25],[53,23],[62,28],[62,32],[1,32]],2);
   poly([[1,52],[11,48],[19,54],[35,50],[49,48],[62,54],[62,70],[1,70]],1);
   line(3,59,18,54,2);line(35,59,60,55,2);
   for(let x=5;x<60;x+=9){line(x,65,x+4,64,2);p(x+2,66,3)}
  }else if(t===1){
   poly([[1,30],[11,18],[21,16],[30,23],[42,17],[54,21],[62,19],[62,32],[1,32]],1);
   hut(6,24,12,8);hut(24,22,13,10);hut(47,26,11,6);
   line(1,31,62,31,2);
   for(let y=51;y<70;y+=5){line(1,y,62,y,2);for(let x=4;x<62;x+=7){p(x+(y%4),y-2,3);p(x+(y%4)-1,y-1,1)}}
  }else if(t===2){
   poly([[1,30],[12,19],[26,24],[38,20],[62,24],[62,32],[1,32]],1);
   for(const [x,y,w] of [[4,15,14],[22,23,13],[44,13,15]]){
    rect(x,y,w,32-y,1);for(let xx=x;xx<x+w;xx+=5)rect(xx,y-3,3,3,2);
    line(x,y,x+w-1,y,3);rect(x+5,y+5,3,5,0);p(x+6,y+5,3);
   }
   for(let y=53;y<70;y+=5){line(1,y,62,y,2);for(let x=4+(y%9);x<62;x+=10)line(x,y,x,y+4,1)}
  }else if(t===3){
   hut(4,21,14,11);hut(46,20,13,12);
   rect(24,21,17,11,1);
   for(let y=10;y<22;y++)for(let x=21;x<44;x++)if((x-32)*(x-32)+(y-21)*(y-21)<121)p(x,y,x<31?2:1);
   line(32,10,32,5,2);p(32,5,3);line(21,22,43,22,3);
   for(let x=24;x<43;x+=5)rect(x,24,2,8,2);
   for(let x=4;x<62;x+=9){rect(x,52,3,13,2);line(x,52,x+2,52,3)}
   line(1,65,62,65,3);line(1,68,62,68,2);
  }else if(t===4){
   for(const [x,y,w] of [[3,23,15],[23,19,17],[45,24,15]]){rect(x,y,w,32-y,1);line(x,y,x+w-1,y,2);for(let xx=x+3;xx<x+w-1;xx+=5)rect(xx,y+4,2,2,3)}
   for(const [x,y] of [[6,9],[28,6],[49,14]]){rect(x,y,4,15,2);line(x,y,x+3,y,3);p(x-1,y-3,1);p(x-3,y-5,1)}
   line(5,51,5,66,3);line(56,51,56,66,3);line(5,51,56,51,2);
   for(let x=5;x<56;x+=9)line(x,51,x+5,56,1);
   line(1,67,62,67,2);
  }else if(t===5){
   for(const [x,y,w] of [[3,16,13],[19,22,16],[38,11,12],[52,18,10]])tower(x,y,w,32,0);
   rect(5,13,26,3,2);line(5,13,30,13,3);line(12,16,12,29,2);line(25,16,25,24,3);
   for(let x=3;x<61;x+=13){rect(x,53,10,10,1);line(x,53,x+9,53,3);rect(x+3,57,2,5,2)}
   line(1,65,62,65,3);line(1,69,62,69,2);
  }else if(t===6){
   for(const [x,y,w] of [[3,16,13],[20,7,14],[38,14,13],[54,19,8]]){tower(x,y,w,32,1);line(x+3,y-2,x+w-3,y-2,3)}
   line(3,25,62,25,3);line(3,28,62,28,1);
   for(let x=4;x<61;x+=11){rect(x,53,8,5,2);rect(x+1,54,6,2,3)}
   line(1,62,62,62,2);line(5,66,58,66,3);
  }else{
   for(let x=32;x<62;x++){let dx=x-47;p(x,19+Math.floor(dx*dx/42),3)}
   for(const [x,y,w] of [[3,7,10],[17,17,12],[34,11,12],[52,4,9]]){tower(x,y,w,32,1);line(x+2,y+2,x+2,31,3)}
   rect(9,27,47,3,2);line(9,27,55,27,3);
   for(let x=4;x<61;x+=10){rect(x,53,7,8,1);line(x,53,x+6,53,3);line(x,60,x+6,60,2)}
   line(1,64,62,64,3);line(1,68,62,68,2);
  }
  // The actual player's 24x16 hull occupies 16..39,32..47. Put the
  // landing pad at floor level, with believable side structures.
  rect(16,32,24,16,0);rect(1,32,13,16,1);rect(50,32,13,16,1);
  line(13,32,13,47,2);line(50,32,50,47,2);
  rect(4,35,5,4,2);rect(5,36,3,2,3);p(7,44,3);p(54,35,3);
  line(1,48,62,48,3);line(3,50,60,50,1);
  // Government accent is a small integrated docking terminal plate.
  rect(56,40,7,7,0);
  if(g===0)line(57,43,61,43,2);
  else if(g===1){rect(57,41,2,4,3);rect(60,41,2,4,2)}
  else if(g===2){p(59,41,3);line(57,43,61,43,2);p(59,45,3)}
  else if(g===3){line(57,41,61,41,3);line(57,45,61,45,3)}
  else{p(57,42,2);p(59,44,3);p(61,42,2);p(59,45,2)}
  // Deliberate frame, with minimal ornament around the panorama.
  line(0,0,63,0,2);line(0,71,63,71,2);line(0,0,0,71,1);line(63,0,63,71,1);
  for(const [x,y,sx,sy] of [[1,1,1,1],[62,1,-1,1],[1,70,1,-1],[62,70,-1,-1]]){line(x,y,x+5*sx,y,3);line(x,y,x,y+3*sy,2)}
  return a;
 }
 function tile(a,tx,ty){let b=[];for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let v=a[(ty*8+y)*W+tx*8+x];lo=2*lo+(v&1);hi=2*hi+(v>>1)}b.push(lo,hi)}return b}
 const patterns=[],maps=[],plaques=[];
 for(let t=0;t<8;t++){
  const a=render(t,0),seen=new Map(),local=[],map=[];
  for(let y=0;y<9;y++)for(let x=0;x<8;x++){
   if((y===4||y===5)&&x>=2&&x<=4){map.push(91+(y-4)*3+x-2);continue}
   if(y===5&&x===7){map.push(166);continue}
   let b=tile(a,x,y),k=b.join(",");
   if(!seen.has(k)){seen.set(k,local.length);local.push(b)}
   map.push(100+seen.get(k));
  }
  if(local.length>65)throw Error("BG allocation");
  patterns.push(local.flat());maps.push(map);
  for(let g=0;g<5;g++){
   const b=render(t,g);
   for(let y=0;y<9;y++)for(let x=0;x<8;x++)if(!(y===5&&x===7)&&tile(a,x,y).join()!=tile(b,x,y).join())throw Error("Plaque escapes its tile");
   plaques.push(tile(b,7,5));
  }
 }
 const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 const header=`/* Generated by scripts/generate_hub_landscape_tiles.mjs. GPL-2.0-or-later. */\n#ifndef ST_HUB_LANDSCAPE_TILES_H\n#define ST_HUB_LANDSCAPE_TILES_H\n${patterns.map((a,k)=>`static const uint8_t hub_patterns_${k}[${a.length}u]={\n${fmt(a,16)}\n};`).join("\n")}\nstatic const uint8_t *const hub_patterns[8]={${patterns.map((a,k)=>"hub_patterns_"+k).join(",")}};\nstatic const uint8_t hub_counts[8]={${patterns.map(a=>a.length/16).join(",")}};\nstatic const uint8_t hub_maps[8][72]={\n${maps.map(a=>"{\n"+fmt(a,8)+"\n}").join(",\n")}\n};\nstatic const uint8_t hub_plaques[40][16]={\n${plaques.map(a=>"{"+a.join(",")+"}").join(",\n")}\n};\n#endif\n`;
 return {header,counts:patterns.map(a=>a.length/16),bytes:patterns.reduce((n,a)=>n+a.length,0)+8*72+40*16};
}
function terminalLandscape(tech=7){
 const W=160,H=112,a=new Uint8Array(W*H),attrs=new Uint8Array(280).fill(15);
 // Keep the approved main architecture at its old screen coordinates;
 // paint another 24 pixels of orbital sky and eight of foreground.
 const p=(x,y,c)=>{y+=24;if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)};
 function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
 function poly(q,c){for(let y=-24;y<H-24;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
 function palette(x,y,w,h,n){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)attrs[(j+3)*20+i]=8+n}
 // Sky, orbital body and atmospheric rim. All details are invented, static
 // scenery; no hidden world resources, game RNG or event forecasting.
 for(const [x,y] of [[3,2],[13,6],[28,1],[48,5],[66,2],[82,8],[91,1],[103,5],[148,2],[155,13],[7,18],[51,17]])p(x,y,2);
 for(const [x,y] of [[8,-19],[24,-10],[41,-20],[56,-6],[76,-15],[94,-20],[104,-7],[155,-18]]){p(x,y,2);if(x%3===0)p(x+1,y,1)}
 // The planet's formerly cropped upper hemisphere is now visible.
 for(let y=-24;y<26;y++)for(let x=110;x<157;x++){const dx=x-134,dy=y-6;
  if(dx*dx+dy*dy<=22*22){let shade=dx+dy<-8?2:1;if(dx*dx+dy*dy>=20*20&&dx+dy<8)shade=3;if((y+Math.floor(x/4))%8===0&&shade===2)shade=1;p(x,y,shade)}}
 for(let x=105;x<160;x++){let d=x-134,y=12+Math.floor(d*d/105);p(x,y,3);p(x,y+1,2)}
 // Distant skyline and overhead transit line, seen through the station.
 // Taller silhouettes in the reclaimed sky frame the planet instead of
 // placing another disconnected banner above the architecture.
 for(const [x,y,w] of [[5,-8,9],[30,-3,7],[55,-11,8],[83,-4,8]]){
  rect(x,y,w,26-y,1);line(x,y,x+w-1,y,2);line(x,y,x,25,2);
  line(x+(w>>1),y-5,x+(w>>1),y,2);p(x+(w>>1),y-6,3);
  for(let j=y+3;j<24;j+=5)p(x+3,j,2);
 }
 for(const [x,y,w,end] of [[0,12,8,36],[10,18,7,34],[20,8,12,35],[35,16,9,34],[46,11,10,38],[62,6,8,29],[74,13,10,31],[98,11,9,35],[110,19,6,39],[145,9,10,37]]){
  rect(x,y,w,end-y,1);line(x,y,x+w-1,y,2);line(x,y,x,end-1,2);
  for(let j=y+4;j<end-2;j+=4)for(let i=x+3;i<x+w-1;i+=4)p(i,j,2);
 }
 line(0,23,43,23,2);line(41,23,54,16,2);line(54,16,109,16,2);line(109,16,132,27,2);line(132,27,159,27,2);
 if(tech===7)orbitalSky({p,rect,line,palette});
 // Long terminal canopy: angled roof, thick silver ribbing and tinted glass.
 // The two wings wrap around the visiting ship's open foreground berth.
 palette(0,2,7,3,1);palette(7,2,7,3,2);palette(14,2,6,3,1);
 poly([[0,21],[25,17],[48,20],[66,15],[104,15],[126,24],[159,20],[159,45],[0,45]],1);
 poly([[0,21],[25,15],[48,19],[65,12],[104,12],[127,22],[159,17],[159,22],[127,27],[104,18],[65,18],[48,25],[25,21],[0,27]],2);
 for(const seg of [[0,21,25,15],[25,15,48,19],[48,19,65,12],[65,12,104,12],[104,12,127,22],[127,22,159,17]])line(...seg,3);
 // Glass concourse: repeated structural ribs with varied interior highlights.
 for(let x=51;x<=111;x+=12){
  poly([[x,23],[x+9,20],[x+9,36],[x,39]],0);
  line(x,23,x+9,20,3);line(x,24,x,39,2);line(x+1,35,x+8,28,1);
  p(x+5,31,3);line(x+2,37,x+8,37,2);
 }
 rect(0,33,49,4,0);rect(0,37,49,3,2);line(0,37,48,37,3);
 for(let x=4;x<45;x+=10){rect(x,26,6,6,0);line(x,26,x+5,26,3);line(x+1,28,x+1,30,2)}
 rect(114,34,46,7,0);line(114,34,159,34,3);line(114,40,159,40,2);
 for(let x=116;x<159;x+=9){rect(x,28,6,4,2);rect(x+1,29,3,2,3)}
 // Elevated sign arm and support struts; lower deck has independent wings.
 line(8,16,8,27,2);line(57,16,57,24,3);
 for(const x of [3,43,111,154]){rect(x,39,4,13,1);line(x,39,x,51,3);line(x+3,40,x+3,51,2)}
 rect(0,43,W,37,0);
 // Deep perspective landing deck: two ramps, pale edge lights, service lane.
 poly([[0,43],[160,43],[160,79],[0,79]],1);
 poly([[47,43],[112,43],[153,79],[9,79]],2);
 poly([[55,46],[103,46],[127,76],[27,76]],1);
 line(47,43,9,79,3);line(112,43,153,79,3);
 line(55,46,27,76,2);line(103,46,127,76,2);
 for(const y of [45,75,79])line(0,y,159,y,2);
 for(const y of [66,70]){line(0,y,46,y,2);line(97,y,159,y,2);}
 for(const x of [5,23,39,121,137,153]){rect(x,68,5,2,3);rect(x,73,5,1,2)}
 for(const x of [48,104]){line(x,49,x+(x<80?-8:8),64,2);p(x,50,3);p(x+(x<80?-8:8),64,3)}
 // Open landing deck: no rectangle or framing around the ship.
 // The 48x24 ship patch is precomposited over these exact deck pixels.
 // A low, broad cast shadow is part of the ground, not a HUD border.
 for(let y=58;y<72;y++)for(let x=49;x<96;x++){
  let dx=x-73,dy=y-65;if(dx*dx*49+dy*dy*529<=25921)p(x,y,0);
 }
 // Foreground service bollards, stairs and cargo entrance.
 palette(0,5,5,5,1);palette(15,5,5,5,1);
 for(const [x,y] of [[3,51],[21,57],[35,49],[139,48],[151,63]]){
  rect(x,y,7,9,0);rect(x+1,y,5,3,2);line(x+1,y,x+5,y,3);line(x+1,y+4,x+1,y+7,2);p(x+3,y+5,3);
 }
 for(const y of [64,67,70]){line(2,y,15,y,2);line(145,y,158,y,2)}
 // Continue the same perspective deck down into the former footer.
 rect(0,80,160,8,1);line(0,80,159,80,2);
 line(9,79,1,87,3);line(153,79,159,85,3);
 for(const x of [18,45,109,137]){rect(x,84,8,2,2);p(x,84,3)}
 // Distinct usable-looking entrances, rather than a row of identical
 // illuminated windows. All are invented architecture; no hidden
 // information or actual stock/quest state is encoded in scenery.
 // Market: recessed delivery shutters and stacked cargo crates.
 rect(0,25,48,11,1);line(0,25,47,25,3);line(0,35,47,35,2);
 for(const x of [4,20,36]){
  rect(x,27,10,8,0);line(x,27,x+9,27,2);
  rect(x+1,30,4,4,2);p(x+2,31,3);rect(x+5,29,4,5,1);line(x+5,29,x+8,29,3);
 }
 // Navigator: panoramic holographic chart behind the existing sign.
 rect(57,32,47,8,0);line(57,32,103,32,2);line(57,39,103,39,2);
 for(const seg of [[62,37,72,34],[72,34,83,37],[83,37,95,34]])line(...seg,1);
 for(const [x,y] of [[62,37],[72,34],[83,37],[95,34]]){p(x,y,3);p(x+1,y,2);}
 // Shipyard: broad, recessed launch tunnel; rails and a wide rolling door.
 rect(0,48,40,16,0);rect(1,48,38,2,2);line(2,48,37,48,3);
 rect(2,50,3,13,2);rect(35,50,3,13,2);rect(7,51,26,9,1);
 for(const y of [53,56,59])line(7,y,32,y,2);
 for(const x of [10,29]){line(x,61,x-2+(x>20?4:0),65,3);}
 // Service: low docking arm and power coupler above the work lane.
 palette(12,7,3,1,2);
 rect(98,57,20,7,0);line(98,57,117,57,2);rect(100,59,5,4,2);
 line(105,60,111,60,3);rect(111,59,5,4,1);p(114,60,3);
 // Bank: small armored vault entrance with double vertical lock bars.
 palette(16,8,3,1,1);
 rect(128,64,24,8,0);line(128,64,151,64,2);rect(132,65,16,7,1);
 line(135,65,135,71,3);line(144,65,144,71,3);
 rect(138,67,4,3,2);p(140,68,3);
 // Career office: illuminated doorway and three slim glass panels.
 rect(9,65,29,7,0);line(9,65,37,65,2);
 for(const x of [12,20,28]){rect(x,66,5,5,1);line(x,66,x+4,66,3);p(x+2,69,2);}
 if(tech!==7){
  const standard=a.slice();
  if(tech===0)frontierPort({p,rect,line,poly,palette});
  else regionalPort(tech,{p,rect,line,poly,palette});
  // Identical underlay for the approved hulls and outlined nameplates.
  for(let y=72;y<96;y++)for(let x=48;x<96;x++)a[y*W+x]=standard[y*W+x];
  for(let y=96;y<104;y++)for(let x=56;x<128;x++)a[y*W+x]=standard[y*W+x];
 }
 // T6 uses the full scene budget; simplify only its footer strip for the
 // longer landed-control signs. Preserve every architectural pixel above.
 if(tech===6)rect(0,80,160,8,1);
 // Original compact 5x5 letters with a one-pixel dark silhouette.
 // Leave all other pixels of the architecture visible, even inside
 // the label cells. No opaque black rectangle or padding tiles.
 const font=UI_GLYPHS;
 const labels=[[1,1,"MARKET"],[7,3,"GALAXY MAP"],[0,5,"SHIPYARD"],[12,6,"SERVICE"],[15,7,"BANK"],[1,9,"CAREER"],[0,10,"B:LOCAL MAP"],[9,10,"HOLD START:TITLE"]];
 const signs=[];
 for(let k=0;k<labels.length;k++){
  const [x,y,label]=labels[k],pixels=[];let px=x*8+(k<6?6:1);
  for(const ch of label){
   const glyph=font[ch];if(!glyph)throw Error("Missing glyph "+ch);
   for(let j=0;j<5;j++)for(let i=0;i<glyph[j].length;i++)if(glyph[j][i]==="1")pixels.push([px+i,y*8+1+j]);
   px+=glyph[0].length+1;
  }
  const w=Math.ceil((px-x*8)/8);
  if(x+w>20||y< -3||y+3>=14)throw Error("Sign escapes screen");
  for(const [i,j] of pixels)for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++)p(i+dx,j+dy,0);
  for(const [i,j] of pixels)p(i,j,3);
  // Common sign ramp; selected ink changes only its brightest color.
  palette(x,y,w,1,7);
  signs.push([x,y+3,w]);
 }
 const plaqueX=19,plaqueY=7;
 // This is part of the actual entrance cladding, not a separate flag.
 rect(plaqueX*8,plaqueY*8,8,8,1);line(152,32,159,32,2);
 const seen=new Map(),patterns=[],map=[];
 function tile(x,y){let b=[];for(let j=0;j<8;j++){let lo=0,hi=0;for(let i=0;i<8;i++){let v=a[(y*8+j)*W+x*8+i];lo=2*lo+(v&1);hi=2*hi+(v>>1)}b.push(lo,hi)}return b}
 function intern(data){
  const key=data.join(",");
  if(!seen.has(key)){seen.set(key,patterns.length);patterns.push(data)}
  const k=seen.get(key);return k<91?k:k+6;
 }
 for(let y=0;y<14;y++)for(let x=0;x<20;x++){
  const i=y*20+x;
  if(y>=9&&y<=11&&x>=6&&x<=11){map.push(224+(y-9)*6+x-6);attrs[i]=15;continue}
  if(y===12&&x>=7&&x<=15){map.push(242+x-7);attrs[i]=15;continue}
  if(x===plaqueX&&y===plaqueY){map.push(255);continue}
  map.push(intern(tile(x,y)));
 }
 // Selected arrows are tiny preloaded tile variants, not OAM sprites.
 const selected=[];
 for(const [x,y,w] of signs.slice(0,6)){
  const X=x*8,Y=(y-3)*8,old=a.slice(),points=[[1,2],[2,3],[3,4],[2,5],[1,6]];
  for(const [i,j] of points)for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++)p(X+i+dx,Y+j+dy,0);
  for(const [i,j] of points)p(X+i,Y+j,3);
  selected.push(intern(tile(x,y)));
  a.set(old);
 }
 if(patterns.length>210||patterns.length<=122)throw Error("Terminal bank-1 allocation");
 const plaques=[];
 for(let g=0;g<5;g++){
  rect(152,32,8,8,1);line(152,32,159,32,2);line(152,39,159,39,0);
  if(g===0)line(154,35,157,35,3);
  if(g===1){rect(154,34,1,4,3);rect(157,34,1,4,2)}
  if(g===2){p(155,34,3);line(153,36,157,36,3);p(155,38,2)}
  if(g===3){line(153,34,157,34,3);line(153,37,157,37,2)}
  if(g===4){p(153,34,2);p(157,34,2);p(155,36,3);p(155,38,2)}
  plaques.push(...tile(plaqueX,plaqueY));
 }
 // The same compact outlined glyphs as the destination signs.
 // Preserve the original deck between letters; no opaque text cells.
 // Short names center below the ship. Long names clear CAREER without
 // shortening the actual catalog name.
 const names=["Flea","Gnat","Firefly","Mosquito","Bumblebee","Beetle","Hornet","Grasshopper","Termite","Wasp"],nameplates=[];
 for(const name of names){
  const old=a.slice(),pixels=[],label=name.toUpperCase();
  const width=[...label].reduce((n,ch)=>n+font[ch][0].length+1,0)-1;
  let px=Math.max(57,Math.round(73-width/2));
  if(px+width>=128)throw Error("Ship name escapes deck "+name);
  for(const ch of label){
   const glyph=font[ch];
   for(let j=0;j<5;j++)for(let i=0;i<glyph[j].length;i++)
    if(glyph[j][i]==="1")pixels.push([px+i,73+j]);
   px+=glyph[0].length+1;
  }
  for(const [i,j] of pixels)for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++)p(i+dx,j+dy,0);
  for(const [i,j] of pixels)p(i,j,3);
  const plate=[];
  for(let x=7;x<=15;x++)plate.push(...tile(x,12));
  nameplates.push(plate);a.set(old);
 }
 if(new Set(nameplates.map(x=>x.join(","))).size!==names.length)throw Error("Duplicate ship name art");
 const nameplateHeader="/* Generated by scripts/generate_hub_landscape_tiles.mjs. GPL-2.0-or-later. */\n"+
  "/* Native composited deck label, bank 1 tiles 242..250, catalog order. */\n"+
  "#define ST_DOCK_NAMEPLATE_COUNT 9u\n"+
  "static const uint8_t dock_nameplate_patterns[ST_BUYABLE_SHIPS][ST_DOCK_NAMEPLATE_COUNT * 16u]={\n"+
  nameplates.map((plate,i)=>"    { /* "+names[i]+" */\n"+
   Array.from({length:9},(_,j)=>"        "+plate.slice(j*16,(j+1)*16).join(",")+",").join("\n")+"\n    },").join("\n")+"\n};\n";
 const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 const decl=(name,a,n)=>`static const uint8_t ${name}[${a.length}u]={\n${fmt(a,n)}\n};\n`;
 // Padded hardware map planes cover all eighteen visible rows. The
 // three instrument rows and bottom help row start blank; no separate
 // full-screen cls/attribute clear is needed on this scene.
 function padded(src){
  const dst=new Uint8Array(32*18);
  for(let y=0;y<14;y++)dst.set(src.slice(y*20,y*20+20),(y+3)*32);
  return Array.from(dst);
 }
 const header=`/* T7 interactive terminal: native scene, bank 1, hull 224..241. */\n#define ST_TERMINAL_TILES ${patterns.length}u\n#ifdef ST_HUB_TERMINAL_DATA\n`+
   decl("terminal_patterns",patterns.flat(),16).replace("static const","const")+
   decl("terminal_map_dma",padded(map),32).replace("static const","const")+
   decl("terminal_attrs_dma",padded(attrs),32).replace("static const","const")+
   `#else\nextern const uint8_t terminal_patterns[${patterns.length*16}u];\nextern const uint8_t terminal_map_dma[576u];\nextern const uint8_t terminal_attrs_dma[576u];\n`+
   decl("terminal_map",map,20)+decl("terminal_attrs",Array.from(attrs),20)+decl("terminal_plaques",plaques,16)+decl("terminal_signs",signs.flat(),3)+decl("terminal_selected",selected,6)+"#endif\n";
 const deck=[];
 for(let y=72;y<96;y++)for(let x=48;x<96;x++)deck.push(a[y*W+x]);
 return {header,count:patterns.length,signs,deck,nameplateHeader,nameplates,names};
}
function completeHeader(){
 const old=hubLandscape().header,terminal=terminalLandscape().header;
 return old.replace("#define ST_HUB_LANDSCAPE_TILES_H\n","#define ST_HUB_LANDSCAPE_TILES_H\n#ifndef ST_HUB_TERMINAL_DATA\n")
           .replace("\n#endif\n","\n#endif\n"+terminal+"#endif\n");
}
writeFileSync(new URL('../src/hub_landscape_tiles.h',import.meta.url),completeHeader());
const terminal=terminalLandscape();
const catalog=readFileSync(new URL('../src/ship_catalog.c',import.meta.url),'utf8');
const catalogNames=[...catalog.matchAll(/\{\s*"([^"]+)",\s*\d+,[^\n]*\},/g)].slice(0,terminal.names.length).map(x=>x[1]);
if(JSON.stringify(catalogNames)!==JSON.stringify(terminal.names))throw Error("Dock nameplates must follow the actual ship catalog");
const deck=terminal.deck;
writeFileSync(new URL('../src/dock_nameplate_tiles.h',import.meta.url),terminal.nameplateHeader);
writeFileSync(new URL('../src/dock_berth_background_tiles.h',import.meta.url),
 "/* Generated by scripts/generate_hub_landscape_tiles.mjs. GPL-2.0-or-later. */\n"+
 "/* Native 48x24 color indices, shared with the offline berth compositor. */\n"+
 "static const uint8_t dock_berth_background[1152u]={\n"+
 Array.from({length:24},(_,i)=>"    "+deck.slice(i*48,i*48+48).join(",")+",").join("\n")+"\n};\n");

const frontier=terminalLandscape(0);
if(frontier.deck.join(',')!==deck.join(',')||frontier.nameplateHeader!==terminal.nameplateHeader||frontier.signs.join(',')!==terminal.signs.join(','))throw Error("Frontier changed shared berth or controls");
writeFileSync(new URL('../src/frontier_port_tiles.h',import.meta.url),frontier.header.replace(/ST_TERMINAL_TILES/g,"ST_FRONTIER_TILES").replace(/ST_HUB_TERMINAL_DATA/g,"ST_FRONTIER_DATA").replace(/\bterminal_/g,"frontier_").replace("T7 interactive terminal","T0 frontier settlement").replace("/* T0", "/* Generated by scripts/generate_hub_landscape_tiles.mjs. GPL-2.0-or-later. */\n/* T0"));

for(let tech=1;tech<=6;tech++){
 const regional=terminalLandscape(tech);
 if(regional.deck.join(',')!==deck.join(',')||regional.nameplateHeader!==terminal.nameplateHeader||regional.signs.join(',')!==terminal.signs.join(','))throw Error("Regional port changed shared berth or controls "+tech);
 writeFileSync(new URL('../src/port_'+tech+'_tiles.h',import.meta.url),regional.header.replace(/ST_TERMINAL_TILES/g,"ST_PORT_"+tech+"_TILES").replace(/ST_HUB_TERMINAL_DATA/g,"ST_PORT_"+tech+"_DATA").replace(/\bterminal_/g,"port_"+tech+"_").replace("T7 interactive terminal","T"+tech+" regional terminal").replace("/* T"+tech,"/* Generated by scripts/generate_hub_landscape_tiles.mjs. GPL-2.0-or-later. */\n/* T"+tech));
}
