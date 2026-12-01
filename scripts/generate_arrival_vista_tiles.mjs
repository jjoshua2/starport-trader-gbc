// Original authored pixel art, GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function buildTechVistas(){
 const W=160,H=112;
 function scene(tier,accent){
  const a=new Uint8Array(W*H);
  const p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=c};
  const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c)};
  function line(x,y,X,Y,c){let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx}if(d<=dx){e+=dx;y+=sy}}}
  function poly(q,c){for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)p(x,y,c)}}
  let seed=(54231+239*tier)>>>0;
  function rng(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return (seed>>>16)%n}
  for(let i=0;i<72;i++)p(2+rng(156),2+rng(61),1+rng(3));
  for(const [x,y] of [[12,15],[40,32],[66,11],[149,14],[75,43]]){p(x,y,3);p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1)}
  function planet(cx,cy,r){
    for(let y=cy-r;y<=cy+r;y++)for(let x=cx-r;x<=cx+r;x++){
      let dx=x-cx,dy=y-cy,d=dx*dx+dy*dy;
      if(d>r*r)continue;
      let light=-dx-Math.floor(dy/2),c=1+(light>-4)+(light>12);
      if((y+Math.floor(x/9))%13<2&&c>1)c--;
      if(d>=(r-1)*(r-1)&&light>2)c=3;
      if(light<-18&&(x+y)%2===0)c=0;
      p(x,y,c);
    }
  }
  function dock(){
    poly([[0,104],[14,97],[33,97],[42,103],[72,103],[80,106],[159,106],[159,112],[0,112]],1);
    line(0,104,14,97,2);line(14,97,33,97,3);line(33,97,42,103,2);
    rect(15,99,18,4,0);for(let x=16;x<33;x+=5)rect(x,100,2,2,3);
    for(let x=48;x<155;x+=11)rect(x,108,3,1,3);
    line(0,111,159,111,2);
  }
  // Government motifs are built into each tier's entrance, not
  // pasted onto unrelated scenery or represented by real flags.
  function portal(x,y,w,h,form){
    const cx=x+(w>>1);
    rect(x,y,w,h,1);
    if(form===0){
      line(x,y,x+w-1,y,3);line(x,y,x,y+h-1,2);line(x+w-1,y,x+w-1,y+h-1,2);
    }else if(form===1){
      rect(x,y,w,3,2);line(x,y,x+w-1,y,3);
      rect(x,y+3,3,h-3,2);rect(x+w-3,y+3,3,h-3,2);
      for(let yy=y+6;yy<y+h;yy+=5){p(x+1,yy,3);p(x+w-2,yy,3)}
    }else if(form===2){
      rect(x,y,w,2,3);rect(x,y+2,2,h-2,2);rect(x+w-2,y+2,2,h-2,2);
      line(x+3,y+h-2,x+w-4,y+h-2,2);
    }else{
      rect(x,y,w,2,3);line(x,y,x,y+h-1,3);line(x+w-1,y,x+w-1,y+h-1,2);
      rect(x+3,y+3,w-6,h-4,0);
    }
    if(accent===0){
      rect(cx-4,y+5,8,h-6,0);line(cx-4,y+5,cx+3,y+5,2);
      for(let xx=x+4;xx<x+w-4;xx+=4)p(xx,y+3,3);
    }else if(accent===1){
      rect(x+4,y+3,w-8,4,0);
      for(let xx=x+6;xx<x+w-5;xx+=4)rect(xx,y+4,2,2,3);
      rect(x+4,y+9,5,h-10,0);rect(x+w-9,y+9,5,h-10,0);line(cx,y+9,cx,y+h-2,2);
    }else if(accent===2){
      for(const xx of [x+5,x+w-9]){
        rect(xx,y+3,4,8,2);line(xx,y+3,xx+3,y+3,3);
        poly([[xx,y+11],[xx+4,y+11],[xx+2,y+14]],2);
        p(xx+1,y+6,3);p(xx+2,y+7,3);
      }
      rect(cx-3,y+5,6,h-6,0);line(cx-3,y+5,cx+2,y+5,2);
    }else if(accent===3){
      rect(x+4,y+5,4,h-6,2);rect(x+w-8,y+5,4,h-6,2);
      rect(cx-5,y+8,10,h-9,0);line(x+5,y+5,x+5,y+9,3);line(x+w-7,y+5,x+w-7,y+9,3);
      line(cx-5,y+8,cx+4,y+8,2);
    }else{
      rect(x+4,y+4,w-8,7,0);
      line(x+6,y+8,cx-3,y+8,2);line(cx-3,y+8,cx-1,y+5,3);line(cx-1,y+5,cx+2,y+9,3);line(cx+2,y+9,x+w-6,y+7,2);
      rect(cx-3,y+12,6,h-13,0);
    }
  }
  if(tier===0){
    // Frontier outpost and layered valley.
    planet(118,41,28);
    poly([[0,77],[10,70],[24,65],[37,66],[49,76],[63,68],[77,77],[96,67],[116,64],[135,69],[159,72],[159,112],[0,112]],1);
    poly([[0,90],[18,81],[37,80],[53,88],[79,82],[99,78],[117,87],[139,81],[159,86],[159,112],[0,112]],2);
    line(24,65,37,66,3);line(99,78,117,87,3);line(18,81,37,80,3);
    poly([[0,98],[22,94],[50,92],[74,97],[93,93],[115,93],[159,99],[159,112],[0,112]],1);
    for(const [x,y,w] of [[4,82,20],[28,86,16],[52,79,22]]){
      rect(x,y,w,96-y,1);poly([[x-2,y],[x+(w>>1),y-7],[x+w+2,y]],2);
      line(x-2,y,x+(w>>1),y-7,3);rect(x+4,y+4,3,3,3);rect(x+w-7,y+6,4,96-y-6,0);
    }
    rect(94,76,48,26,2);poly([[90,76],[104,66],[132,66],[146,76]],1);
    line(90,76,104,66,3);line(104,66,132,66,3);line(94,77,141,77,3);
    portal(105,80,25,19,0);
    rect(97,81,5,4,0);rect(133,81,5,4,0);p(98,82,3);p(134,82,3);
    line(18,96,18,84,2);p(18,83,3);
  }else if(tier===1){
    // Masonry trade town, towers and courtyard.
    planet(120,37,26);
    poly([[0,74],[18,61],[36,69],[58,62],[76,72],[100,66],[126,70],[159,61],[159,112],[0,112]],1);
    for(const [x,y,w] of [[5,61,18],[32,72,23],[61,57,18],[139,62,17]]){
      rect(x,y,w,100-y,1);rect(x+1,y+1,w-2,3,2);line(x,y,x+w-1,y,3);
      for(let xx=x;xx<x+w;xx+=6)rect(xx,y-3,3,3,2);
      for(let yy=y+8;yy<95;yy+=11){rect(x+5,yy,3,5,0);p(x+5,yy,3);line(x+2,yy+7,x+w-3,yy+7,2)}
    }
    rect(87,66,49,36,2);rect(84,63,55,5,1);line(84,63,138,63,3);
    for(let x=86;x<138;x+=7)rect(x,60,4,4,2);
    for(let y=72;y<102;y+=7)line(89,y,134,y,1);
    portal(98,77,27,24,1);
    rect(90,70,7,7,0);rect(126,70,7,7,0);line(90,70,96,70,3);line(126,70,132,70,3);
    poly([[0,103],[45,94],[77,95],[87,101],[159,104],[159,112],[0,112]],1);
    line(0,103,45,94,2);line(45,94,77,95,3);
  }else if(tier===2){
    // Industrial freight port, stacks and gantry.
    planet(120,33,26);
    for(let i=0;i<8;i++){
      const x=i*19+2,y=54+rng(18),w=12+rng(6);
      rect(x,y,w,101-y,1);line(x,y,x+w-1,y,2);
      for(let yy=y+4;yy<94;yy+=6)for(let xx=x+2;xx<x+w-1;xx+=5)if(rng(3))rect(xx,yy,2,2,3);
    }
    for(const [x,h] of [[11,27],[32,38],[74,20]]){rect(x,73-h,5,h,1);rect(x-1,73-h,7,3,2);line(x,73-h,x+4,73-h,3)}
    line(45,85,45,51,2);line(48,85,48,51,1);rect(42,48,43,4,2);line(42,48,84,48,3);
    line(45,52,58,63,1);line(58,52,72,63,1);line(79,52,79,67,3);
    rect(86,70,58,32,2);poly([[82,70],[91,61],[139,61],[148,70]],1);
    line(82,70,91,61,3);line(91,61,139,61,3);line(86,72,143,72,3);
    for(let x=89;x<143;x+=9)line(x,73,x,100,1);
    portal(101,78,28,23,2);
    for(let x=89;x<=135;x+=8)rect(x,74,4,2,3);
  }else{
    // Advanced orbital terminal, suspended decks, illuminated towers.
    planet(119,33,29);
    for(let x=73;x<157;x++){
      let dx=x-115,dy=Math.floor((dx*dx)/160)-10,y=46+dy;
      p(x,y,2);if(x%3===0)p(x,y-1,3);
    }
    for(const [x,y,w] of [[4,56,14],[24,44,16],[44,62,20],[67,48,13],[141,51,14]]){
      poly([[x,96],[x,y+7],[x+4,y],[x+w-5,y],[x+w,y+8],[x+w,96]],1);
      line(x+4,y,x+w-5,y,3);line(x+1,y+9,x+1,93,2);
      for(let yy=y+11;yy<94;yy+=5){line(x+4,yy,x+w-4,yy,2);p(x+w-4,yy,3)}
    }
    rect(83,73,61,29,2);poly([[80,73],[94,58],[132,58],[148,73]],1);
    line(80,73,94,58,3);line(94,58,132,58,3);line(132,58,148,73,2);
    rect(96,61,34,8,0);for(let x=100;x<129;x+=5)line(x,62,x,67,3);
    rect(86,74,55,3,3);portal(101,80,27,20,3);
    rect(88,81,9,14,1);rect(132,81,8,14,1);
    for(let y=83;y<94;y+=4){line(89,y,95,y,3);line(133,y,138,y,3)}
    line(10,92,79,92,2);line(10,95,79,95,1);
  }
  dock();
  for(const [x,y,sx,sy] of [[3,4,1,1],[156,4,-1,1],[3,102,1,-1],[156,102,-1,-1]]){
    line(x,y,x+12*sx,y,2);line(x,y,x,y+9*sy,2);
  }
  return a;
 }
 const tiers=[];
 for(let tier=0;tier<4;tier++){
  let originals=[],attrs=[];
  for(let accent=0;accent<5;accent++){
   const a=scene(tier,accent),cells=[];
   for(let ty=0;ty<14;ty++)for(let tx=0;tx<20;tx++){
    let b=[];
    for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let v=a[(ty*8+y)*W+tx*8+x];lo=2*lo+(v&1);hi=2*hi+(v>>1)}b.push(lo,hi)}
    cells.push(b.join(","));
    if(accent===0){const x=tx*8,y=ty*8;attrs.push(8+(y>=104?5:y>=72?4:(x>=80&&y>=8&&y<64)?3:y>=56?4:1))}
   }
   originals.push(cells);
  }
  const unique=originals.map(c=>new Set(c));
  const common=[...unique[0]].filter(k=>unique.every(s=>s.has(k)));
  const commonIndex=new Map(common.map((k,i)=>[k,i]));
  const extra=[],maps=[];
  for(let a=0;a<5;a++){
   const keys=[...unique[a]].filter(k=>!commonIndex.has(k));
   const lookup=new Map(keys.map((k,i)=>[k,common.length+i]));
   const map=originals[a].map(k=>commonIndex.get(k)??lookup.get(k));
   if(common.length+keys.length>=224)throw Error(`Tier ${tier}/${a} exceeds BG tile range: ${common.length+keys.length}`);
   if(map.some((i,j)=>(i<common.length?common[i]:keys[i-common.length])!==originals[a][j]))throw Error("reconstruction");
   extra.push(keys.flatMap(k=>k.split(",").map(Number)));maps.push(map);
  }
  if(new Set(originals.map(x=>x.join("|"))).size!==5)throw Error("government variations collapsed");
  tiers.push({common:common.flatMap(k=>k.split(",").map(Number)),count:common.length,extra,maps,attrs});
 }
 const fmt=(a,n)=>Array.from({length:Math.ceil(a.length/n)},(_,i)=>"    "+a.slice(i*n,(i+1)*n).join(",")+",").join("\n");
 const arr=(n,a)=>`static const uint8_t ${n}[${a.length||1}u]={\n${fmt(a.length?a:[0],16)}\n};`;
 const headers=tiers.map((s,k)=>`/* Original tech-dependent arrival art. Generated by scripts/generate_arrival_vista_tiles.mjs.\n * SPDX-License-Identifier: GPL-2.0-or-later */\n#ifndef ST_ARRIVAL_VISTA_${k}_TILES_H\n#define ST_ARRIVAL_VISTA_${k}_TILES_H\n#define VISTA_COMMON_COUNT ${s.count}u\n${arr("vista_common",s.common)}\n${s.extra.map((v,a)=>arr("vista_extra_"+a,v)).join("\n")}\nstatic const uint8_t *const vista_extras[5]={vista_extra_0,vista_extra_1,vista_extra_2,vista_extra_3,vista_extra_4};\nstatic const uint8_t vista_extra_counts[5]={${s.extra.map(v=>v.length/16).join(",")}};\nstatic const uint8_t vista_maps[5][280]={\n${s.maps.map(m=>"{\n"+fmt(m,20)+"\n}").join(",\n")}\n};\n${arr("vista_attrs",s.attrs)}\n#endif\n`);
 return {headers,counts:tiers.map(s=>s.extra.map(v=>s.count+v.length/16)),bytes:tiers.map(s=>s.common.length+s.extra.reduce((n,v)=>n+v.length,0)+1680)};
}
const art=buildTechVistas();
art.headers.forEach((header,k)=>writeFileSync(new URL('../src/arrival_vista_'+k+'_tiles.h',import.meta.url),header));
