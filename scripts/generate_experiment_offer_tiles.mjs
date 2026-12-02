// Original native Starport Trader artwork. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
import {sceneById,pack} from './quest_scene_layout.mjs';
function experimentArt(){
 const W=160,H=96,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 // Orbital research chamber: structural arch and deep, recessed aperture.
 rect(0,8,160,6,1);line(0,14,159,14,2);rect(104,2,56,3,1);
 for(let x=108;x<156;x+=8)rect(x,3,3,1,3);
 poly([[0,15],[30,15],[48,30],[48,70],[32,80],[0,80]],1);
 poly([[160,15],[130,15],[112,30],[112,70],[128,80],[160,80]],1);
 line(30,16,46,31,2);line(130,16,114,31,2);line(31,79,47,70,2);line(129,79,113,70,2);
 for(const x of [8,136]){
   rect(x,24,16,44,2);rect(x+2,26,12,40,0);rect(x+4,28,8,36,1);
   for(let y=30;y<64;y+=8){rect(x+6,y,4,2,3);rect(x+5,y+3,6,1,2);}
   rect(x-2,70,20,5,2);line(x-2,70,x+17,70,3);
 }
 rect(48,16,64,56,0);
 // Layered violet containment rings around a dark center, asymmetric
 // highlights give the scene depth; illustrative, not the future reward.
 const cx=80,cy=44;
 for(let y=16;y<72;y++)for(let x=48;x<112;x++){
   const dx=x-cx,dy=y-cy,rr=dx*dx+dy*dy;let c=0;
   if(rr>=24*24&&rr<=28*28)c=1;
   if(rr>=22*22&&rr<24*24)c=2;
   if(rr>=20*20&&rr<22*22)c=3;
   if(rr>=17*17&&rr<20*20)c=1;
   if(rr>=15*15&&rr<17*17)c=2;
   if(rr>=13*13&&rr<15*15)c=3;
   if(rr>=10*10&&rr<13*13)c=1;
   if(rr>=10*10&&rr<20*20&&Math.abs(dx+Math.floor(dy*0.8))<=2)c=3;
   if(rr>=20*20&&rr<27*27&&Math.abs(dx-Math.floor(dy*0.8))<=1)c=3;
   p(x,y,c);
 }
 for(const x of [48,104])for(const y of [20,60]){rect(x,y,8,8,1);line(x,y,x+7,y,2);rect(x+3,y+3,2,2,3);}
 rect(72,16,16,3,1);rect(72,69,16,3,1);rect(78,17,4,1,3);rect(78,70,4,1,3);
 // Foreground catwalk and consoles; preserve the live world name.
 rect(0,80,160,16,1);line(0,80,159,80,2);
 poly([[56,80],[104,80],[128,96],[32,96]],2);poly([[64,81],[96,81],[110,96],[50,96]],1);
 line(57,80,33,95,3);line(103,80,127,95,3);for(let y=85;y<96;y+=5)line(56-(y-85),y,104+(y-85),y,2);
 for(const x of [0,128]){rect(x,84,32,12,0);rect(x+2,86,28,8,2);rect(x+4,87,24,5,1);for(let j=0;j<3;j++)rect(x+6+j*8,88,4,2,3);}
 return pack(sceneById('experiment'),a);
}
writeFileSync(new URL('../src/experiment_offer_tiles.h',import.meta.url),experimentArt().header);
