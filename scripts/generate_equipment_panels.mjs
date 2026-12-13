// Original native 32x32 four-index equipment portraits. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
function buildPanels(){
 const names=["Pulse laser","Beam laser","Military laser","Morgan's laser","Energy shield","Reflective shield","Lightning shield","5 extra cargo bays","Auto-repair system","Navigating system","Targeting system","Cloaking device","Fuel compactor","Empty slot","Unavailable slot","Smuggler's hold"];
 const panels=names.map((name,i)=>{
  const a=Array.from({length:32},()=>Array(32).fill(0));
  function rect(x,y,w,h,c){for(let yy=y;yy<y+h;yy++)for(let xx=x;xx<x+w;xx++)if(xx>=0&&xx<32&&yy>=0&&yy<32)a[yy][xx]=c}
  function line(x,y,x2,y2,c){let dx=Math.abs(x2-x),sx=x<x2?1:-1,dy=-Math.abs(y2-y),sy=y<y2?1:-1,e=dx+dy;while(true){rect(x,y,1,1,c);if(x===x2&&y===y2)break;let e2=2*e;if(e2>=dy){e+=dy;x+=sx}if(e2<=dx){e+=dx;y+=sy}}}
  function poly(points,c){for(let y=0;y<32;y++)for(let x=0;x<32;x++){let inside=false;for(let k=0,j=points.length-1;k<points.length;j=k++){const [u,v]=points[k],[w,z]=points[j];if((v>y+.5)!=(z>y+.5)&&x+.5<(w-u)*(y+.5-v)/(z-v)+u)inside=!inside}if(inside)rect(x,y,1,1,c)}}
  function box(x,y,w,h){rect(x,y,w,h,1);rect(x+1,y+1,w-2,h-2,2);rect(x+1,y+1,w-2,1,3);rect(x+1,y+2,1,h-3,3);rect(x+2,y+h-2,w-3,1,1)}
  function ring(cx,cy,r,c){for(let y=Math.ceil(cy-r);y<=Math.floor(cy+r);y++)for(let x=Math.ceil(cx-r);x<=Math.floor(cx+r);x++){let d=(x-cx)**2+(y-cy)**2;if(d<=r*r&&d>=(r-1.5)**2)rect(x,y,1,1,c)}}
  // Thin recessed frame, with chamfered corner marks. Four indices only.
  rect(1,0,30,1,1);rect(1,31,30,1,1);rect(0,1,1,30,1);rect(31,1,1,30,1);
  for(const x of [1,28])for(const bottom of [false,true]){
    rect(x,bottom?30:1,3,1,2);
    rect(x+(x===1?0:2),bottom?28:1,1,3,2);
  }
  if(i<4){
    // Distinct silhouettes: single pulse tube, long beam rails, twin
    // military emitters, and rare ringed Morgan reactor.
    if(i===0){box(4,11,13,11);box(16,13,12,6);box(8,20,5,6);rect(20,14,7,1,3);rect(6,14,4,4,0);rect(7,15,2,2,3)}
    if(i===1){box(3,12,11,10);box(12,10,16,4);box(12,20,16,4);rect(14,15,15,4,2);rect(16,16,12,1,3);box(6,22,5,4);rect(5,14,4,3,0)}
    if(i===2){box(4,8,12,16);box(15,7,13,6);box(15,19,13,6);rect(16,15,10,2,3);rect(7,11,5,9,0);rect(8,12,3,3,3);box(6,24,7,3)}
    if(i===3){box(3,13,10,9);box(21,13,8,8);ring(16,16,10,2);ring(16,16,7,3);rect(14,13,4,7,3);rect(13,15,6,3,3);rect(4,15,4,3,3)}
  } else if(i<7){
    const shield=[[6,5],[26,5],[28,10],[25,23],[16,29],[7,23],[4,10]];
    poly(shield,2);poly([[7,7],[25,7],[26,11],[23,21],[16,26],[9,21],[6,11]],1);
    line(6,6,25,6,3);line(5,8,8,21,3);line(8,21,15,27,3);
    if(i===4){ring(15.5,14.5,6.5,3);rect(14,13,4,4,2);rect(15,12,2,6,3)}
    if(i===5){poly([[7,12],[21,7],[25,11],[10,19]],3);poly([[11,21],[25,14],[24,19],[16,25]],2);line(10,20,24,12,3)}
    if(i===6){poly([[17,7],[10,17],[15,17],[12,25],[23,13],[17,13],[20,7]],3);rect(5,4,3,1,3);rect(25,26,2,1,3)}
  } else if(i===7){box(4,13,13,13);box(16,13,12,13);box(9,5,14,11);rect(12,8,8,2,0);rect(15,6,2,6,3);rect(8,17,4,4,1);rect(20,17,4,4,1)}
  else if(i===8){box(4,5,24,23);rect(7,8,18,16,0);poly([[13,10],[17,10],[17,13],[22,13],[22,17],[17,17],[17,22],[13,22],[13,17],[9,17],[9,13],[13,13]],3);rect(7,26,18,1,2)}
  else if(i===9){box(3,5,26,23);rect(6,8,20,16,0);ring(15.5,15.5,7.5,2);poly([[16,9],[22,21],[16,17],[10,21]],3);rect(8,25,3,1,3);rect(21,25,3,1,3)}
  else if(i===10){box(3,5,26,23);rect(6,8,20,16,0);ring(15.5,15.5,7.5,3);rect(15,8,2,5,2);rect(15,19,2,5,2);rect(8,15,5,2,2);rect(19,15,5,2,2);rect(15,15,2,2,3)}
  else if(i===11){poly([[16,3],[27,9],[29,17],[22,27],[10,27],[3,17],[5,9]],2);poly([[16,7],[24,11],[25,17],[20,23],[12,23],[7,17],[8,11]],0);for(let k=0;k<3;k++){line(8,10+k*4,22,7+k*4,1);line(9,11+k*4,23,8+k*4,2)}rect(15,15,2,2,3)}
  else if(i===12){box(5,6,10,22);box(17,6,10,22);rect(8,4,4,3,3);rect(20,4,4,3,3);rect(9,9,2,15,3);rect(20,9,2,15,3);rect(14,14,4,4,2);rect(12,16,8,1,3)}
  else if(i===15){
    // Lifted false floor over two recessed cargo bins.
    box(4,12,24,15);rect(6,14,20,10,0);
    for(const x of [7,17]){box(x,15,8,8);rect(x+3,16,2,6,1);rect(x+2,18,4,2,3)}
    poly([[4,12],[9,5],[28,5],[24,12]],2);
    line(4,12,9,5,3);line(9,5,27,5,3);line(5,12,24,12,1);
    line(13,8,20,8,0);line(13,9,19,9,3);
  }
  else {box(7,7,18,18);rect(9,9,14,14,0);if(i===13){rect(12,15,8,2,2);rect(15,12,2,8,2)}else {line(11,11,20,20,2);line(20,11,11,20,2)}}
  return a
 });
 // The shared panel frame must mirror on both axes. Verify the
 // complete four corners, and the centered targeting reticle.
 for(const p of panels)for(let y=0;y<4;y++)for(let x=0;x<4;x++)
  if(p[y][x]!==p[31-y][x]||p[y][x]!==p[y][31-x]||p[y][x]!==p[31-y][31-x])
   throw Error("Asymmetric panel corners");
 const target=panels[10];
 for(let y=8;y<24;y++)for(let x=6;x<26;x++)
  if(target[y][x]!==target[y][31-x]||target[y][x]!==target[31-y][x])
   throw Error("Asymmetric targeting reticle");
 const core=panels[4];
 for(let y=11;y<19;y++)for(let x=12;x<20;x++)
  if(core[y][x]!==core[y][31-x])throw Error("Off-center shield core");
 const encode=a=>{const out=[];for(let ty=0;ty<4;ty++)for(let tx=0;tx<4;tx++)for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){const v=a[ty*8+y][tx*8+x];lo=lo*2+(v&1);hi=hi*2+(v>>1)}out.push(lo,hi)}return out};
 const data=panels.map(encode);
 if(data.some(x=>x.length!==256)||new Set(data.map(x=>x.join(","))).size!==names.length)throw Error("equipment art collision or size");
 const header="/* Generated by scripts/generate_equipment_panels.mjs; GPL-2.0-or-later. */\n#ifndef ST_EQUIPMENT_PANEL_TILES_H\n#define ST_EQUIPMENT_PANEL_TILES_H\nstatic const uint8_t equipment_panel_tiles[][256]={\n"+data.map((p,i)=>(i===15?"#ifdef ST_ACHIEVEMENT_REVIEW\n":"")+"    { /* "+names[i]+" */\n"+Array.from({length:16},(_,j)=>"        "+p.slice(j*16,j*16+16).join(",")+",").join("\n")+"\n    },"+(i===15?"\n#endif":"")).join("\n")+"\n};\n#endif\n";
 return {names,panels,header};
}
const {header}=buildPanels();
writeFileSync(new URL('../src/equipment_panel_tiles.h',import.meta.url),header);
