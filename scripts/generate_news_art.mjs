// Original native editorial illustrations. Four cover cuts and sixteen interior cuts.
// No exact destinations, identities, current prices, quantities or outcomes in the art.
// SPDX-License-Identifier: GPL-2.0-or-later
import {writeFileSync} from 'node:fs';
function makeArt(kind){
 const W=80,H=24,p=Array.from({length:H},()=>Array(W).fill(0));
 const dot=(x,y,c)=>{if(x>=1&&x<W-1&&y>=1&&y<H-1)p[y][x]=c};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)dot(i,j,c)};
 const oval=(x,y,rx,ry,c)=>{for(let j=-ry;j<=ry;j++)for(let i=-rx;i<=rx;i++)if(i*i*ry*ry+j*j*rx*rx<=rx*rx*ry*ry)dot(x+i,y+j,c)};
 const ln=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),dy=-Math.abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,e=dx+dy;while(true){dot(x,y,c);if(x===X&&y===Y)break;let z=e*2;if(z>=dy){e+=dy;x+=sx}if(z<=dx){e+=dx;y+=sy}}};
 function poly(points,c){let min=Math.min(...points.map(v=>v[1])),max=Math.max(...points.map(v=>v[1]));for(let y=min;y<=max;y++){let xs=[];for(let i=0;i<points.length;i++){let [x1,y1]=points[i], [x2,y2]=points[(i+1)%points.length];if(y1!==y2&&y>=Math.min(y1,y2)&&y<Math.max(y1,y2))xs.push(x1+(y-y1)*(x2-x1)/(y2-y1))}xs.sort((a,b)=>a-b);for(let i=0;i+1<xs.length;i+=2)for(let x=Math.ceil(xs[i]);x<=Math.floor(xs[i+1]);x++)dot(x,y,c)}for(let i=0;i<points.length;i++)ln(...points[i],...points[(i+1)%points.length],c)}
 function sky(){rect(1,1,78,22,1);for(let i=0;i<19;i++)dot(3+(i*19+kind*7)%74,2+(i*7+kind)%13,0)}
 function planet(x,y,rx,ry,ring=false){oval(x,y,rx,ry,3);oval(x-1,y-1,rx-1,ry-1,2);oval(x-3,y-2,Math.max(2,rx-4),Math.max(1,ry-3),0);if(ring){ln(x-rx-6,y+4,x+rx+5,y-4,3);ln(x-rx-6,y+3,x+rx+5,y-5,0)}}
 function ship(x,y,s=1){poly([[x,y],[x+8*s,y-3*s],[x+22*s,y-2*s],[x+31*s,y],[x+22*s,y+3*s],[x+8*s,y+2*s]],3);rect(x+10*s,y-s,8*s,2*s,0);ln(x-6*s,y,x,y,2)}
 function tower(x,y,w){rect(x,y,w,23-y,3);for(let a=x+1;a<x+w-1;a+=3)for(let b=y+2;b<22;b+=3)dot(a,b,2);ln(x+Math.floor(w/2),y,x+Math.floor(w/2),y-3,3)}
 function hills(phase){for(let x=1;x<79;x++){let y=15+Math.floor(2*Math.sin(x/7+phase)+2*Math.sin(x/15));rect(x,y,1,23-y,2);dot(x,y,3);if(x%4===0)dot(x,y+2,0)}}
 function person(x,y){oval(x,y,2,3,3);rect(x-3,y+4,7,7,3);rect(x-1,y+4,3,4,0)}
 sky();
 switch(kind){
 case 0: // commerce cover: crowded port
 planet(61,6,11,5,true);[ [6,12,9],[20,9,8],[31,14,13],[48,11,6],[65,15,9] ].forEach(a=>tower(...a));ship(17,5);break;
 case 1: // space cover: observatory, not a specific ship
 planet(19,8,12,7,true);rect(46,19,24,4,3);rect(56,13,4,7,3);oval(58,10,11,6,3);poly([[47,5],[68,4],[59,12]],2);ln(58,10,68,2,0);break;
 case 2: // landscape cover: orbital horizon
 planet(59,6,9,4);for(let x=1;x<79;x++){let y=13+Math.floor((x-40)*(x-40)/200);rect(x,y,1,23-y,2);dot(x,y,3);if((x+y)%5===0)dot(x,y+2,0)}ship(10,7);break;
 case 3: // civic cover: public plaza
 rect(1,19,78,4,2);for(let x of [8,60])tower(x,8,11);poly([[22,9],[40,3],[58,9]],3);rect(24,9,32,12,0);for(let x=25;x<56;x+=7)rect(x,10,3,11,3);person(17,13);person(63,13);break;
 case 4: // freight cranes
 rect(1,19,78,4,3);for(let x of [9,41]){rect(x,5,2,17,3);rect(x,4,26,2,3);ln(x,5,x+16,16,3);ln(x+25,5,x+25,13,0);rect(x+19,13,12,6,2)}break;
 case 5: // merchant arcade
 for(let x=3;x<78;x+=19){rect(x,7,16,16,3);for(let a=x+2;a<x+14;a+=4)rect(a,9,3,4,0);rect(x+3,16,10,7,2);ln(x,6,x+15,6,2)}person(23,12);person(59,12);break;
 case 6: // landing pad
 planet(64,7,7,4);for(let x=1;x<79;x++){let y=17+Math.floor(Math.abs(x-40)/12);rect(x,y,1,23-y,2)}oval(40,19,26,3,3);ship(24,11);ln(18,12,15,17,0);ln(47,12,50,17,0);break;
 case 7: // trade convoy
 ship(4,6);ship(32,16);rect(13,9,11,5,2);rect(22,7,10,5,2);planet(68,5,6,3);break;
 case 8: // close orbital craft
 planet(60,7,12,5,true);ship(8,13);poly([[17,12],[9,5],[27,10]],3);poly([[17,15],[9,21],[27,17]],3);break;
 case 9: // ring station
 oval(39,12,23,9,3);oval(39,12,17,5,1);oval(39,12,9,4,0);ln(39,3,39,21,3);ln(16,12,62,12,3);ship(47,4);break;
 case 10: // astronomical research satellite
 planet(18,15,14,6);rect(32,9,13,7,3);rect(12,4,18,4,2);rect(48,15,23,4,2);ln(28,6,35,11,0);ln(42,13,49,17,0);for(let x of [16,21,53,58,63])ln(x,x<30?4:15,x,x<30?7:18,3);oval(44,7,7,4,0);break;
 case 11: // launch from rocky moon
 hills(1);poly([[36,18],[36,7],[41,2],[46,7],[46,18]],3);rect(39,8,4,3,0);poly([[36,12],[29,18],[36,17]],3);poly([[46,12],[53,18],[46,17]],3);ln(38,19,36,22,0);ln(44,19,46,22,0);break;
 case 12: // valley and greenhouse
 hills(2);oval(21,17,13,7,3);oval(21,17,11,5,0);rect(8,17,27,4,2);for(let x=39;x<76;x+=7)ln(x,17,x-5,22,3);break;
 case 13: // weather and mountain pass
 poly([[1,22],[18,5],[29,16],[42,7],[60,22]],3);poly([[13,10],[18,5],[23,10]],0);poly([[37,12],[42,7],[49,13]],0);oval(62,6,12,3,2);for(let i=0;i<8;i++)ln(49+i*4,9,46+i*4,13,0);break;
 case 14: // coast and settlement
 hills(3);for(let x=1;x<36;x++)rect(x,16+Math.floor(x/8),1,6,1);for(let x=3;x<32;x+=7)ln(x,20,x+4,20,0);for(let x of [44,56,67])tower(x,12+(x%3),7);break;
 case 15: // agricultural fields
 planet(66,5,7,3);for(let y=12;y<23;y++)for(let x=1;x<79;x++)dot(x,y,((Math.floor((x+2*y)/5)+y)%3===0)?3:2);poly([[5,14],[17,6],[29,14]],3);rect(7,14,20,8,0);rect(15,15,5,7,3);break;
 case 16: // civic interior: assembly
 rect(1,18,78,5,2);rect(30,6,20,11,3);rect(34,8,12,5,0);for(let x of [9,21,58,70])person(x,11);rect(24,17,32,3,3);break;
 case 17: // medical/research facility exterior
 rect(13,7,54,15,3);rect(17,10,46,12,0);for(let x of [20,30,50,60])rect(x,12,4,5,2);rect(37,10,6,12,3);rect(32,14,16,4,3);rect(36,5,8,3,2);break;
 case 18: // cultural monument
 hills(0);rect(24,18,32,4,3);rect(31,15,18,4,3);poly([[35,15],[35,7],[40,2],[46,7],[46,15]],3);rect(38,7,4,5,2);person(15,13);person(65,13);break;
 case 19: // press interview
 rect(1,18,78,5,2);person(27,7);person(53,7);rect(11,17,58,4,3);ln(31,12,39,15,0);ln(49,12,41,15,0);oval(40,14,2,2,3);rect(5,4,12,8,3);rect(7,6,8,3,0);break;
 }
 for(let x=0;x<W;x++){p[0][x]=3;p[H-1][x]=3}for(let y=0;y<H;y++){p[y][0]=3;p[y][W-1]=3}
 return p;
}
function encode(p){let b=[];for(let ty=0;ty<3;ty++)for(let tx=0;tx<10;tx++)for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let c=p[ty*8+y][tx*8+x];lo|=(c&1)<<(7-x);hi|=((c>>1)&1)<<(7-x)}b.push(lo,hi)}return b}
function header(){let arrays=Array.from({length:20},(_,k)=>encode(makeArt(k)));if(new Set(arrays.map(b=>b.join(","))).size!==20)throw Error("duplicate art");return "/* Generated by scripts/generate_news_art.mjs; GPL-2.0-or-later. */\n#ifndef ST_NEWS_ART_TILES_H\n#define ST_NEWS_ART_TILES_H\n#define ST_NEWS_CUTS 20u\nstatic const uint8_t news_cuts[ST_NEWS_CUTS][480]={\n"+arrays.map(b=>"    {\n"+Array.from({length:30},(_,i)=>"        "+b.slice(i*16,(i+1)*16).join(",")+",").join("\n")+"\n    },").join("\n")+"\n};\n#endif\n"}
writeFileSync(new URL('../src/news_art_tiles.h',import.meta.url),header());
