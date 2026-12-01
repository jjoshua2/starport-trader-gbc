// Original compact native dock art; GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function generateDock(){
 const W=40,H=48;
 const groups=[0,1,0,0,1,4,0,3,3,2,3,2,0,0,0,4,2];
 function draw(t,g){
  const a=new Uint8Array(W*H),p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c};
  const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)};
  function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
  function poly(q,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
  function disk(x,y,r,c){for(let j=-r;j<=r;j++)for(let i=-r;i<=r;i++)if(i*i+j*j<=r*r)p(x+i,y+j,c)}
  const hut=(x,y,w)=>{rect(x,y,w,6,1);poly([[x-1,y],[x+(w>>1),y-4],[x+w+1,y]],2);line(x-1,y,x+(w>>1),y-4,3);rect(x+2,y+2,2,2,3)};
  const tower=(x,y,w)=>{rect(x,y,w,16-y,1);line(x,y,x+w-1,y,3);for(let yy=y+3;yy<14;yy+=4)for(let xx=x+2;xx<x+w-1;xx+=3)p(xx,yy,3)};
  // Native framed 40x48 dock view. The 24x16 middle is reserved for
  // the actual catalog hull, not a baked-in generic silhouette.
  for(const [x,y] of [[5,5],[12,2],[19,6],[32,3],[35,6]])p(x,y,2);
  if(t===0){ // primitive rock landing site, rugged horizon and trail
   disk(29,8,5,1);disk(27,6,3,2);
   poly([[1,15],[6,8],[12,5],[18,13],[23,9],[29,14],[38,8],[38,16],[1,16]],1);
   line(6,8,12,5,3);line(12,5,18,13,2);line(23,9,29,14,2);
   poly([[1,34],[8,30],[15,36],[22,33],[31,30],[38,35],[38,46],[1,46]],1);
   for(let x=4;x<36;x+=6){p(x,38,2);line(x,43,x+2,42,3)}
  }else if(t===1){ // cultivated terraces and timber farm outpost
   disk(30,7,5,2);disk(28,5,2,3);
   poly([[1,16],[5,10],[13,9],[20,13],[26,8],[38,12],[38,16]],1);
   hut(4,10,7);hut(16,11,8);line(2,15,37,15,2);
   for(let y=33;y<46;y+=4){line(2,y,38,y,2);for(let x=4;x<38;x+=5)p(x+(y%3),y-1,3)}
  }else if(t===2){ // medieval stone keep and battlements
   disk(29,7,5,1);disk(28,6,3,2);
   for(const [x,y,w] of [[3,5,9],[14,8,7],[27,4,10]]){
    rect(x,y,w,16-y,1);for(let xx=x;xx<x+w;xx+=4)rect(xx,y-2,2,3,2);
    line(x,y,x+w-1,y,3);rect(x+3,y+4,2,4,3);
   }
   for(let y=33;y<46;y+=4){line(1,y,38,y,2);for(let x=4+(y%8);x<38;x+=8)line(x,y,x,y+3,1)}
  }else if(t===3){ // renaissance roofline, central dome and colonnade
   disk(29,7,5,2);disk(28,6,3,3);
   for(const [x,w] of [[3,10],[25,12]]){rect(x,10,w,6,1);poly([[x-1,10],[x+(w>>1),5],[x+w+1,10]],2);line(x-1,10,x+(w>>1),5,3)}
   disk(19,10,6,1);disk(18,8,4,2);p(18,5,3);rect(14,12,12,4,2);
   for(let x=4;x<38;x+=6){rect(x,34,2,8,2);p(x,34,3)}
   line(1,42,38,42,3);line(1,44,38,44,1);
  }else if(t===4){ // early-industrial brick works, gantry and smokestacks
   for(const [x,y,w] of [[3,9,8],[13,11,9],[29,8,8]]){rect(x,y,w,16-y,1);line(x,y,x+w-1,y,2);rect(x+2,y+2,2,2,3)}
   for(const [x,y] of [[6,3],[16,5],[33,2]]){rect(x,y,2,8,2);p(x,y,3)}
   line(4,35,4,45,3);line(35,35,35,45,3);line(4,35,35,35,2);
   for(let x=4;x<35;x+=8)line(x,35,x+4,39,1);
   line(1,44,38,44,2);
  }else if(t===5){ // heavy-industry freight city and loading rails
   for(const [x,y,w] of [[2,4,8],[12,7,10],[24,5,13]])tower(x,y,w);
   line(2,12,37,12,2);line(3,6,16,6,3);line(7,6,7,15,2);line(14,6,14,10,2);
   for(let x=2;x<38;x+=9){rect(x,35,6,6,1);line(x,35,x+5,35,3);line(x+2,37,x+2,40,2)}
   line(1,43,38,43,3);line(1,45,38,45,2);
  }else if(t===6){ // clean post-industrial terraced buildings and air bridges
   for(const [x,y,w] of [[3,7,8],[14,3,10],[27,6,10]]){tower(x,y,w);line(x+1,y+1,x+1,15,2);line(x+3,y-1,x+w-2,y-1,3)}
   line(2,12,37,12,3);line(2,14,37,14,1);
   for(let x=3;x<38;x+=8){rect(x,34,6,3,2);rect(x+1,35,4,1,3)}
   line(2,41,37,41,2);line(4,44,35,44,3);
  }else{ // high-tech illuminated terminal, orbital arc and energy rails
   disk(29,8,6,1);disk(27,6,4,2);
   for(let x=21;x<39;x++){let dx=x-29;p(x,10+Math.floor(dx*dx/20),3)}
   for(const [x,y,w] of [[3,2,7],[12,6,9],[24,4,7],[33,1,5]]){tower(x,y,w);line(x+1,y+2,x+1,15,3);p(x+w-1,y,3)}
   for(let x=3;x<38;x+=7){rect(x,34,5,5,1);line(x,34,x+4,34,3);line(x,38,x+4,38,2)}
   line(1,42,38,42,3);line(1,45,38,45,2);
  }
  // Frame and open visiting-ship berth. Leave the ship's tile block blank;
  // a shared banked renderer uploads the real hull to 91..96.
  line(0,0,39,0,2);line(0,47,39,47,2);line(0,0,0,47,1);line(39,0,39,47,1);
  for(const x of [1,38]){p(x,1,3);p(x,46,3)}
  rect(1,16,6,16,1);rect(33,16,6,16,1);line(6,16,6,31,2);line(33,16,33,31,2);
  p(3,18,3);p(36,18,3);p(3,29,3);p(36,29,3);
  rect(8,16,24,16,0);line(1,32,38,32,2);line(1,33,38,33,1);
  // Integrated government plaque in the right-hand frame column, never a
  // political flag, policing forecast or hidden resource clue.
  rect(33,23,5,5,0);
  if(g===0){line(34,25,36,25,2)}
  else if(g===1){rect(34,24,1,3,3);rect(36,24,1,3,2)}
  else if(g===2){p(35,24,3);line(34,25,36,25,2);p(35,26,3)}
  else if(g===3){line(34,24,36,24,3);line(34,26,36,26,3)}
  else{p(34,24,2);p(35,25,3);p(36,24,2);p(35,26,2)}
  return a;
 }
 function tile(a,tx,ty){let b=[];for(let y=0;y<8;y++){let l=0,h=0;for(let x=0;x<8;x++){let v=a[(ty*8+y)*W+tx*8+x];l=l*2+(v&1);h=h*2+(v>>1)}b.push(l,h)}return b}
 const patterns=[],accents=[],maps=[],geometry=[];
 for(let t=0;t<8;t++){
  const a=draw(t,0),flat=[],map=[];
  for(let y=0;y<6;y++)for(let x=0;x<5;x++){
   if((y===2||y===3)&&x>=1&&x<=3){map.push(91+(y-2)*3+x-1);continue}
   map.push(100+flat.length/16);flat.push(...tile(a,x,y));
  }
  patterns.push(flat);maps.push(map);
  // Plaque lies in tile (4,3); replace only that tile for alternate style.
  const idx=map[3*5+4];
  if(idx<100||idx>=124)throw Error("accent tile");
  for(let g=0;g<5;g++){
   const b=draw(t,g),alt=tile(b,4,3);
   for(let y=0;y<6;y++)for(let x=0;x<5;x++)if(!(y===3&&x===4)&&tile(a,x,y).join()!=tile(b,x,y).join())throw Error("accent escaped plaque");
   accents.push(alt);
  }
  geometry.push(flat.join(","));
 }
 if(new Set(geometry).size!==8||maps.some(m=>m.join()!=maps[0].join()))throw Error("landscape packing");
 const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 const header=`/* Generated by scripts/generate_docked_landscape_tiles.mjs. GPL-2.0-or-later. */\n#ifndef ST_DOCKED_LANDSCAPE_TILES_H\n#define ST_DOCKED_LANDSCAPE_TILES_H\n#define ST_DOCK_LANDSCAPE_TILE 100u\n#define ST_DOCK_LANDSCAPE_COUNT 24u\n#define ST_DOCK_PLAQUE_TILE ${maps[0][19]}u\nstatic const uint8_t dock_scenery[8][384]={\n${patterns.map(a=>"{\n"+fmt(a,16)+"\n}").join(",\n")}\n};\nstatic const uint8_t dock_plaques[40][16]={\n${accents.map(a=>"{"+a.join(",")+"}").join(",\n")}\n};\nstatic const uint8_t dock_map[30]={\n${fmt(maps[0],5)}\n};\n#endif\n`;
 return {header,map:maps[0],groups,bytes:patterns.flat().length+accents.flat().length+30};
}
writeFileSync(new URL('../src/docked_landscape_tiles.h',import.meta.url),generateDock().header);
