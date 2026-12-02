// Original native Starport Trader artwork. GPL-2.0-or-later.
import {readFileSync,writeFileSync} from 'node:fs';
function jarekArt(){
 const W=160,H=96,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 // Observation lounge: deep navy, luminous structural ribs, wide orbital window.
 rect(0,8,160,6,1);line(0,14,159,14,2);rect(100,2,60,2,1);for(let x=104;x<156;x+=8)rect(x,2,3,1,3);
 poly([[0,19],[10,15],[77,15],[87,23],[87,66],[76,74],[0,74]],1);
 poly([[3,23],[12,19],[75,19],[82,25],[82,64],[74,69],[3,69]],0);
 line(3,23,12,19,2);line(12,19,75,19,3);line(75,19,82,25,2);line(3,69,74,69,2);line(74,69,82,64,2);
 for(const [x,y,c] of [[9,28,2],[17,23,3],[28,37,1],[39,24,2],[55,28,1],[72,23,3],[75,44,2],[14,47,1],[62,36,3]])p(x,y,c);
 for(let y=22;y<65;y++)for(let x=5;x<64;x++){const dx=x-34,dy=y-43;if(dx*dx+dy*dy>21*21)continue;let c=1;if(dx<5){let v=(y+Math.floor(dx*dx/90))%11;c=v<4?3:2;if(v===4&&((x+y)&1))c=3;}if(dx*dx+dy*dy>19*19&&dx<0)c=3;p(x,y,c);}
 poly([[4,63],[15,59],[25,59],[30,62],[44,62],[54,54],[62,54],[69,59],[81,60],[81,69],[4,69]],1);
 poly([[47,61],[54,55],[59,55],[63,62],[70,62],[70,66],[47,66]],2);rect(55,57,4,2,3);rect(14,64,13,1,2);
 rect(88,16,3,56,1);rect(152,16,3,56,1);line(91,16,151,16,1);rect(156,15,4,58,2);rect(157,20,2,10,3);
 rect(0,74,160,22,1);line(0,74,159,74,2);
 poly([[0,96],[32,76],[44,76],[20,96]],2);poly([[45,96],[57,76],[66,76],[73,96]],2);
 poly([[5,95],[9,83],[34,81],[42,95]],0);poly([[9,91],[12,84],[33,83],[36,91]],2);rect(14,85,16,4,1);line(16,86,27,86,3);
 // Larger, original ambassador bust; portrait and room share dark tones.
 poly([[70,96],[76,78],[92,68],[104,65],[130,65],[145,72],[159,86],[159,96]],0);
 poly([[75,96],[81,80],[94,73],[108,70],[128,70],[143,76],[155,88],[155,96]],2);
 poly([[95,73],[112,83],[129,73],[137,96],[88,96]],1);
 poly([[104,71],[113,82],[124,71],[119,84],[115,94],[111,84]],3);line(80,82,95,74,3);line(130,74,146,83,3);rect(85,86,10,2,3);rect(136,85,4,4,3);p(137,86,0);p(138,87,0);
 poly([[96,35],[98,24],[105,19],[115,17],[126,19],[135,26],[139,36],[139,48],[134,58],[126,65],[114,68],[105,64],[99,57],[96,48]],0);
 poly([[99,35],[102,27],[108,23],[117,21],[125,23],[132,29],[135,37],[135,48],[131,56],[124,63],[115,65],[107,61],[102,55],[100,47]],2);
 poly([[100,37],[104,29],[111,25],[117,26],[122,30],[121,38],[117,43],[118,49],[115,56],[109,59],[104,54],[102,46]],3);
 poly([[126,29],[132,33],[134,39],[133,48],[130,54],[125,60],[119,62],[123,56],[125,48]],1);
 poly([[96,38],[96,29],[100,23],[108,18],[117,16],[127,18],[134,23],[138,31],[138,37],[133,33],[129,29],[123,28],[117,25],[110,28],[104,27],[100,33]],1);
 line(104,22,113,19,2);line(114,19,122,20,3);line(124,21,130,24,2);
 poly([[134,42],[138,39],[140,42],[139,48],[135,50]],2);p(138,44,1);
 rect(105,37,7,1,1);rect(122,37,7,1,1);line(106,39,111,39,0);line(123,39,128,39,0);p(110,40,3);p(127,40,2);
 line(118,40,116,46,1);line(116,46,120,47,1);p(119,48,2);line(111,54,122,54,1);line(113,55,119,55,2);line(113,59,120,59,2);
 poly([[108,64],[126,62],[129,70],[116,76],[104,70]],2);line(110,67,123,66,1);line(107,70,116,74,3);
 const patterns=[],map=[],attrs=[],seen=new Map();
 const flip=(t,h,v)=>{const o=[];for(let y=0;y<8;y++){let i=(v?7-y:y)*2;for(let k=0;k<2;k++){let b=t[i+k];if(h){let q=0;for(let n=0;n<8;n++)q=(q<<1)|((b>>n)&1);b=q;}o.push(b);}}return o;};
 for(let ty=0;ty<12;ty++)for(let tx=0;tx<20;tx++){
  if(ty===0&&tx<12){map.push(0);attrs.push(0);continue;}
  const tile=[];for(let yy=0;yy<8;yy++){let lo=0,hi=0;for(let xx=0;xx<8;xx++){const v=a[(ty*8+yy)*W+tx*8+xx];lo=lo*2+(v&1);hi=hi*2+(v>>1);}tile.push(lo,hi);}
  const k=tile.join(",");let entry=seen.get(k);if(!entry){let id=patterns.length/16;patterns.push(...tile);for(let y=0;y<2;y++)for(let x=0;x<2;x++){const key=flip(tile,x,y).join(",");if(!seen.has(key))seen.set(key,{id,flags:x*32+y*64});}entry=seen.get(k);}
  map.push(entry.id);attrs.push((tx>=12&&tx<=17&&ty>=2&&ty<=8?14:15)|entry.flags);
 }
 // Reuse the original story frame's rail/star/end tiles verbatim; append
 // to this scene's contiguous upload so the divider has no extra transfer.
 const frameSource=readFileSync(new URL('../src/story_frame.c',import.meta.url),'utf8');
 const frameArray=name=>{
  const match=frameSource.match(new RegExp('\\b'+name+'\\[\\d+u?\\]\\s*=\\s*\\{([^}]+)\\}'));
  if(!match)throw Error('Missing story frame '+name);
  return match[1].match(/0x[0-9a-f]+|\d+/gi).map(Number);
 };
 const frame=frameArray('frame_tiles'),rail=frameArray('frame_rail');
 if(frame.length!==80||rail.length!==20||rail.some(v=>v<242||v>244))throw Error('Unexpected story rail');
 const railFirst=patterns.length/16;patterns.push(...frame.slice(32,80));
 const rows=["AMBASSADOR JAREK","Escort him safely","to Devidia.","Needs one free berth","","A: ACCEPT  B: BACK"];
 for(let y=0;y<6;y++)for(let x=0;x<20;x++){
  if(y===4){map.push(railFirst+rail[x]-242);attrs.push(x===19?40:8);continue;}
  const c=(rows[y][x]||" ").charCodeAt(0),medium=y===0&&c>=65&&c<=90;map.push(medium?200+c-65:c-32);attrs.push(y===0?(medium?9:1):y===5?2:0);}
 if(patterns.length/16>192||map.length!==360)throw Error("Jarek art budget "+patterns.length/16);
 const stride=a=>Array.from({length:18},(_,y)=>[...a.slice(y*20,y*20+20),...Array(12).fill(0)]).flat();
 const fmt=(arr,n)=>Array.from({length:Math.ceil(arr.length/n)},(_,i)=>"    "+arr.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 return {count:patterns.length/16,patterns,map,attrs,header:`/* Original native Jarek scene. Generated by scripts/generate_jarek_offer.mjs.\n * SPDX-License-Identifier: GPL-2.0-or-later */\n#ifndef ST_JAREK_OFFER_TILES_H\n#define ST_JAREK_OFFER_TILES_H\n#define ST_JAREK_OFFER_COUNT ${patterns.length/16}u\n#ifdef ST_JAREK_OFFER_DEFINE\nconst uint8_t jarek_offer_tiles[${patterns.length}u]={\n${fmt(patterns,16)}\n};\nconst uint8_t jarek_offer_map[576u]={\n${fmt(stride(map),32)}\n};\nconst uint8_t jarek_offer_attrs[576u]={\n${fmt(stride(attrs),32)}\n};\n#else\nextern const uint8_t jarek_offer_tiles[${patterns.length}u];\nextern const uint8_t jarek_offer_map[576u];\nextern const uint8_t jarek_offer_attrs[576u];\n#endif\n#endif\n`};
}
writeFileSync(new URL('../src/jarek_offer_tiles.h',import.meta.url),jarekArt().header);
