// Original cosmetic native art, GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function makeVistas(){
 const W=160,H=112;
 function render(k){
   const a=new Uint8Array(W*H);
   const p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c};
   const rect=(x,y,w,h,c)=>{for(let yy=y;yy<y+h;yy++)for(let xx=x;xx<x+w;xx++)p(xx,yy,c)};
   function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
   function poly(q,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
   function disk(cx,cy,r,c){for(let y=-r;y<=r;y++)for(let x=-r;x<=r;x++)if(x*x+y*y<=r*r)p(cx+x,cy+y,c)}
   function star(x,y){p(x,y,3);p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1)}
   let state=12345+321*k;
   function rng(n){state=(Math.imul(1664525,state)+1013904223)>>>0;return (state>>>16)%n}
   for(let i=0;i<85;i++)p(rng(158)+1,rng(65)+1,1+rng(3));
   for(let [x,y] of [[8,14],[34,22],[53,8],[147,17],[78,31]])star(x,y);
   if(k===0){
     // Dust-lit orbital approach with layered ridges, a mesa and landing gantry.
     for(let y=14;y<77;y++)for(let x=83;x<148;x++){
       let dx=x-115,dy=y-45;if(dx*dx+dy*dy<=30*30){
         let v=dx+Math.floor(dy/2)<-2?2:1;
         if(dx+dy<-16)v=3;if((y+Math.floor(x/8))%11<2&&v>1)v--;
         p(x,y,v);
       }
     }
     disk(108,34,5,1);disk(109,33,3,2);disk(129,52,6,1);
     poly([[0,78],[13,64],[29,64],[38,71],[56,66],[69,81],[87,74],[103,77],[124,67],[143,66],[159,78],[159,112],[0,112]],1);
     poly([[0,94],[10,84],[23,80],[43,80],[51,86],[72,89],[86,78],[103,78],[113,86],[134,83],[159,94],[159,112],[0,112]],2);
     poly([[0,100],[18,91],[43,91],[58,97],[81,96],[90,91],[118,91],[136,97],[159,100],[159,112],[0,112]],1);
     line(13,64,29,64,3);line(124,67,143,66,3);line(23,80,43,80,3);line(86,78,103,78,3);
   }else if(k===1){
     // Ocean-like cosmetic horizon, clouds and offshore platforms.
     disk(112,45,31,1);disk(110,42,28,2);
     for(let y=17;y<=70;y++)for(let x=82;x<=140;x++){
       let dx=x-111,dy=y-45;if(dx*dx+dy*dy<27*27){
         if((y+Math.floor(x/9))%13<3)p(x,y,3);
         else if((x*3+y*5)%29<3)p(x,y,1);
       }
     }
     poly([[0,72],[23,68],[42,69],[54,74],[75,72],[98,68],[125,72],[159,69],[159,112],[0,112]],1);
     for(let i=0;i<28;i++){let y=74+rng(32),x=rng(144),w=5+rng(17);line(x,y,Math.min(159,x+w),y+(i%5===0?1:0),i%4===0?3:2)}
     rect(111,77,29,3,2);rect(117,80,4,21,1);rect(133,80,3,20,1);rect(115,69,20,8,1);line(115,69,134,69,3);
     rect(119,72,3,2,3);rect(125,72,3,2,3);rect(131,72,2,2,3);
   }else{
     // Industrial orbital city: strong silhouettes and layered structures.
     disk(119,38,30,1);disk(117,36,27,2);disk(111,29,19,3);disk(123,41,8,1);
     for(let i=0;i<13;i++){let x=4+i*12,y=54+rng(26),w=8+rng(4);rect(x,y,w,96-y,1);line(x,y,x+w-1,y,2);for(let yy=y+4;yy<92;yy+=6)for(let xx=x+2;xx<x+w-1;xx+=4)if(rng(4))rect(xx,yy,2,2,3)}
     rect(39,69,40,6,2);rect(51,63,10,6,1);line(55,61,55,49,3);
     for(let x=82;x<150;x+=21){rect(x,65,11,5,2);line(x+5,64,x+5,46,2);p(x+5,46,3)}
     poly([[0,91],[17,84],[45,84],[56,91],[95,91],[107,87],[134,87],[159,92],[159,112],[0,112]],1);
     line(17,84,45,84,3);line(107,87,134,87,3);
   }
   // Shared foreground approach rail and lit dock; consistent scale/ship trajectory.
   poly([[0,103],[15,96],[34,96],[43,102],[63,102],[71,106],[159,106],[159,112],[0,112]],1);
   line(0,103,15,96,2);line(15,96,34,96,3);line(34,96,43,102,2);
   rect(14,98,22,5,0);
   for(let x=16;x<=34;x+=5)rect(x,99,2,2,3);
   line(18,96,18,84,2);line(18,84,19,79,2);p(19,79,3);
   for(let x=48;x<155;x+=11)rect(x,108,3,1,3);
   line(0,111,159,111,2);
   // Viewfinder corners; no text or controls embedded in artwork.
   for(const [x,y,sx,sy] of [[3,4,1,1],[156,4,-1,1],[3,102,1,-1],[156,102,-1,-1]]){
     line(x,y,x+12*sx,y,2);line(x,y,x,y+9*sy,2);
   }
   return a;
 }
 const scenes=[];
 for(let k=0;k<3;k++){
   const a=render(k),patterns=[],seen=new Map(),map=[],attrs=[];
   for(let ty=0;ty<14;ty++)for(let tx=0;tx<20;tx++){
     let t=[];
     for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let v=a[(ty*8+y)*W+tx*8+x];lo=2*lo+(v&1);hi=2*hi+(v>>1)}t.push(lo,hi)}
     let key=t.join(",");
     if(!seen.has(key)){seen.set(key,patterns.length);patterns.push(t)}
     map.push(seen.get(key));
     const x=tx*8,y=ty*8;
     attrs.push(8+(y>=96?5:y>=72?4:(x>=80&&y>=8&&y<80)?3:1));
   }
   if(patterns.length>=224)throw Error("overlapping sprite tiles "+patterns.length);
   scenes.push({patterns:patterns.flat(),map,attrs,count:patterns.length});
 }
 const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 const array=(n,a)=>`static const uint8_t ${n}[${a.length}u]={\n${fmt(a,16)}\n};`;
 const header=`/* Original native approach murals, generated by scripts/generate_arrival_vista_tiles.mjs.\n * SPDX-License-Identifier: GPL-2.0-or-later */\n#ifndef ST_ARRIVAL_VISTA_TILES_H\n#define ST_ARRIVAL_VISTA_TILES_H\n${scenes.map((s,k)=>array("vista_patterns_"+k,s.patterns)+"\n"+array("vista_map_"+k,s.map)+"\n"+array("vista_attrs_"+k,s.attrs)).join("\n")}\nstatic const uint8_t *const vista_patterns[3]={vista_patterns_0,vista_patterns_1,vista_patterns_2};\nstatic const uint8_t *const vista_maps[3]={vista_map_0,vista_map_1,vista_map_2};\nstatic const uint8_t *const vista_attrs[3]={vista_attrs_0,vista_attrs_1,vista_attrs_2};\nstatic const uint8_t vista_counts[3]={${scenes.map(s=>s.count).join(",")}};\n#endif\n`;
 return {header,counts:scenes.map(s=>s.count),bytes:scenes.reduce((n,s)=>n+s.patterns.length+s.map.length+s.attrs.length,0)};
}
writeFileSync(new URL('../src/arrival_vista_tiles.h',import.meta.url),makeVistas().header);
