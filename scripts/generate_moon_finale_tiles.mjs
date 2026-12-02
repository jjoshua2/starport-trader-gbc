// Original native Starport Trader finale. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
import {drawMoon} from './quest_scene_moon.mjs';
function generate(drawMoon){
 const W=160,H=112,background=new Uint8Array(W*H),summary=drawMoon();
 const p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)background[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 // Preserve the original Utopia horizon, gas giant, domes and pad.
 for(let y=0;y<64;y++)for(let x=0;x<W;x++)p(x,y+32,summary[y*W+x]);
 for(let k=0;k<28;k++){let x=(k*67+13)%160,y=(k*19+5)%32;p(x,y,k%5===0?3:1+(k%2));if(k%9===0){p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1);}}
 // The purchase view already contains a parked ship. Replace only
 // that foreground patch with the empty landing terrace.
 rect(8,74,48,13,1);
 poly([[8,74],[21,75],[40,76],[56,74],[56,84],[8,84]],2);
 poly([[8,84],[54,84],[68,92],[0,92]],2);line(8,84,54,84,3);
 line(4,91,66,91,1);line(24,85,18,89,3);line(37,85,43,89,3);
 // A larger foreground path and softly illuminated habitat approach.
 rect(0,96,160,16,1);
 poly([[0,96],[19,99],[43,96],[69,102],[98,96],[126,99],[159,96],[159,111],[0,111]],2);
 poly([[0,107],[20,103],[42,107],[66,104],[88,107],[109,103],[136,107],[159,102],[159,111],[0,111]],0);
 poly([[67,94],[92,94],[123,112],[38,112]],2);
 poly([[73,95],[86,95],[110,112],[51,112]],1);line(67,94,38,111,3);line(92,94,122,111,3);
 for(let y=99;y<112;y+=5)rect(78,y,5,1,3);
 for(const [x,y] of [[8,101],[24,108],[139,101],[149,108]]){poly([[x-5,y],[x-2,y-3],[x+4,y-2],[x+6,y]],1);line(x-2,y-3,x+4,y-2,3);}
 const sprite=new Uint8Array(40*16);
 const sp=(x,y,c)=>{if(x>=0&&x<40&&y>=0&&y<16)sprite[y*40+x]=c;};
 const sPoly=(q,c)=>{for(let y=0;y<16;y++)for(let x=0;x<40;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)sp(x,y,c);}};
 sPoly([[0,10],[9,3],[23,2],[33,7],[39,10],[35,13],[8,13]],1);
 sPoly([[3,10],[11,4],[23,3],[33,8],[36,10],[29,11],[10,11]],2);
 sPoly([[11,4],[22,3],[29,7],[12,7]],3);
 for(let x=6;x<=32;x++)sp(x,10,3);
 for(let x=15;x<24;x++){sp(x,6,1);sp(x,7,1);}for(let x=17;x<21;x++)sp(x,6,3);
 for(const x of [9,28])for(let i=0;i<5;i++){sp(x+i,13,1);sp(x+i,14,2);}
 // Tile dedupe is independent for the cinematic and result. The
 // scene map is packed at native 32-column stride for direct DMA.
 function tile(a,w,tx,ty){const t=[];for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let c=a[(ty*8+y)*w+tx*8+x];lo=lo*2+(c&1);hi=hi*2+(c>>1);}t.push(lo,hi);}return t;}
 function pack(a,rows,footer){
   const patterns=[],map=[],attrs=[],seen=new Map();
   const flip=(t,h,v)=>{const o=[];for(let y=0;y<8;y++){let i=(v?7-y:y)*2;for(let k=0;k<2;k++){let b=t[i+k];if(h){let z=0;for(let n=0;n<8;n++)z=(z<<1)|((b>>n)&1);b=z;}o.push(b);}}return o;};
   for(let y=0;y<rows;y++){
     for(let x=0;x<20;x++){const t=tile(a,160,x,y),key=t.join(",");if(!seen.has(key)){let id=patterns.length/16;patterns.push(...t);for(let v=0;v<2;v++)for(let h=0;h<2;h++){let k=flip(t,h,v).join(",");if(!seen.has(k))seen.set(k,{id,flip:h*32+v*64});}}const e=seen.get(key);map.push(e.id);attrs.push((y<(rows===14?9:5)?14:15)|e.flip);}
     map.push(...Array(12).fill(0));attrs.push(...Array(12).fill(0));
   }
   for(const [s,role] of footer){for(let x=0;x<20;x++){map.push((s[x]||" ").charCodeAt(0)-32);attrs.push(role);}map.push(...Array(12).fill(0));attrs.push(...Array(12).fill(0));}
   if(patterns.length/16>192||patterns.length/16<=64)throw Error("finale tile budget "+patterns.length/16);
   return {patterns,map,attrs};
 }
 const intro=pack(background,14,[["UTOPIA",1],["A new home awaits.",0],["",0],["A/B/START: SKIP",2]]);
 const result=pack(summary,8,[]);
 const sprites=[];for(let y=0;y<2;y++)for(let x=0;x<5;x++)sprites.push(...tile(sprite,40,x,y));
 const arrays={moon_finale_tiles:intro.patterns,moon_finale_map:intro.map,moon_finale_attrs:intro.attrs,moon_summary_tiles:result.patterns,moon_summary_map:result.map,moon_summary_attrs:result.attrs,moon_lander_tiles:sprites};
 const header="/* Generated original native Utopia finale graphics. GPL-2.0-or-later. */\n#ifndef ST_MOON_FINALE_TILES_H\n#define ST_MOON_FINALE_TILES_H\n#define ST_MOON_FINALE_TILES "+intro.patterns.length/16+"u\n#define ST_MOON_SUMMARY_TILES "+result.patterns.length/16+"u\n#ifdef ST_MOON_FINALE_DEFINE\n"+Object.entries(arrays).map(([name,data])=>`const uint8_t ${name}[${data.length}u]={\n${Array.from({length:data.length/16},(_,i)=>"    "+data.slice(i*16,i*16+16).join(",")+",").join("\n")}\n};`).join("\n")+"\n#else\n"+Object.entries(arrays).map(([n,a])=>`extern const uint8_t ${n}[${a.length}u];`).join("\n")+"\n#endif\n#endif\n";
 return {header,counts:[intro.patterns.length/16,result.patterns.length/16],bytes:Object.values(arrays).reduce((n,x)=>n+x.length,0)};
}
writeFileSync(new URL('../src/moon_finale_tiles.h',import.meta.url),generate(drawMoon).header);
