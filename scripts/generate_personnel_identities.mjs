/* Native named-personnel identity overlays. SPDX-License-Identifier: GPL-2.0-or-later. */
import {readFileSync,writeFileSync} from 'node:fs';
function buildIdentityHeader(base){
  const baseTiles=Array.from({length:6},(_,i)=>{
    const m=base.match(new RegExp("personnel_"+i+"\\[\\]=\\{([\\s\\S]*?)\\};"));
    if(!m)throw Error("missing portrait "+i);
    const b=m[1].match(/0x[0-9a-f]+/gi).map(x=>parseInt(x,16));
    if(b.length!==400)throw Error("base portrait must have 25 unshared tiles");
    return b;
  });
  // The original six full maps are identity maps. Check, rather than
  // accidentally modifying a different cell if the base generator changes.
  const maps=base.match(/personnel_maps\[7\]\[25\]=\{([\s\S]*?)\};/)[1].match(/\{[^}]+\}/g);
  for(let i=0;i<6;i++)if(maps[i].slice(1,-1).split(",").some((x,j)=>Number(x)!==j))throw Error("base map changed");
  const portraits=[],patches=[],newMaps=[],seen=new Set();
  for(let id=0;id<30;id++){
    const type=id%6, variant=Math.floor(id/6), old=baseTiles[type];
    const px=Array.from({length:40},(_,y)=>Array.from({length:40},(_,x)=>{
      const k=(Math.floor(y/8)*5+Math.floor(x/8))*16+2*(y%8),shift=7-x%8;
      return ((old[k]>>shift)&1)|(((old[k+1]>>shift)&1)<<1);
    }));
    const dot=(x,y,v)=>{if(x>=4&&x<=35&&y>=4&&y<=36)px[y][x]=v};
    const rect=(x,y,w,h,v)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)dot(i,j,v)};
    const line=(x,y,X,Y,v)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;while(true){dot(x,y,v);if(x===X&&y===Y)break;let e2=2*e;if(e2>=dy){e+=dy;x+=sx}if(e2<=dx){e+=dx;y+=sy}}};
    // Individual fittings/facial silhouettes, not skill, origin, rarity
    // or any other gameplay signal. Each group gets a different motif.
    if(type===0){
      if(variant===1){line(19,5,23,11,3);line(20,5,24,11,3);rect(13,15,13,2,2);rect(24,15,2,2,3);}
      if(variant===2){rect(8,13,4,8,2);line(9,12,9,5,3);rect(8,4,3,2,3);rect(12,14,16,3,0);rect(13,14,13,1,3);}
      if(variant===3){rect(11,13,17,7,0);rect(12,14,6,4,2);rect(22,14,5,4,2);rect(13,14,3,1,3);rect(23,14,3,1,3);rect(19,13,2,7,3);}
      if(variant===4){rect(15,21,10,6,1);for(let x=16;x<25;x+=2)rect(x,22,1,4,3);rect(7,14,4,8,2);rect(29,14,4,8,2);}
    }else if(type===1){
      if(variant===1){rect(12,14,8,5,1);rect(22,14,7,5,1);rect(13,15,6,2,2);rect(23,15,5,2,2);rect(20,16,2,1,3);line(12,15,10,13,3);}
      if(variant===2){rect(11,7,17,5,1);rect(13,6,13,2,2);line(10,12,30,12,3);rect(22,8,4,2,3);}
      if(variant===3){line(12,19,15,25,1);line(27,19,24,25,1);rect(16,23,9,4,1);rect(18,23,5,1,2);line(18,26,23,26,2);}
      if(variant===4){line(9,11,12,7,3);line(12,7,22,6,3);rect(8,13,4,8,2);line(10,20,15,23,3);rect(15,22,3,2,3);rect(23,14,5,4,1);rect(24,15,3,2,3);}
    }else if(type===2){
      if(variant===1){rect(12,13,17,7,0);rect(16,14,9,5,2);rect(19,15,3,3,3);rect(12,16,2,1,3);rect(27,16,2,1,3);}
      if(variant===2){rect(17,4,7,6,1);rect(19,4,3,4,3);line(15,11,26,11,3);rect(14,15,4,2,2);rect(23,15,4,2,2);}
      if(variant===3){rect(8,12,5,12,1);for(let y=13;y<23;y+=2)rect(9,y,3,1,3);rect(25,20,5,5,1);for(let y=20;y<25;y+=2)rect(26,y,3,1,2);}
      if(variant===4){rect(12,13,8,7,1);rect(13,14,6,5,0);rect(15,15,2,3,3);rect(22,13,7,6,0);rect(23,15,5,2,3);line(23,20,26,24,2);}
    }else if(type===3){
      if(variant===1){rect(15,19,12,5,1);line(15,19,26,19,2);line(17,21,25,21,2);rect(18,24,7,2,1);}
      if(variant===2){line(10,13,18,5,3);line(12,14,20,6,2);line(29,12,32,25,3);rect(19,8,4,2,3);}
      if(variant===3){rect(15,15,12,5,0);rect(16,16,4,3,2);rect(22,16,4,3,2);rect(17,16,2,1,3);rect(23,16,2,1,3);rect(20,17,2,1,3);}
      if(variant===4){line(12,25,18,31,3);line(28,25,22,31,3);rect(18,29,5,4,1);rect(19,30,3,2,3);rect(20,10,2,3,3);}
    }else if(type===4){
      if(variant===1){line(15,8,12,4,2);line(24,8,28,4,2);rect(11,4,2,2,3);rect(28,4,2,2,3);rect(18,9,4,2,3);}
      if(variant===2){line(6,14,12,20,3);line(7,17,12,22,1);line(33,14,28,20,3);line(32,17,28,22,1);rect(17,12,6,1,3);}
      if(variant===3){rect(12,15,8,5,1);rect(21,15,8,5,1);rect(13,16,6,2,3);rect(22,16,6,2,3);rect(20,16,1,2,2);}
      if(variant===4){line(14,23,18,27,1);line(26,23,22,27,1);rect(16,24,9,3,2);rect(17,25,7,1,0);rect(19,10,2,5,1);dot(20,12,3);}
    }else{
      if(variant===1){rect(12,13,17,6,0);rect(13,14,15,2,2);rect(15,14,7,1,3);rect(17,17,5,1,3);}
      if(variant===2){rect(17,4,6,7,1);rect(18,4,4,5,2);rect(19,4,2,4,3);line(11,12,29,12,3);}
      if(variant===3){rect(15,19,11,7,1);rect(16,20,9,5,0);for(let x=17;x<25;x+=2)rect(x,21,1,3,3);rect(12,21,3,3,2);rect(26,21,3,3,2);}
      if(variant===4){rect(7,16,5,9,2);rect(28,16,5,9,2);line(9,24,14,31,3);line(30,24,25,31,3);rect(14,14,4,3,3);rect(23,14,4,3,3);}
    }
    const flat=px.map(row=>row.join("")).join("");
    if(seen.has(flat))throw Error("duplicate identity "+id);
    seen.add(flat);portraits.push(flat);
    const patch=[],map=[];
    for(let ty=0;ty<5;ty++)for(let tx=0;tx<5;tx++){
      const t=[];for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){const v=px[8*ty+y][8*tx+x];lo=(lo<<1)|(v&1);hi=(hi<<1)|(v>>1);}t.push(lo,hi);}
      const k=ty*5+tx;
      if(t.every((v,j)=>v===old[16*k+j]))map.push(k);
      else {map.push(28+patch.length/16);patch.push(...t)}
    }
    if(patch.length>25*16||variant&&!patch.length)throw Error("invalid patch");
    patches.push(patch);newMaps.push(map);
  }
  const fmt=a=>a.map((n,i)=>(i%16===0?"\n    ":"")+"0x"+n.toString(16).padStart(2,"0")+(i<a.length-1?",":"")).join("");
  const out=["/* Generated by scripts/generate_personnel_identities.mjs; original identity art. */","#ifndef ST_PERSONNEL_IDENTITIES_H","#define ST_PERSONNEL_IDENTITIES_H"];
  for(let i=0;i<30;i++)if(patches[i].length)out.push(`static const uint8_t identity_${i}[]={${fmt(patches[i])}\n};`);
  out.push("static const uint8_t *const personnel_identity_patterns[30]={"+patches.map((a,i)=>a.length?"identity_"+i:"0").join(",")+"};");
  out.push("static const uint8_t personnel_identity_counts[30]={"+patches.map(a=>a.length/16+"u").join(",")+"};");
  out.push("static const uint8_t personnel_identity_maps[30][25]={"+newMaps.map(a=>"{"+a.join(",")+"}").join(",\n")+"};","#endif","");
  return {header:out.join("\n"),count:seen.size,bytes:patches.reduce((n,p)=>n+p.length,0),max:Math.max(...patches.map(p=>p.length/16))};
}
const result=buildIdentityHeader(readFileSync(new URL('../src/personnel_tiles.h',import.meta.url),'utf8'));
writeFileSync(new URL('../src/personnel_identities.h',import.meta.url),result.header);
console.log('PASS: '+result.count+' unique personnel motifs, '+result.bytes+' patch bytes, max '+result.max+' tiles');
