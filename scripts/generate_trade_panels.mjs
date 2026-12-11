// Original four-color native commodity panels and owner-approved 8x8 circular keycaps. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function cut(good){
 const p=Array.from({length:32},()=>Array(32).fill(0));
 const dot=(x,y,c)=>{if(x>=0&&x<32&&y>=0&&y<32)p[y][x]=c};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)dot(i,j,c)};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),dy=-Math.abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,e=dx+dy;while(true){dot(x,y,c);if(x===X&&y===Y)break;let z=e*2;if(z>=dy){e+=dy;x+=sx}if(z<=dx){e+=dx;y+=sy}}};
 const poly=(a,c)=>{for(let y=Math.min(...a.map(v=>v[1]));y<=Math.max(...a.map(v=>v[1]));y++){let q=[];for(let i=0;i<a.length;i++){let [x1,y1]=a[i],[x2,y2]=a[(i+1)%a.length];if(y1!==y2&&y>=Math.min(y1,y2)&&y<Math.max(y1,y2))q.push(x1+(y-y1)*(x2-x1)/(y2-y1))}q.sort((a,b)=>a-b);for(let i=0;i+1<q.length;i+=2)for(let x=Math.ceil(q[i]);x<=Math.floor(q[i+1]);x++)dot(x,y,c)}for(let i=0;i<a.length;i++)line(...a[i],...a[(i+1)%a.length],c)};
 const oval=(x,y,rx,ry,c)=>{for(let j=-ry;j<=ry;j++)for(let i=-rx;i<=rx;i++)if(i*i*ry*ry+j*j*rx*rx<=rx*rx*ry*ry)dot(x+i,y+j,c)};
 function crate(x,y){rect(x,y,14,12,1);rect(x+1,y+1,11,10,2);line(x,y,x+4,y-3,2);line(x+4,y-3,x+16,y-3,3);line(x+16,y-3,x+13,y,3);rect(x+5,y-2,10,2,2);rect(x+14,y-1,3,10,1);line(x+13,y+11,x+16,y+8,2);line(x+1,y+1,x+1,y+10,3);line(x+2,y+1,x+11,y+1,3);line(x+2,y+2,x+10,y+9,1);line(x+10,y+2,x+2,y+9,1);rect(x+6,y+4,3,3,3)}
 if(good===0||good===2){
   crate(4,7);crate(2,18);
   if(good===2){
     line(17,10,24,10,3);line(18,11,23,11,2);rect(19,12,4,2,3);
     for(let y=14;y<29;y++){let a=y<18?18-Math.floor((y-14)/2):y>25?16+y-25:16,b=y<18?24+Math.floor((y-14)/2):y>25?28-(y-25):28;for(let x=a;x<=b;x++)dot(x,y,3);dot(a,y,2);dot(b,y,2)}
     line(19,25,25,17,1);line(22,21,19,19,1);line(23,20,26,20,1);line(21,23,18,22,1);line(21,23,24,23,1);line(24,18,23,16,1);line(18,29,27,29,2);
   }else{rect(18,12,9,3,2);rect(20,10,5,2,3);rect(17,15,12,14,1);rect(18,16,10,12,2);rect(19,17,2,9,3);dot(24,19,1);rect(23,20,3,3,1);rect(22,22,5,3,1);rect(23,25,3,1,1);dot(23,22,3);line(17,28,28,28,3)}
 }else if(good===1){ // rolled furs in a wooden shipment case
   crate(3,17);poly([[5,5],[12,3],[27,8],[28,23],[21,28],[12,25],[4,16]],1);
   poly([[7,6],[13,5],[26,10],[26,22],[21,26],[12,23],[6,15]],2);oval(11,11,5,6,3);oval(11,11,3,4,1);oval(11,11,2,2,2);
   for(let i=0;i<8;i++)line(15+i%3,10+i*2,22+i%3,12+i*2,1);
   line(15,8,15,25,3);line(22,10,22,26,3);
 }else if(good===3){ // unrefined ore in an open container
   poly([[2,14],[11,9],[29,13],[29,27],[21,30],[2,25]],1);poly([[3,15],[21,19],[21,28],[3,24]],2);
   poly([[5,12],[8,6],[15,4],[19,9],[17,16],[9,17]],2);poly([[8,6],[15,4],[14,10],[5,12]],3);
   poly([[16,14],[20,7],[27,9],[29,16],[21,19]],2);line(20,7,21,15,3);line(21,15,29,16,3);line(3,17,21,21,3);line(21,21,29,17,3);
   for(let i=0;i<3;i++)line(6+5*i,17+i,6+5*i,25+i,1);
 }else if(good===4){ // games: cartridges + portable screen and controls
   rect(4,5,20,14,1);rect(5,6,18,12,2);rect(7,7,14,9,0);rect(8,8,12,7,1);
   line(9,13,12,10,3);line(12,10,15,13,3);rect(16,9,3,3,2);rect(6,19,16,3,3);
   poly([[7,22],[14,20],[22,20],[27,23],[28,28],[24,29],[19,26],[14,26],[9,29],[5,27]],2);
   rect(8,23,5,1,1);rect(10,21,1,5,1);oval(22,23,1,1,3);oval(25,25,1,1,3);rect(3,3,7,2,3);
 }else if(good===5){ // science-fiction blaster, in protective case
   rect(3,5,26,23,1);rect(4,6,24,21,2);rect(5,7,22,19,1);rect(4,6,24,1,3);rect(5,25,22,1,3);
   poly([[6,12],[9,10],[23,10],[27,13],[24,16],[15,16],[13,23],[9,23],[10,16],[6,16]],3);
   rect(10,12,13,2,2);rect(23,12,4,1,0);rect(12,17,3,2,0);line(11,19,10,22,2);rect(7,7,6,1,2);
 }else if(good===6){ // medkit and ampoules
   rect(3,9,24,19,1);rect(4,10,22,17,2);rect(9,6,12,4,3);rect(11,7,8,2,0);rect(4,10,22,2,3);
   rect(12,13,6,11,3);rect(9,16,12,5,3);rect(13,14,4,9,1);rect(10,17,10,3,1);
   for(let x of [5,22]){rect(x,20,3,6,3);dot(x+1,19,3);rect(x+1,22,1,3,1)}
 }else if(good===7){ // industrial motor and toothed cog
   rect(3,13,17,14,1);rect(4,14,15,11,2);for(let x=5;x<19;x+=3)line(x,15,x,24,1);
   rect(3,10,5,4,3);rect(19,17,8,6,3);rect(23,18,5,4,2);
   oval(19,11,10,9,1);for(let i=0;i<8;i++){let x=19+Math.round(Math.cos(i*Math.PI/4)*9),y=11+Math.round(Math.sin(i*Math.PI/4)*8);rect(x-2,y-2,4,4,2)}
   oval(19,11,8,7,2);oval(19,11,4,4,0);oval(19,11,2,2,3);line(4,27,28,27,3);
 }else if(good===8){ // rare alien crystal cluster
   rect(3,24,26,5,1);rect(4,24,24,2,2);
   poly([[4,23],[3,12],[8,7],[14,14],[14,24]],2);poly([[3,12],[8,7],[8,22]],3);
   poly([[10,24],[11,8],[17,3],[22,8],[24,23],[17,27]],2);poly([[11,8],[17,3],[17,26],[10,24]],3);line(17,3,22,8,1);line(17,10,24,23,1);
   poly([[21,24],[24,10],[29,15],[28,25]],2);line(24,10,24,23,3);dot(6,4,3);dot(26,5,3);
 }else if(good===9){ // packed service robot
   rect(8,5,16,11,1);rect(9,6,14,9,2);rect(11,8,10,4,0);rect(12,9,2,2,3);rect(18,9,2,2,3);
   line(16,5,16,2,3);rect(15,2,3,2,3);rect(13,16,6,2,3);rect(7,18,18,9,1);rect(8,19,16,7,2);
   rect(12,20,8,4,3);line(14,21,18,21,1);line(14,23,18,23,1);rect(3,18,4,7,2);rect(25,18,4,7,2);rect(9,27,6,3,3);rect(17,27,6,3,3);
 }
 for(let x=1;x<31;x++){dot(x,0,1);dot(x,31,1)}for(let y=1;y<31;y++){dot(0,y,1);dot(31,y,1)}
 dot(1,1,2);dot(30,1,2);dot(1,30,2);dot(30,30,2);
 const out=[];for(let ty=0;ty<4;ty++)for(let tx=0;tx<4;tx++)for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let c=p[ty*8+y][tx*8+x];lo|=(c&1)<<(7-x);hi|=((c>>1)&1)<<(7-x)}out.push(lo,hi)}return out;
}
function caps(){const a=[];for(const letter of [["0110","1001","1001","1111","1001","1001"],["1110","1001","1110","1001","1001","1110"]])for(let y=0;y<8;y++){let bits=0;for(let x=0;x<8;x++){let inside=(x>=1&&x<=6&&y>=1&&y<=6)||(x>=2&&x<=5&&(y===0||y===7))||(y>=2&&y<=5&&(x===0||x===7));if(x>=2&&x<6&&y>=1&&y<7&&letter[y-1][x-2]==="1")inside=false;if(inside)bits|=128>>x}a.push(bits,bits)}return a}
function header(){const goods=["Water","Furs","Food","Ore","Games","Blasters","Medicine","Machines","Alien Crystals","Robots"];const cuts=goods.map((_,i)=>cut(i));if(new Set(cuts.map(a=>a.join(","))).size!==10)throw Error("duplicate art");return "/* Generated by scripts/generate_trade_panels.mjs; GPL-2.0-or-later. */\n#ifndef ST_TRADE_PANEL_TILES_H\n#define ST_TRADE_PANEL_TILES_H\nstatic const uint8_t trade_panel_tiles[10][256]={\n"+cuts.map((a,i)=>"    { /* "+goods[i]+" */\n"+Array.from({length:16},(_,j)=>"        "+a.slice(j*16,j*16+16).join(",")+",").join("\n")+"\n    },").join("\n")+"\n};\nstatic const uint8_t control_cap_tiles[32]={"+caps().join(",")+"};\n#endif\n"}
writeFileSync(new URL('../src/trade_panel_tiles.h',import.meta.url),header());
