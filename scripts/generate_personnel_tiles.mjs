/* Original personnel portrait generator. SPDX-License-Identifier: GPL-2.0-or-later. */
import {writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
function generate(){
  const W=40,H=40, portraits=[],maps=[];
  const pt=(x,y)=>[x,y];
  for(let variant=0;variant<7;variant++){
    let px=Array.from({length:H},()=>Array(W).fill(0));
    function dot(x,y,v){if(x>=0&&y>=0&&x<W&&y<H)px[y][x]=v}
    function rect(x,y,w,h,v){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)dot(i,j,v)}
    function poly(v,...p){for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      let inside=false;for(let i=0,j=p.length-1;i<p.length;j=i++){
        const [a,b]=p[i],[c,d]=p[j];if((b>y+.5)!==(d>y+.5) && x+.5<(c-a)*(y+.5-b)/(d-b)+a)inside=!inside;
      }if(inside)dot(x,y,v)
    }}
    function ellipse(cx,cy,rx,ry,v){for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(((x-cx)/rx)**2+((y-cy)/ry)**2<=1)dot(x,y,v)}
    function line(x0,y0,x1,y1,v){let dx=Math.abs(x1-x0),sx=x0<x1?1:-1,dy=-Math.abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy;while(true){dot(x0,y0,v);if(x0===x1&&y0===y1)break;let e=2*err;if(e>=dy){err+=dy;x0+=sx}if(e<=dx){err+=dx;y0+=sy}}}
    // Shared diagnostic frame: clipped corners, subtle scan-grid and index ticks.
    for(let i=3;i<37;i++){dot(i,1,1);dot(i,38,1);dot(1,i,1);dot(38,i,1)}
    for(let i=0;i<5;i++){dot(3+i,3,2);dot(3,3+i,2);dot(36-i,36,2);dot(36,36-i,2)}
    for(let y=8;y<35;y+=7)for(let x=5;x<36;x+=7)dot(x,y,1);
    if(variant===6){
      // Empty personnel channel, not a fictitious recruit.
      poly(1,pt(8,35),pt(9,30),pt(15,25),pt(15,22),pt(12,17),pt(13,11),pt(17,7),pt(23,7),pt(27,11),pt(28,17),pt(25,22),pt(25,25),pt(31,30),pt(32,35));
      line(12,12,27,27,2);line(27,12,12,27,2);rect(15,34,10,1,2);
    }else{
      // Uniform/bust, shaded shoulders and asymmetric badge; character
      // designs below share light from upper-left, not gameplay statistics.
      poly(1,pt(4,37),pt(5,31),pt(10,28),pt(15,26),pt(25,26),pt(31,29),pt(35,32),pt(36,37));
      poly(2,pt(5,36),pt(7,31),pt(14,28),pt(18,29),pt(15,36));
      poly(2,pt(23,29),pt(27,28),pt(33,32),pt(34,36),pt(25,36));
      line(8,32,13,30,3);line(27,29,31,32,1);line(19,31,19,37,0);
      rect(27,33,4,2,3);dot(31,34,1);
      if(variant===0){
        // Visored flight helmet, raised jaw and communications microphone.
        ellipse(20,16,12,13,1);ellipse(19,14,11,11,2);
        poly(3,pt(10,11),pt(12,7),pt(18,4),pt(23,5),pt(24,7),pt(17,7),pt(13,12));
        rect(8,13,3,9,1);rect(29,13,3,9,1);
        poly(0,pt(11,12),pt(27,12),pt(29,16),pt(27,20),pt(13,20),pt(10,16));
        line(13,14,24,14,2);line(13,15,18,15,3);
        poly(2,pt(13,21),pt(27,21),pt(25,26),pt(20,28),pt(15,25));
        rect(17,23,7,2,1);rect(25,20,4,1,3);line(29,20,28,25,3);
      }else if(variant===1){
        // Off-center swept hair, visible face and high collar.
        poly(1,pt(8,22),pt(8,12),pt(11,6),pt(17,4),pt(23,5),pt(29,8),pt(31,14),pt(29,24),pt(26,28),pt(15,28));
        poly(2,pt(12,14),pt(17,9),pt(24,10),pt(29,14),pt(27,23),pt(24,26),pt(20,28),pt(15,25),pt(12,21));
        poly(3,pt(13,15),pt(18,11),pt(22,12),pt(23,17),pt(20,19),pt(23,22),pt(20,25),pt(16,23),pt(13,19));
        poly(1,pt(8,14),pt(11,6),pt(18,4),pt(26,6),pt(29,11),pt(24,10),pt(20,9),pt(16,13),pt(13,18),pt(11,18));
        line(13,8,18,6,2);line(16,8,21,6,2);
        rect(15,16,3,1,0);rect(23,16,3,1,0);dot(20,20,1);rect(18,23,5,1,1);
        rect(12,19,1,3,3);poly(3,pt(10,29),pt(16,27),pt(20,30),pt(15,32));poly(2,pt(24,27),pt(30,29),pt(25,32),pt(20,30));
      }else if(variant===2){
        // Angular synthetic head, twin optic lenses and segmented neck.
        poly(1,pt(8,12),pt(14,5),pt(25,5),pt(32,12),pt(32,23),pt(24,28),pt(15,28),pt(8,23));
        poly(2,pt(10,12),pt(15,7),pt(24,7),pt(29,11),pt(29,23),pt(24,26),pt(15,26),pt(10,22));
        poly(3,pt(10,12),pt(15,7),pt(23,7),pt(24,9),pt(15,9),pt(13,13),pt(13,23),pt(10,21));
        rect(13,14,6,5,0);rect(22,14,6,5,0);rect(14,15,4,2,3);rect(23,15,4,2,3);rect(19,19,3,4,1);
        rect(15,23,11,2,0);for(let x=16;x<26;x+=3)dot(x,23,3);
        rect(7,15,3,6,2);rect(30,15,3,6,1);rect(16,28,8,3,1);line(16,29,23,29,3);
      }else if(variant===3){
        // Hooded star navigator, layered cloth and a visible cheek/eye.
        poly(1,pt(6,28),pt(8,15),pt(12,7),pt(19,3),pt(27,7),pt(33,16),pt(34,29),pt(25,33),pt(15,33));
        poly(2,pt(7,26),pt(10,13),pt(15,7),pt(19,5),pt(25,8),pt(17,9),pt(12,16),pt(12,26),pt(16,30),pt(11,30));
        poly(3,pt(11,13),pt(15,7),pt(20,5),pt(24,7),pt(19,8),pt(14,14));
        poly(0,pt(14,13),pt(22,10),pt(28,15),pt(28,23),pt(23,29),pt(17,27),pt(13,21));
        poly(2,pt(16,16),pt(22,13),pt(26,16),pt(25,23),pt(22,26),pt(18,23));
        poly(3,pt(16,16),pt(20,14),pt(22,15),pt(20,19),pt(22,22),pt(19,23),pt(17,20));
        rect(17,17,3,1,0);rect(23,17,2,1,0);rect(20,23,3,1,1);line(29,12,31,26,2);
        line(15,31,20,34,3);line(20,34,25,31,2);
      }else if(variant===4){
        // Nonhuman broad crown, pointed ears and distinctive split eyes.
        poly(1,pt(5,12),pt(11,15),pt(12,8),pt(17,5),pt(23,5),pt(28,8),pt(29,15),pt(35,12),pt(33,21),pt(28,23),pt(25,28),pt(15,28),pt(11,23),pt(7,21));
        poly(2,pt(8,15),pt(14,16),pt(14,9),pt(18,7),pt(23,7),pt(27,10),pt(27,16),pt(32,15),pt(31,20),pt(27,20),pt(24,26),pt(20,27),pt(15,24),pt(12,20),pt(9,19));
        poly(3,pt(14,12),pt(18,7),pt(22,7),pt(23,9),pt(19,11),pt(17,16),pt(18,22),pt(16,23),pt(13,19));
        poly(0,pt(12,16),pt(18,17),pt(19,20),pt(14,19));poly(0,pt(21,17),pt(28,16),pt(26,19),pt(21,20));
        dot(16,17,3);dot(24,17,3);line(20,19,19,22,1);rect(18,24,5,1,1);
        line(10,16,11,19,3);line(30,16,29,19,2);
      }else{
        // Reinforced pressure suit, split breathing grille, cheek plating.
        poly(1,pt(8,13),pt(10,7),pt(16,4),pt(25,4),pt(31,9),pt(32,23),pt(27,28),pt(13,28),pt(8,23));
        poly(2,pt(10,12),pt(12,8),pt(17,6),pt(24,6),pt(29,10),pt(30,22),pt(26,26),pt(14,26),pt(10,22));
        poly(3,pt(11,12),pt(13,8),pt(17,6),pt(24,6),pt(25,8),pt(17,8),pt(14,12));
        rect(12,13,16,5,0);rect(13,14,6,2,2);rect(22,14,5,2,2);
        rect(14,15,2,1,3);rect(23,15,2,1,3);
        poly(1,pt(14,19),pt(20,17),pt(26,19),pt(26,24),pt(23,27),pt(17,27),pt(14,24));
        rect(16,20,8,5,0);for(let x=17;x<24;x+=2)rect(x,21,1,3,3);
        rect(8,17,3,7,1);rect(29,17,3,7,1);line(10,22,13,29,2);line(29,22,26,29,2);
      }
    }
    // Convert each 8x8 cell to planar 2bpp; deduplicate only within
    // this portrait so paging uploads at most 25 tiles and no WRAM buffer.
    const tiles=[],map=[],seen=new Map();
    for(let ty=0;ty<5;ty++)for(let tx=0;tx<5;tx++){
      const t=[];for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){const v=px[ty*8+y][tx*8+x];lo=(lo<<1)|(v&1);hi=(hi<<1)|(v>>1);}t.push(lo,hi)}
      const key=t.join(",");if(!seen.has(key)){seen.set(key,tiles.length/16);tiles.push(...t)}map.push(seen.get(key));
    }
    portraits.push(tiles);maps.push(map);
  }
  const fmt=a=>a.map((n,i)=>(i%16===0?"\n    ":"")+"0x"+n.toString(16).padStart(2,"0")+(i<a.length-1?",":"")).join("");
  const out=["/* Generated by scripts/generate_personnel_tiles.mjs; original port art. */","#ifndef ST_PERSONNEL_TILES_H","#define ST_PERSONNEL_TILES_H"];
  for(let i=0;i<7;i++)out.push(`static const uint8_t personnel_${i}[]={${fmt(portraits[i])}\n};`);
  out.push("static const uint8_t *const personnel_patterns[]={"+portraits.map((_,i)=>"personnel_"+i).join(",")+"};");
  out.push("static const uint8_t personnel_counts[]={"+portraits.map(a=>a.length/16+"u").join(",")+"};");
  out.push("static const uint8_t personnel_maps[7][25]={"+maps.map(a=>"{"+a.join(",")+"}").join(",\n")+"};");
  out.push("#endif","");
  return out.join("\n");
}
writeFileSync(fileURLToPath(new URL('../src/personnel_tiles.h',import.meta.url)),generate());
