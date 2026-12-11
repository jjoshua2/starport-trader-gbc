/* Original headline-specific CGB editorial pictures, GPL-2.0-or-later.
 * Each of the original headline templates receives TWO separate cuts:
 * an illustrative cover and a closer interior view. Drawn at native
 * resolution, not sampled from existing artwork. Stable catalog order
 * must agree with news_picture_id() in news_art.c. */
import {writeFileSync} from 'node:fs';

// Subject, context, print palette. The 68 canned entries are in the
// original government/headline order from news_text.h. Each is directed
// individually; shared primitives are analogous to an artist's brushes.
const status=[
 ["patrol","city",3],["clinic","crowd",3],["dry","farm",0],
 ["stage","crowd",0],["snow","city",1],["farm","silo",2],
 ["factory","robot",0]
];
const remoteContext=["satellite","press","antenna","ship","globe","observatory"];
const special=[
 ["moon","lander",1],
 ["police","terminal",3],["wanted","crowd",3],["barrier","terminal",3],["crowd","police",3],
 ["hero","terminal",0],["medal","hero",0],["crowd","hero",0],
 ["sun","hills",2],["tribble","crate",2],["monster","ship",1],
 ["prototype","hangar",1],["telescope","prototype",1],["radar","prototype",1],
 ["prototype","rings",1],["patrol","prototype",1],
 ["medal","monster",0],["wreck","medal",1],
 ["blueprint","hangar",1],["rings","patrol",1],["wreck","rings",1],
 ["lab","scientist",1],["blast","lab",3],["portal","ship",1],["portal","radar",1],
 ["captain","patrol",3],["captain","police",3],["captain","barrier",3],
 ["wreck","captain",3],["wreck","police",3],["crowd","wreck",3],
 ["wanted","police",3],["clinic","crate",2],["clinic","press",3],
 ["artifact","museum",0],["diplomat","terminal",0],["wanted","terminal",3],
 ["patrol","city",1],["blast","city",3],["antenna","press",1],["debris","police",1]
];
const canned=[
 // Anarchy: riots, consensus, rally, approaching faction conflict.
 ["crowd","barrier",3],["diplomat","assembly",0],["flag","crowd",0],["barrier","flag",3],
 // Capitalist state: taxes, markets, profits, freedom ruling.
 ["coins","press",0],["chart","terminal",2],["coins","factory",2],["scales","city",0],
 // Communist state: output, purge, new future, plan.
 ["factory","silo",2],["police","assembly",3],["flag","sun",2],["blueprint","assembly",1],
 // Confederacy: resources, federal funds, taxation, citrus.
 ["mine","assembly",0],["coins","scales",3],["city","coins",0],["orchard","assembly",2],
 // Corporate state: robots, profit, CEO, advertising.
 ["robot","factory",1],["chart","coins",2],["diplomat","factory",0],["press","city",0],
 // Cybernetic state: competition, networking, storage, backup.
 ["robot","medal",1],["antenna","computer",1],["computer","factory",1],["computer","satellite",1],
 // Democracy: elections, approval, economy, promises.
 ["ballot","crowd",0],["chart","ballot",2],["coins","ballot",0],["diplomat","police",1],
 // Dictatorship: palace, sacrifice, rebellion, police.
 ["palace","coins",0],["flag","press",3],["barrier","patrol",3],["police","flag",3],
 // Fascist state: conviction, ID, sabotage, border.
 ["scales","crate",3],["idcard","barrier",1],["blueprint","wreck",3],["barrier","idcard",3],
 // Feudal state: castle defense, flashpoint, ultimatum, succession.
 ["castle","farm",0],["castle","flag",3],["diplomat","castle",0],["flag","patrol",3],
 // Military state: court martial, invasion editorial, plans, research.
 ["scales","patrol",3],["press","patrol",3],["blueprint","patrol",1],["lab","prototype",1],
 // Monarchy: king, queen's celebration, commissioned art, exile.
 ["crown","crowd",0],["crowd","palace",3],["artifact","palace",0],["crown","barrier",3],
 // Pacifist state: dialog, peace, harmony, polls.
 ["diplomat","globe",2],["globe","diplomat",2],["press","sun",2],["chart","crowd",2],
 // Socialist state: welfare, rationing, minister, hoarder.
 ["crate","assembly",2],["silo","farm",0],["diplomat","chart",0],["crate","crowd",3],
 // State of Satori.
 ["hills","sun",2],["sun","observatory",2],["medal","sun",0],["orchard","hills",2],
 // Technocracy.
 ["computer","lab",1],["robot","lab",1],["scales","robot",1],["computer","blast",3],
 // Theocracy.
 ["temple","crowd",0],["temple","coins",0],["book","museum",0],["book","barrier",3]
];
export const specs=[...status,...status.flatMap(([subject,,ink])=>remoteContext.map(ctx=>[subject,ctx,ink])),...special,...canned];
if(specs.length!==158 || canned.length!==68 || special.length!==41)throw Error("catalog count "+specs.length+" "+special.length);

