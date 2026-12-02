// Original native Starport Trader art; GPL-2.0-or-later.
import {readFileSync,writeFileSync} from 'node:fs';
function packScene(id,rows,frame,rail){
 const W=160,H=96,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const stars=()=>{for(let k=0;k<33;k++){let x=(k*73+13)%156+2,y=16+(k*37+11)%70;p(x,y,k%7===0?3:k%3===0?2:1);}};
 const cap=()=>{rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,6,1);line(0,14,159,14,2);};
 if(id==="sealed_cargo"){
  // Three opaque unmarked containers in a freight hangar.
  cap();rect(0,16,160,60,1);
  poly([[16,16],[144,16],[112,36],[48,36]],2);
  rect(48,32,64,39,0);rect(53,36,54,33,1);
  for(let x=56;x<106;x+=8)rect(x,38,4,27,0);
  for(let y=40;y<=64;y+=8)line(53,y,106,y,2);
  poly([[0,16],[16,16],[48,36],[48,71],[24,82],[0,82]],0);
  poly([[160,16],[144,16],[112,36],[112,71],[136,82],[160,82]],0);
  line(16,17,47,36,3);line(144,17,113,36,3);
  for(const x of [8,144]){rect(x,24,8,52,1);rect(x+2,27,4,44,2);for(let y=32;y<68;y+=8)rect(x+2,y,4,2,3);}
  rect(0,74,160,22,1);line(0,74,159,74,2);
  poly([[55,74],[105,74],[145,96],[15,96]],2);poly([[61,74],[99,74],[125,96],[35,96]],1);
  line(55,74,16,95,3);line(105,74,144,95,3);
  const crate=(x,y,w,h,d)=>{
   poly([[x-3,y+h],[x+w+d+4,y+h],[x+w+d+9,y+h+4],[x-7,y+h+4]],0);
   poly([[x,y],[x+d,y-d],[x+w+d,y-d],[x+w,y]],3);
   poly([[x+w,y],[x+w+d,y-d],[x+w+d,y+h-d],[x+w,y+h]],1);
   rect(x,y,w,h,2);rect(x+2,y+2,w-4,h-4,1);
   rect(x+4,y+4,w-8,h-8,2);rect(x+5,y+5,w-10,h-10,1);
   line(x,y,x+w-1,y,3);line(x,y,x,y+h-1,3);
   for(const u of [x+4,x+w-6]){rect(u,y+3,3,h-6,2);rect(u,y+6,3,3,3);}
   rect(x+(w>>1)-3,y+(h>>1)-2,6,4,0);rect(x+(w>>1)-2,y+(h>>1)-1,4,2,3);line(x+w,y+1,x+w,y+h,0);
  };
  crate(28,43,28,29,7);crate(91,43,28,29,7);crate(58,55,33,31,8);
 }else if(id==="invasion"){
  // Illustrative threat briefing, not an outcome or undisclosed route.
  stars();cap();
  for(let y=20;y<96;y++)for(let x=74;x<160;x++){
   let dx=x-124,dy=y-67,rr=dx*dx+dy*dy;
   if(rr>43*43)continue;
   let c=1;if(dx<12){c=(Math.floor((y+dx*dx/170)/7)%3===0)?3:2;if((y+2*x)%17===0)c=1;}
   if(rr>40*40&&dx<5)c=3;p(x,y,c);
  }
  const ship=(x,y,s)=>{
   const q=(u,v)=>[x+u*s,y+v*s];
   poly([q(-9,1),q(-7,-3),q(-3,-4),q(0,-7),q(3,-4),q(7,-3),q(9,1),q(4,4),q(0,2),q(-4,4)],1);
   poly([q(-7,0),q(-3,-3),q(0,-5),q(3,-3),q(7,0),q(0,2)],2);
   line(x-6*s,y,x+6*s,y,3);rect(x-s,y-2*s,2*s+1,s+1,3);p(x,y+2*s,3);
  };
  ship(29,33,1);ship(65,28,1);ship(47,54,2);ship(17,76,1);ship(80,75,1);
  rect(0,89,160,7,1);line(0,89,159,89,2);for(let x=8;x<154;x+=24)rect(x,92,8,2,3);
 }else if(id==="monster"){
  // Organic leviathan with segmented carapace and a small craft for scale.
  stars();cap();
  poly([[0,82],[18,74],[33,68],[48,69],[67,79],[73,96],[0,96]],1);
  line(1,82,18,74,2);line(18,74,33,68,2);
  poly([[50,54],[58,41],[69,36],[77,26],[95,21],[113,25],[132,36],[141,50],[138,63],[126,71],[111,76],[98,72],[87,74],[74,69],[60,67]],1);
  poly([[60,52],[67,42],[80,34],[96,27],[112,30],[126,39],[133,49],[128,60],[113,68],[98,65],[87,68],[73,61]],2);
  poly([[81,35],[96,28],[110,32],[121,39],[113,42],[100,39],[89,43]],3);
  poly([[73,48],[82,41],[92,46],[89,55],[77,57],[65,54]],1);
  poly([[96,45],[106,40],[118,43],[127,50],[120,59],[109,61],[98,55]],1);
  line(101,47,120,49,3);line(120,49,124,53,2);
  for(let k=0;k<5;k++){const x=73+k*11,y=61+(k%2)*3;line(x,y,x-4,y+12,2);line(x-4,y+12,x-10,y+19,2);line(x-10,y+19,x-15,y+22,1);p(x-10,y+19,3);}
  poly([[128,39],[140,34],[151,37],[143,43],[137,45]],1);
  poly([[127,57],[144,61],[154,71],[141,68],[134,63]],2);
  rect(112,45,5,2,0);rect(113,45,2,1,3);
  poly([[14,43],[27,37],[39,42],[42,46],[28,50],[18,49]],2);
  poly([[22,43],[29,39],[35,43],[28,45]],3);line(7,46,16,46,3);line(4,49,16,49,2);
  rect(0,89,160,7,1);line(0,89,159,89,2);
 }else throw Error("unknown scene "+id);
 const patterns=[],map=[],attrs=[],seen=new Map();
 const flip=(t,h,v)=>{const o=[];for(let y=0;y<8;y++){let i=(v?7-y:y)*2;for(let k=0;k<2;k++){let b=t[i+k];if(h){let q=0;for(let n=0;n<8;n++)q=(q<<1)|((b>>n)&1);b=q;}o.push(b);}}return o;};
 for(let ty=0;ty<12;ty++)for(let tx=0;tx<20;tx++){
  if(ty===0&&tx<12){map.push(0);attrs.push(0);continue;}
  const tile=[];for(let yy=0;yy<8;yy++){let lo=0,hi=0;for(let xx=0;xx<8;xx++){const v=a[(ty*8+yy)*W+tx*8+xx];lo=lo*2+(v&1);hi=hi*2+(v>>1);}tile.push(lo,hi);}
  const k=tile.join(",");let entry=seen.get(k);if(!entry){let index=patterns.length/16;patterns.push(...tile);for(let y=0;y<2;y++)for(let x=0;x<2;x++){const key=flip(tile,x,y).join(",");if(!seen.has(key))seen.set(key,{index,flags:x*32+y*64});}entry=seen.get(k);}
  map.push(entry.index);const warm=id==="sealed_cargo"?ty>=4&&ty<=10&&tx>=3&&tx<=16:id==="invasion"?ty>=2&&ty<=10&&tx>=9:ty>=2&&ty<=10&&tx>=6;
  attrs.push((warm?14:15)|entry.flags);
 }
 if(frame.length!==80||rail.length!==20||rail.some(v=>v<242||v>244))throw Error("Unexpected divider");
 const railFirst=patterns.length/16;patterns.push(...frame.slice(32,80));
 const dialogue=[...rows,"","A: ACCEPT  B: BACK"];
 if(dialogue.some(x=>x.length>20))throw Error("Dialogue overflows "+id);
 for(let y=0;y<6;y++)for(let x=0;x<20;x++){
  if(y===4){map.push(railFirst+rail[x]-242);attrs.push(x===19?40:8);continue;}
  const c=(dialogue[y][x]||" ").charCodeAt(0),medium=y===0&&c>=65&&c<=90;
  map.push(medium?200+c-65:c-32);attrs.push(y===0?(medium?9:1):y===5?2:0);
 }
 const count=patterns.length/16;if(count<=64||count>192||map.length!==360)throw Error(id+" art budget "+count);
 const stride=a=>Array.from({length:18},(_,y)=>[...a.slice(y*20,y*20+20),...Array(12).fill(0)]).flat();
 const fmt=(arr,n)=>Array.from({length:Math.ceil(arr.length/n)},(_,i)=>"    "+arr.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 const prefix=id+"_offer",guard="ST_"+prefix.toUpperCase();
 const header=`/* Original native quest scene. Generated by scripts/generate_quest_offer_tiles.mjs.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ${guard}_TILES_H
#define ${guard}_TILES_H
#define ${guard}_COUNT ${count}u
#ifdef ${guard}_DEFINE
const uint8_t ${prefix}_tiles[${patterns.length}u]={
${fmt(patterns,16)}
};
const uint8_t ${prefix}_map[576u]={
${fmt(stride(map),32)}
};
const uint8_t ${prefix}_attrs[576u]={
${fmt(stride(attrs),32)}
};
#else
extern const uint8_t ${prefix}_tiles[${patterns.length}u];
extern const uint8_t ${prefix}_map[576u];
extern const uint8_t ${prefix}_attrs[576u];
#endif
#endif
`;
 return {id,count,patterns,map:stride(map),attrs:stride(attrs),header};
}
const scenes=[
  {
    "id": "sealed_cargo",
    "rows": [
      "SEALED CARGO",
      "Three sealed crates.",
      "Contents unknown.",
      "Price: 1000 cr"
    ]
  },
  {
    "id": "invasion",
    "rows": [
      "ALIEN INVASION",
      "Warn Gemulon before",
      "the invasion begins.",
      "Deadline: 6 warps"
    ]
  },
  {
    "id": "monster",
    "rows": [
      "SPACE MONSTER",
      "Defend Acamar from",
      "the space monster.",
      "Reward: 15000 cr"
    ]
  }
];
const frameSource=readFileSync(new URL('../src/story_frame.c',import.meta.url),'utf8');
const read=n=>frameSource.match(new RegExp('\\b'+n+'\\[\\d+u?\\]\\s*=\\s*\\{([^}]+)\\}'))[1].match(/0x[0-9a-f]+|\d+/gi).map(Number);
for(const scene of scenes){
 const art=packScene(scene.id,scene.rows,read('frame_tiles'),read('frame_rail'));
 writeFileSync(new URL('../src/'+scene.id+'_offer_tiles.h',import.meta.url),art.header);
}
