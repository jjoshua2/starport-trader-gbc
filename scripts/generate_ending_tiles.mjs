// Original native pixel art, GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function generateEndingArt(){
  const W=144,H=48,TW=18,TH=6;
  const patterns=[],seen=new Map(),maps=[];
  function create(kind){
    const a=new Uint8Array(W*H);
    const p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c;};
    const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)};
    function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
    function circle(x,y,r,c){for(let j=-r;j<=r;j++)for(let i=-r;i<=r;i++)if(i*i+j*j<=r*r)p(x+i,y+j,c)}
    function poly(points,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=points.length-1;i<points.length;j=i++){const [xi,yi]=points[i],[xj,yj]=points[j];if(((yi>y)!==(yj>y))&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c)}}
    const star=(x,y,c)=>{p(x,y,c);if(c===3){p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1)}};
    for(const [x,y,c] of [[12,9,2],[25,17,1],[35,6,3],[49,11,1],[65,8,2],[75,36,2],[9,34,1],[29,40,2],[54,37,1],[119,7,3],[132,18,1],[137,36,2],[114,40,2],[86,5,1]])star(x,y,c);
    if(kind===0){
      circle(99,23,19,1);circle(98,21,17,2);circle(95,18,13,3);
      circle(91,16,4,2);circle(92,15,2,1);circle(104,25,5,1);circle(103,24,3,2);circle(98,33,3,1);
      // Tiny lunar settlement and flag at the bright limb.
      rect(80,29,15,2,1);rect(82,26,6,3,1);rect(89,25,4,4,1);rect(94,22,1,8,1);rect(95,22,4,2,3);
      poly([[22,25],[35,19],[52,24],[59,27],[46,29],[34,30],[24,28]],1);
      poly([[28,24],[36,21],[49,24],[53,26],[36,26]],3);
      rect(33,25,8,2,2);line(25,27,47,29,2);line(16,26,23,26,2);line(10,28,21,28,1);star(69,21,3);
    }else if(kind===1){
      // Broken hull and scattered debris.
      poly([[29,29],[47,17],[61,18],[69,24],[62,29],[48,34],[35,34]],1);
      poly([[35,28],[47,20],[58,20],[64,24],[54,26],[42,30]],2);
      line(45,20,59,20,3);line(34,31,48,33,2);
      poly([[79,18],[91,13],[109,18],[114,23],[101,27],[92,25],[82,27],[85,22]],1);
      poly([[86,19],[92,16],[105,19],[109,21],[95,23]],2);
      line(91,16,104,19,3);line(97,26,110,23,2);
      line(64,14,72,22,1);line(73,30,82,37,2);line(72,11,72,17,2);
      line(71,23,76,18,3);line(69,25,79,25,3);line(73,19,73,30,3);
      rect(71,23,4,4,3);p(66,20,2);p(81,32,2);p(62,37,3);
      poly([[52,10],[57,8],[60,11],[54,13]],2);poly([[113,32],[120,30],[124,33],[118,36]],1);line(114,32,120,31,2);
    }else{
      // Habitation station and ship departing the dock.
      rect(82,8,37,3,1);rect(96,5,4,37,2);rect(90,13,16,19,1);
      rect(83,17,31,11,2);rect(85,19,27,7,1);
      for(let x=87;x<111;x+=5)rect(x,21,2,3,3);
      rect(94,10,8,4,3);rect(92,32,12,3,2);rect(88,36,20,3,1);
      line(82,11,119,11,3);line(98,5,98,13,3);
      poly([[20,28],[33,22],[50,22],[59,27],[52,32],[33,33]],1);
      poly([[27,27],[36,24],[48,24],[53,27],[35,29]],2);
      rect(36,24,7,2,3);line(28,30,51,30,3);
      line(60,27,68,27,3);line(63,30,74,30,2);line(68,33,80,33,1);star(73,13,3);
    }
    line(0,0,W-1,0,1);line(0,H-1,W-1,H-1,1);line(0,1,0,H-2,1);line(W-1,1,W-1,H-2,1);
    for(const [x,y,sx,sy] of [[1,1,1,1],[W-2,1,-1,1],[1,H-2,1,-1],[W-2,H-2,-1,-1]]){
      line(x,y,x+5*sx,y,2);line(x,y,x,y+3*sy,2);
    }
    return a;
  }
  for(let k=0;k<3;k++){let a=create(k),map=[];for(let ty=0;ty<TH;ty++)for(let tx=0;tx<TW;tx++){
    const b=[];for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let v=a[(ty*8+y)*W+tx*8+x];lo=(lo<<1)|(v&1);hi=(hi<<1)|(v>>1)}b.push(lo,hi)}
    let key=b.join(',');if(!seen.has(key)){seen.set(key,patterns.length);patterns.push(b)}map.push(seen.get(key))
  }maps.push(map)}
  if(patterns.length>255)throw Error("tile budget "+patterns.length);
  // Scene-group format with interleaved eight-byte blocks: no repeated
  // dictionary tiles and no decoding of invisible scene groups.
  const use=patterns.map(()=>0);
  maps.forEach((map,k)=>map.forEach(i=>use[i]|=1<<k));
  const masks=[...new Set(use)].sort((a,b)=>a-b),packed=[],remap=[];
  let next=0;
  for(const u of masks){
    const group=[];
    let count=0;
    for(let i=0;i<patterns.length;i++)if(use[i]===u){
      remap[i]=next++;count++;
      // Interleave each eight-byte mask with its literals. A register-only
      // decoder can consume one block without saving a second mask.
      for(let off=0;off<16;off+=8){
        const block=patterns[i].slice(off,off+8);
        let mask=0;
        for(let j=0;j<8;j++)if(block[j])mask|=1<<j;
        group.push(mask,...block.filter(x=>x!==0));
      }
    }
    packed.push(u,count,group.length&255,group.length>>8,...group);
  }
  const newMaps=maps.map(map=>map.map(i=>remap[i]));
  const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
  const mapfmt=maps=>maps.map(m=>"{\n"+fmt(m,18)+"\n}").join(",\n");
  return {count:patterns.length, header:`/* Original ending panel art, generated by scripts/generate_ending_tiles.mjs.\n * SPDX-License-Identifier: GPL-2.0-or-later\n */\n#ifndef ST_ENDING_TILES_H\n#define ST_ENDING_TILES_H\n#define ST_ENDING_TILE_COUNT ${patterns.length}u\n#ifdef ST_ENDING_RAW_ART\nstatic const uint8_t ending_patterns[ST_ENDING_TILE_COUNT*16u]={\n${fmt(patterns.flat(),16)}\n};\nstatic const uint8_t ending_maps[3][108]={\n${mapfmt(maps)}\n};\n#else\n#define ST_ENDING_GROUP_COUNT ${masks.length}u\nstatic const uint8_t ending_patterns[${packed.length}u]={\n${fmt(packed,16)}\n};\nstatic const uint8_t ending_maps[3][108]={\n${mapfmt(newMaps)}\n};\n#endif\n#endif\n`};
}
writeFileSync(new URL('../src/ending_tiles.h',import.meta.url),generateEndingArt().header);