function art(id,cover){
 const [main,second,ink]=specs[id],W=80,H=24;
 const p=Array.from({length:H},()=>Array(W).fill(0));
 const dot=(x,y,c)=>{x=Math.round(x);y=Math.round(y);if(x>0&&x<79&&y>0&&y<23)p[y][x]=c};
 const rect=(x,y,w,h,c)=>{for(let j=0;j<h;j++)for(let i=0;i<w;i++)dot(x+i,y+j,c)};
 const line=(x,y,X,Y,c)=>{x=Math.round(x);y=Math.round(y);X=Math.round(X);Y=Math.round(Y);let dx=Math.abs(X-x),dy=-Math.abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,e=dx+dy;while(true){dot(x,y,c);if(x===X&&y===Y)break;let z=e*2;if(z>=dy){e+=dy;x+=sx}if(z<=dx){e+=dx;y+=sy}}};
 const ell=(x,y,rx,ry,c)=>{for(let j=-ry;j<=ry;j++)for(let i=-rx;i<=rx;i++)if(i*i*ry*ry+j*j*rx*rx<=rx*rx*ry*ry)dot(x+i,y+j,c)};
 const poly=(pts,c)=>{let a=Math.min(...pts.map(v=>v[1])),b=Math.max(...pts.map(v=>v[1]));for(let y=a;y<=b;y++){let xs=[];for(let i=0;i<pts.length;i++){let [x1,y1]=pts[i],[x2,y2]=pts[(i+1)%pts.length];if(y1!==y2&&y>=Math.min(y1,y2)&&y<Math.max(y1,y2))xs.push(x1+(y-y1)*(x2-x1)/(y2-y1))}xs.sort((a,b)=>a-b);for(let i=0;i+1<xs.length;i+=2)for(let x=Math.ceil(xs[i]);x<=Math.floor(xs[i+1]);x++)dot(x,y,c)}for(let i=0;i<pts.length;i++)line(...pts[i],...pts[(i+1)%pts.length],c)};
 const seed=(id*73+(cover?19:131))&255;
 const sky=(ink===1);
 rect(1,1,78,22,sky?1:0);
 if(sky){
   for(let i=0;i<17;i++)dot(2+((i*19+seed)%76),2+((i*7+id)%13),0);
   ell(39+(id%9)-4,7,10,5,2);ell(37+(id%9)-4,6,7,4,0);
   line(25,11,52,3,3);line(25,10,52,2,0);
 }else{
   // Distant silhouettes and hatching, varied editorial framing.
   for(let x=1;x<79;x++){let y=13+Math.floor(2*Math.sin(x/9+seed/19));rect(x,y,1,23-y,2);dot(x,y,3);if((x+seed)%4===0)dot(x,y+2,1)}
   for(let i=0;i<5;i++){let x=5+i*16+((id+i)%5);let h=2+((seed+i*3)%6);rect(x,14-h,5,h+2,1);dot(x+2,13-h,3)}
 }
 function draw(name,ox,oy,mirror=false){
   const X=x=>ox+(mirror?23-x:x),Y=y=>oy+y;
   const d=(x,y,c)=>dot(X(x),Y(y),c);
   const R=(x,y,w,h,c)=>{for(let j=0;j<h;j++)for(let i=0;i<w;i++)d(x+i,y+j,c)};
   const L=(a,b,c,e,k)=>line(X(a),Y(b),X(c),Y(e),k);
   const E=(x,y,rx,ry,c)=>ell(X(x),Y(y),rx,ry,c);
   const P=(pts,c)=>poly(pts.map(([x,y])=>[X(x),Y(y)]),c);
   const person=(x,y,k=3)=>{E(x,y,2,3,k);R(x-3,y+3,7,7,k);R(x-1,y+4,3,4,2);L(x-3,y+9,x-4,y+12,k);L(x+3,y+9,x+4,y+12,k)};
   const craft=(x,y,wing=0)=>{P([[x,y],[x+5,y-3],[x+16,y-2],[x+22,y],[x+16,y+3],[x+5,y+2]],3);R(x+7,y-1,7,2,0);L(x-3,y,x,y,2);if(wing){P([[x+5,y-2],[x+1,y-7],[x+13,y-3]],3);P([[x+5,y+2],[x+1,y+7],[x+13,y+3]],3)}};
   const building=(x,y,w,h)=>{R(x,y,w,h,3);R(x+1,y+1,w-2,h-1,1);for(let a=x+2;a<x+w-1;a+=4)for(let b=y+2;b<y+h-1;b+=4)R(a,b,2,2,0)};
   const book=()=>{P([[1,5],[10,3],[12,6],[15,3],[22,5],[22,17],[15,15],[12,18],[9,15],[1,17]],3);P([[3,6],[10,5],[11,8],[11,16],[3,14]],0);P([[13,8],[15,5],[20,6],[20,14],[13,16]],0);for(let y=8;y<14;y+=2){L(4,y,9,y,1);L(15,y,19,y,1)}};
   switch(name){
   case "patrol":craft(1,8,1);L(4,15,18,15,2);R(9,3,5,2,2);break;
   case "ship":craft(1,10,0);break;
   case "prototype":craft(1,10,1);L(6,5,19,5,2);break;
   case "wreck":P([[2,5],[9,2],[13,7],[10,12],[3,10]],3);P([[15,10],[21,7],[23,15],[16,17]],3);L(3,15,8,18,1);d(13,4,0);d(18,2,0);break;
   case "monster":E(12,9,9,5,3);E(14,8,3,2,0);P([[2,9],[0,2],[6,5]],3);P([[2,10],[0,17],[7,13]],3);L(13,12,19,18,3);break;
   case "moon":case "globe":E(12,10,10,9,3);E(11,9,9,8,2);E(7,6,3,2,1);E(15,12,4,3,1);E(12,4,2,1,0);if(name==="globe"){L(2,10,22,10,3);L(12,2,12,18,3)}break;
   case "rings":case "portal":E(12,10,11,8,3);E(12,10,8,5,1);E(12,10,5,3,0);if(name==="portal"){E(12,10,2,2,3);L(0,3,8,6,2);L(16,15,23,20,2)}else craft(2,10);break;
   case "satellite":case "antenna":R(9,6,7,8,3);R(1,4,7,7,2);R(17,12,6,7,2);L(1,7,8,7,3);L(17,15,23,15,3);L(7,8,10,10,3);L(15,12,19,14,3);if(name==="antenna")L(12,7,18,1,0);break;
   case "observatory":case "telescope":E(12,15,10,5,3);R(3,15,19,5,3);P([[6,9],[10,4],[21,2],[23,6],[12,12]],3);L(12,12,12,16,1);R(8,17,9,3,0);break;
   case "radar":E(12,10,10,9,3);E(12,10,8,7,1);L(12,10,18,4,0);L(12,3,12,17,2);L(4,10,20,10,2);d(8,6,0);d(16,13,0);break;
   case "lander":P([[7,5],[16,5],[19,11],[5,11]],3);R(8,7,7,3,0);L(6,11,2,19,3);L(18,11,22,19,3);R(0,19,6,1,3);R(18,19,6,1,3);break;
   case "debris":for(let i=0;i<6;i++){let x=2+((i*7+seed)%19),y=2+((i*5)%15);R(x,y,2+(i%3),2,3);d(x,y,0)}break;
   case "city":case "terminal":case "hangar":building(1,9,6,11);building(9,3,6,17);building(17,7,6,13);if(name!=="city"){P([[2,9],[12,3],[22,9]],3);R(3,10,18,10,3);R(6,13,12,7,1);craft(2,15)}break;
   case "factory":building(1,10,22,10);R(3,2,4,10,3);R(16,5,4,8,3);E(4,1,3,1,2);E(18,3,4,2,2);P([[1,10],[7,6],[7,10],[13,6],[13,10],[19,6],[19,10]],3);break;
   case "robot":R(6,2,12,7,3);R(8,4,3,2,0);R(14,4,2,2,0);R(9,9,6,2,3);R(5,11,14,8,3);R(9,13,6,4,2);L(5,12,1,17,3);L(19,12,23,17,3);break;
   case "computer":R(2,3,20,13,3);R(4,5,16,9,1);for(let y=6;y<13;y+=2)L(6,y,17-(y%3),y,0);R(9,16,6,2,3);R(5,18,14,2,3);break;
   case "lab":case "clinic":building(2,6,20,14);if(name==="clinic"){R(9,8,6,10,3);R(7,11,10,4,3);R(10,9,4,8,0);R(8,12,8,2,0)}else {P([[8,8],[8,12],[4,18],[19,18],[15,12],[15,8]],3);R(8,14,7,3,2)}break;
   case "scientist":case "captain":case "hero":case "police":case "diplomat":person(12,5);if(name==="police"){R(7,1,11,3,3);R(8,4,9,1,2);R(13,10,2,2,0)}else if(name==="captain"){R(7,3,10,2,3);L(6,5,18,5,3)}else if(name==="hero"){R(10,10,4,3,0);P([[5,9],[0,19],[7,18]],3)}else if(name==="scientist"){R(9,9,6,8,0);R(11,11,2,5,3)}else{P([[9,9],[12,15],[15,9]],0);R(11,11,2,5,3)}break;
   case "crowd":person(4,7);person(12,4);person(20,7);break;
   case "assembly":R(1,15,22,5,3);person(6,5);person(17,5);R(3,14,18,2,3);break;
   case "flag":L(6,2,6,20,3);P([[7,2],[21,3],[18,9],[7,8]],3);R(9,4,9,2,2);person(16,9);break;
   case "barrier":R(1,10,22,4,3);for(let x=2;x<22;x+=5)P([[x,10],[x+3,10],[x+1,13]],0);L(4,14,4,20,3);L(20,14,20,20,3);L(1,6,22,6,1);break;
   case "wanted":case "idcard":R(3,1,18,19,3);R(5,3,14,15,0);person(12,6,1);if(name==="wanted"){L(6,15,18,15,3);L(6,17,18,17,3)}else R(6,15,12,2,3);break;
   case "coins":E(7,14,6,3,3);E(7,12,6,3,2);E(7,10,6,3,0);E(16,12,6,3,3);E(16,10,6,3,2);E(16,8,6,3,0);L(16,6,16,10,3);break;
   case "chart":R(2,2,20,17,3);R(3,3,18,15,0);R(5,13,3,4,2);R(10,9,3,8,1);R(15,5,3,12,3);L(4,12,10,8,3);L(10,8,19,4,3);break;
   case "scales":L(12,3,12,18,3);L(3,5,21,5,3);L(5,5,2,13,3);L(5,5,8,13,3);L(19,5,16,13,3);L(19,5,22,13,3);R(1,13,8,2,3);R(15,13,8,2,3);R(7,18,10,2,3);break;
   case "ballot":P([[2,10],[21,10],[23,19],[0,19]],3);R(6,11,12,1,0);P([[7,2],[16,4],[14,13],[5,11]],0);L(8,5,10,8,3);L(10,8,14,5,3);break;
   case "blueprint":R(1,2,22,18,3);R(3,4,18,14,1);L(5,14,18,7,0);L(5,6,5,14,0);L(5,6,18,7,0);L(12,5,12,16,2);L(3,11,21,11,2);break;
   case "press":case "book":book();break;
   case "artifact":E(12,6,5,5,3);E(11,5,3,3,2);P([[7,9],[17,9],[19,15],[5,15]],3);R(3,15,18,4,3);R(5,16,14,1,0);break;
   case "museum":case "temple":case "palace":case "castle":P([[1,7],[12,1],[23,7]],3);R(3,7,18,12,0);R(2,7,20,2,3);for(let x=4;x<21;x+=5)R(x,9,2,10,3);R(1,19,22,2,3);if(name==="castle"){R(1,5,4,6,3);R(19,5,4,6,3)}if(name==="palace")E(12,3,4,3,2);if(name==="temple")L(12,1,12,5,0);break;
   case "crown":P([[2,5],[7,10],[12,3],[17,10],[22,5],[20,17],[4,17]],3);R(5,13,14,2,2);for(let x of [7,12,17])d(x,13,0);break;
   case "medal":P([[5,1],[10,1],[13,9],[8,9]],3);P([[14,1],[19,1],[15,9],[11,9]],1);E(12,13,7,6,3);E(12,13,5,4,2);L(12,10,12,16,0);L(9,13,15,13,0);break;
   case "tribble":E(7,13,6,5,3);E(16,12,6,6,3);for(let i=0;i<12;i++)d(3+((i*7)%18),8+((i*5)%9),2);d(5,12,0);d(9,12,0);d(14,11,0);d(18,11,0);break;
   case "crate":R(3,5,18,14,3);R(5,7,14,10,2);L(5,7,18,16,3);L(18,7,5,16,3);L(5,3,19,3,1);break;
   case "silo":E(8,6,5,4,3);R(3,6,11,13,3);R(5,8,7,9,1);E(18,8,4,3,3);R(14,8,9,11,3);R(16,10,5,7,2);break;
   case "farm":case "orchard":for(let y=9;y<21;y++)for(let x=0;x<24;x++)d(x,y,((x+y*2+seed)%6<2)?3:2);if(name==="farm"){P([[3,8],[10,2],[17,8]],3);R(5,8,10,8,0);R(9,10,3,6,3)}else{for(let x of [4,12,20]){R(x,6,1,7,3);E(x,4,3,3,3);d(x-1,3,0)}}break;
   case "mine":P([[0,18],[8,4],[13,12],[19,6],[23,19]],3);P([[5,18],[9,12],[13,18]],0);L(2,20,21,20,1);R(15,15,6,4,2);break;
   case "dry":for(let x=1;x<23;x+=5){L(x,11,x+3,16,3);L(x+3,16,x+1,20,3);L(x+3,16,x+6,16,3)}E(18,4,4,3,3);L(2,10,22,10,1);break;
   case "snow":case "hills":P([[0,19],[8,3],[13,12],[18,6],[23,19]],3);P([[5,9],[8,3],[11,9]],0);P([[15,11],[18,6],[21,11]],0);if(name==="snow")for(let x=1;x<23;x+=5)d(x,2+(x%4),1);break;
   case "sun":E(12,8,6,6,2);for(let [x,y] of [[12,0],[12,16],[2,8],[22,8],[4,1],[20,1],[4,15],[20,15]])L(12+(x-12)*0.7,8+(y-8)*0.7,x,y,3);L(1,19,23,19,3);break;
   case "stage":R(1,3,22,17,3);R(5,5,14,12,0);P([[1,3],[7,3],[3,17],[1,17]],2);P([[16,3],[23,3],[23,17],[20,17]],2);person(12,8);break;
   case "blast":P([[12,0],[15,6],[22,3],[19,10],[23,14],[16,14],[17,20],[11,16],[6,20],[7,13],[0,11],[7,8],[4,2],[10,6]],3);E(12,10,5,4,2);E(12,10,2,2,0);break;
   default:throw Error("Unknown motif: "+name);
   }
 }
 // The cover is a wider environmental shot with context prominent.
 // Interior is a closer editorial composition, with the subject leading.
 const left=cover?second:main,right=cover?main:second;
 const x1=cover?5+(id%5):3+(id%4);
 const x2=cover?44+(id%7):50+(id%5);
 draw(left,x1,cover?1:2,Boolean((id>>1)&1));
 draw(right,x2,cover?2:1,Boolean(id&1));
 // A middle-distance feature changes the actual landscape framing.
 if(sky){line(28,19,47,19,2);for(let i=0;i<4;i++)dot(32+((seed+i*5)%16),3+((id+i*3)%12),0);}
 else {for(let x=29;x<49;x++){if((x+seed)%3===0)dot(x,19+((x+id)%3),1);}line(29,21,49,21,3);}
 for(let x=0;x<W;x++){p[0][x]=3;p[H-1][x]=3}for(let y=0;y<H;y++){p[y][0]=3;p[y][W-1]=3}
 return p;
}
function encode(p){let b=[];for(let ty=0;ty<3;ty++)for(let tx=0;tx<10;tx++)for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let c=p[ty*8+y][tx*8+x];lo|=(c&1)<<(7-x);hi|=((c>>1)&1)<<(7-x)}b.push(lo,hi)}return b}
export function catalog(){
 const cuts=specs.flatMap((_,i)=>[encode(art(i,true)),encode(art(i,false))]);
 if(new Set(cuts.map(b=>b.join(","))).size!==cuts.length)throw Error("duplicate full illustration");
 return cuts;
}
export function outputFiles(){
 const cuts=catalog(),out={};
 for(let b=0;b<Math.ceil(cuts.length/30);b++){
  const group=cuts.slice(30*b,30*b+30);
  out["src/news_catalog_"+b+"_tiles.h"]="/* Generated by scripts/generate_news_catalog.mjs; GPL-2.0-or-later. */\nstatic const uint8_t news_catalog["+group.length+"][480]={\n"+group.map((a,i)=>"    { /* picture "+(b*30+i)+" */\n"+Array.from({length:30},(_,j)=>"        "+a.slice(j*16,j*16+16).join(",")+",").join("\n")+"\n    },").join("\n")+"\n};\n";
 }
 out["src/news_catalog_index.h"]="/* Generated by scripts/generate_news_catalog.mjs; GPL-2.0-or-later. */\n#define ST_NEWS_HEADLINES 158u\n#define ST_NEWS_CATALOG_BANKS 11u\nstatic const uint8_t news_catalog_inks[158]={\n    "+specs.map(x=>x[2]).join(",")+"\n};\n"+Array.from({length:11},(_,i)=>"void st_news_catalog_"+i+"(uint8_t picture) ST_GAME_BANKED;").join("\n")+"\n";
 return out;
}
for(const [path,contents] of Object.entries(outputFiles()))writeFileSync(new URL("../"+path,import.meta.url),contents);
console.log("PASS: "+specs.length+" headline templates, "+catalog().length+" unique native cover/interior cuts");
