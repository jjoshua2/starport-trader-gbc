// Original Starport Trader title showpiece. GPL-2.0-or-later.
import {writeFileSync} from "node:fs";
const W=160,H=96, pixels=new Uint8Array(W*H), attrs=new Uint8Array(240).fill(1);
const p=(x,y,c)=>{if(x>=0&&x<W&&y>=0&&y<H)pixels[y*W+x]=c;};
function rect(x,y,w,h,c){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);}
function line(x,y,X,Y,c){let dx=Math.abs(X-x),dy=-Math.abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,e=dx+dy;while(true){p(x,y,c);if(x===X&&y===Y)break;let q=e*2;if(q>=dy){e+=dy;x+=sx;}if(q<=dx){e+=dx;y+=sy;}}}
function poly(points,c){for(let y=Math.min(...points.map(x=>x[1]));y<=Math.max(...points.map(x=>x[1]));y++){let xs=[];for(let k=0;k<points.length;k++){let [a,b]=points[k],[d,e]=points[(k+1)%points.length];if(b===e)continue;if(y>=Math.min(b,e)&&y<Math.max(b,e))xs.push(a+(y-b)*(d-a)/(e-b));}xs.sort((a,b)=>a-b);for(let k=0;k+1<xs.length;k+=2)for(let x=Math.ceil(xs[k]);x<=Math.floor(xs[k+1]);x++)p(x,y,c);}for(let k=0;k<points.length;k++)line(...points[k],...points[(k+1)%points.length],c);}
function ramp(x,y,w,h,a){for(let j=y/8;j<(y+h)/8;j++)for(let i=x/8;i<(x+w)/8;i++)attrs[j*20+i]=a;}
let seed=0x52414445;
function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed;}
for(let n=0;n<110;n++){let x=rnd()%160,y=(rnd()>>>8)%96;p(x,y,1+(rnd()>>>28)%3);}
for(const [x,y] of [[7,11],[151,21],[13,48],[82,56],[153,42],[62,43],[8,68]]){line(x-2,y,x+2,y,1);line(x,y-2,x,y+2,2);p(x,y,3);}
// The great planet rises behind the station, clipped by the bottom of the mural.
// Its 4-color map includes a narrow lit limb, gently broken bands and a dithered night side.
ramp(88,40,72,56,3);
for(let y=40;y<H;y++)for(let x=88;x<W;x++){
 const dx=x-131,dy=y-84,d=dx*dx+dy*dy;if(d>43*43)continue;
 const light=-dx*2-dy*3,cloud=(y+Math.floor(dx/5)+Math.floor((dx*dx)/154)+Math.floor((x%13)/5))%12;
 let c=light>44?2:light>2?1:0;
 if(light>72&&cloud<3)c=3;else if(light>25&&cloud<5)c=Math.max(c,2);
 if(light>=-13&&light<=18&&((x+y)&1))c=Math.min(2,c+1);
 if(d>=41*41&&light>13)c=3;else if(d>=40*40&&light>0)c=Math.max(c,2);
 p(x,y,c);
}
// A thin foreground ring crosses the planet, while its back arc disappears behind the limb.
for(let x=88;x<160;x++){const y=75+Math.round((x-119)*0.16+Math.pow((x-119)/29,2)*2);p(x,y,2);if(x%5!==0)p(x,y+1,3);}
line(90,79,158,91,1);
// Orbital city on the left. Multiple terraces, a cantilevered docking arm,
// antennae, illuminated bays, and inset windows form one coherent silhouette.
ramp(0,64,88,32,5);ramp(0,56,24,8,5);ramp(72,56,16,8,5);
poly([[0,86],[12,78],[26,78],[36,72],[52,72],[62,80],[78,80],[87,86],[87,95],[0,95]],1);
poly([[0,87],[15,81],[31,81],[38,75],[51,75],[58,81],[75,83],[87,87],[87,90],[0,90]],2);
line(0,87,15,81,3);line(15,81,31,81,3);line(31,81,38,75,3);line(38,75,51,75,3);line(51,75,58,81,3);line(58,81,75,83,3);
rect(0,91,88,5,1);line(0,91,87,91,3);
for(let x=5;x<86;x+=9){rect(x,87,4,2,0);p(x+1,88,3);p(x+2,88,2);}
for(let x=8;x<82;x+=16){rect(x,93,8,2,0);p(x+3,93,2);}
poly([[8,76],[8,64],[13,60],[17,60],[22,65],[22,77]],1);
line(8,64,13,60,3);line(13,60,17,60,3);line(17,60,22,65,2);
rect(11,66,8,6,0);rect(12,67,2,3,3);rect(15,67,3,3,2);
line(14,60,14,56,2);p(14,56,3);line(21,66,24,66,2);
poly([[65,80],[65,69],[71,66],[80,66],[84,70],[84,83]],1);
line(65,69,71,66,3);line(71,66,80,66,3);line(80,66,84,70,2);
rect(69,71,11,6,0);for(let x=70;x<80;x+=3){rect(x,72,2,2,3);}
line(74,66,74,59,2);p(74,58,3);line(80,66,80,61,1);
rect(36,78,16,7,0);line(36,79,51,79,3);line(39,80,39,84,2);line(48,80,48,84,2);
line(1,95,87,95,2);line(88,95,159,95,1);
// Logo: purpose-cut 7x7 capitals; broad metallic letters rather than a
// boxed title plaque. Letter shades, shadow and line ornaments share gold ramp.
const glyphs={
 S:["0111110","1100001","1100000","0111110","0000011","1000011","0111110"],
 T:["1111111","0011100","0011100","0011100","0011100","0011100","0011100"],
 A:["0011100","0110110","1100011","1100011","1111111","1100011","1100011"],
 R:["1111110","1100011","1100011","1111110","1101100","1100110","1100011"],
 P:["1111110","1100011","1100011","1111110","1100000","1100000","1100000"],
 O:["0111110","1100011","1100011","1100011","1100011","1100011","0111110"],
 D:["1111100","1100110","1100011","1100011","1100011","1100110","1111100"],
 E:["1111111","1100000","1100000","1111110","1100000","1100000","1111111"]
};
ramp(0,0,160,40,2);
function logo(word,x,y,pitch){for(let k=0;k<word.length;k++)for(let row=0;row<7;row++)for(let col=0;col<7;col++)if(glyphs[word[k]][row][col]==="1"){const u=x+pitch*k+col*2,v=y+row*2;rect(u+1,v+2,2,2,1);}for(let k=0;k<word.length;k++)for(let row=0;row<7;row++)for(let col=0;col<7;col++)if(glyphs[word[k]][row][col]==="1"){const u=x+pitch*k+col*2,v=y+row*2;rect(u,v,2,2,row<4?3:2);if(row===0)p(u,v,3);}}
rect(13,6,134,33,0);
logo("STARPORT",17,7,16);logo("TRADER",33,24,16);
line(4,4,155,4,1);line(4,4,4,11,2);line(155,4,155,11,2);
line(8,39,58,39,1);line(101,39,151,39,1);
line(76,40,80,38,2);line(80,38,84,40,2);p(80,39,3);
// Intern mirrored patterns. The runtime owns bank-1 224..251 for ship/effects.
const data=[],map=[],outAttrs=[],lookup=new Map();
function flip(t,f){let a=[];for(let y=0;y<8;y++){let src=(f&64)?7-y:y;for(let j=0;j<2;j++){let v=t[src*2+j];if(f&32){let n=0;for(let k=0;k<8;k++)n=(n<<1)|((v>>k)&1);v=n;}a.push(v);}}return a;}
for(let y=0;y<H;y+=8)for(let x=0;x<W;x+=8){let t=[];for(let j=0;j<8;j++){let l=0,h=0;for(let i=0;i<8;i++){let c=pixels[(y+j)*W+x+i];l=l*2+(c&1);h=h*2+(c>>1);}t.push(l,h);}let k=t.join(",");if(!lookup.has(k)){let n=data.length;data.push(t);for(let f of [0,32,64,96]){let q=flip(t,f).join(",");if(!lookup.has(q))lookup.set(q,[n,f]);}}let [n,f]=lookup.get(k);if(flip(data[n],f).join(",")!==k)throw Error("tile mismatch");map.push(n);outAttrs.push(attrs[y/8*20+x/8]|8|f);}
if(data.length>=224||map.length!==240)throw Error("Title bank budget "+data.length);
function array(n,a){return "static const uint8_t "+n+"["+a.length+"] = {\n"+Array.from({length:Math.ceil(a.length/16)},(_,i)=>"    "+a.slice(i*16,i*16+16).map(v=>"0x"+v.toString(16).padStart(2,"0")).join(", ")+",").join("\n")+"\n};\n";}
writeFileSync(new URL("../src/title_art_tiles.h",import.meta.url),"/* Generated by scripts/generate_title_art_tiles.mjs. GPL-2.0-or-later. */\n\n"+array("title_patterns",data.flat())+"\n"+array("title_tiles",map)+"\n"+array("title_attrs",outAttrs));
