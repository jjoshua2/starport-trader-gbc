// Original native port panorama; GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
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
writeFileSync(new URL('../src/hub_landscape_tiles.h',import.meta.url),hubLandscape().header);
