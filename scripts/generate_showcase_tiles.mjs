// SPDX-License-Identifier: GPL-2.0-or-later
// Regenerate checked-in native 2bpp showroom data; Node.js, no dependencies.
import fs from "node:fs";
import {fileURLToPath} from "node:url";
import path from "node:path";
function buildShowcase(source){
  const W=144,H=64,TW=18,TH=8;
  const block=source.slice(source.indexOf("HULLS = ("),source.indexOf("\n\n\ndef draw_hull"));
  const hulls=block.split(/\bHull\(/).slice(1).map(x=>JSON.parse("["+x.slice(0,x.lastIndexOf("),")).trim().replace(/\(/g,"[").replace(/\)/g,"]").replace(/,\s*([}\]])/g,"$1")+"]"));
  if(hulls.length!==10)throw Error("Catalog shape list changed");
  const bg=[1,4,9],roomColors=[bg,[4,9,15],[8,16,22],[15,24,27]];
  const art=hulls.map(([name,colors,outline,panels,glass,drives])=>{
    let room=new Uint8Array(W*H),ship=new Uint8Array(W*H),mask=new Uint8Array(W*H);
    function put(a,x,y,v){if(x>=0&&x<W&&y>=0&&y<H)a[y*W+x]=v;}
    function line(a,x0,y0,x1,y1,v){let dx=Math.abs(x1-x0),sx=x0<x1?1:-1,dy=-Math.abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;for(;;){put(a,x0,y0,v);if(x0===x1&&y0===y1)break;let q=2*e;if(q>=dy){e+=dy;x0+=sx}if(q<=dx){e+=dx;y0+=sy}}}
    function rect(a,x0,y0,x1,y1,v){for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++)put(a,x,y,v)}
    function poly(a,p,v){let xs=p.map(t=>t[0]),ys=p.map(t=>t[1]);for(let y=Math.min(...ys);y<=Math.max(...ys);y++)for(let x=Math.min(...xs);x<=Math.max(...xs);x++){let inside=false;for(let i=0,j=p.length-1;i<p.length;j=i++){let [xi,yi]=p[i],[xj,yj]=p[j];if((yi>y)!==(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside}if(inside)put(a,x,y,v)}for(let i=0;i<p.length;i++){let q=p[(i+1)%p.length];line(a,p[i][0],p[i][1],q[0],q[1],v)}}
    // Original hangar: ribs, overhead lights, recessed landing deck.
    rect(room,0,0,143,3,1);line(room,1,3,142,3,2);line(room,2,1,141,1,2);
    rect(room,0,4,6,55,1);rect(room,137,4,143,55,1);
    for(let y=7;y<54;y+=8){line(room,1,y,5,y,2);line(room,138,y,142,y,2)}
    for(let x of [8,34,62,90,118]){rect(room,x,4,x+12,5,2);line(room,x+2,4,x+10,4,3)}
    for(let x of [0,143]){let d=x===0?1:-1;line(room,x,4,x+7*d,11,2);line(room,x,55,x+7*d,48,2)}
    rect(room,0,56,143,63,1);line(room,0,56,143,56,2);line(room,0,62,143,62,2);
    for(let x=16;x<140;x+=16){line(room,x,57,x-5,61,2);put(room,x-2,60,3)}
    line(room,48,58,95,58,3);line(room,52,61,91,61,2);
    // Draw directly at native showroom resolution, not enlarged sprites.
    let minx=Math.min(...outline.map(p=>p[0])),maxx=Math.max(...outline.map(p=>p[0])),miny=Math.min(...outline.map(p=>p[1])),maxy=Math.max(...outline.map(p=>p[1]));
    let sx=Math.min(2.35,112/(maxx-minx)),sy=Math.min(1.48,42/(maxy-miny));
    const project=([x,y])=>[Math.round(72+(x-(minx+maxx)/2)*sx),Math.round(32+(y-(miny+maxy)/2)*sy)];
    const shape=outline.map(project);
    poly(mask,shape,1);poly(ship,shape,2);
    for(let x=0;x<W;x++){
      let top=H,bot=-1;
      for(let y=0;y<H;y++)if(mask[y*W+x]){top=Math.min(top,y);bot=y}
      if(bot>=top)for(let y=top;y<=bot;y++)if(mask[y*W+x]){
        if(y>=bot-Math.max(1,Math.floor((bot-top)*0.24)))put(ship,x,y,1);
        else if(y<=top+1&&bot-top>3)put(ship,x,y,3);
      }
    }
    for(let panel of panels){
      let pp=panel.map(project);poly(ship,pp,1);
      let p0=pp[0],p1=pp[1];line(ship,p0[0],p0[1],p1[0],p1[1],3);
      let cx=Math.round(pp.reduce((s,p)=>s+p[0],0)/pp.length),cy=Math.round(pp.reduce((s,p)=>s+p[1],0)/pp.length);
      line(ship,cx-2,cy,cx+2,cy,2);put(ship,cx-2,cy-1,3);
    }
    const gp=glass.map(project);poly(ship,gp,1);line(ship,gp[0][0],gp[0][1],gp[1][0],gp[1][1],3);
    for(let d of drives){let [x,y]=project(d);line(ship,x,y-2,x,y+2,3);line(ship,x+1,y-1,x+1,y+1,1)}
    const [cx,cy]=project([(minx+maxx)/2,(miny+maxy)/2]);
    for(let x=cx-9;x<=cx+5;x+=4)if(mask[(cy+2)*W+x])put(ship,x,cy+2,3);
    let tiles=[],map=[],attrs=[],seen=new Map();
    for(let ty=0;ty<TH;ty++)for(let tx=0;tx<TW;tx++){
      let hasShip=false;
      for(let y=0;y<8;y++)for(let x=0;x<8;x++)if(mask[(ty*8+y)*W+tx*8+x])hasShip=true;
      let tile=[];
      for(let y=0;y<8;y++){let lo=0,hi=0;for(let x=0;x<8;x++){let p=(ty*8+y)*W+tx*8+x;let v=hasShip?(mask[p]?ship[p]:0):room[p];lo=(lo<<1)|(v&1);hi=(hi<<1)|(v>>1)}tile.push(lo,hi)}
      let key=tile.join(",");
      if(!seen.has(key)){seen.set(key,tiles.length);tiles.push(tile)}
      map.push(seen.get(key));attrs.push(hasShip?0x0f:0x0e);
    }
    if(tiles.length>255)throw Error(name+" too many tiles");
    return {name,colors:[bg,...colors],tiles:tiles.flat(),map,attrs,unique:tiles.length};
  });
  function packTiles(data){
  const out=[];
  for(let start=0;start<data.length;start+=8){
    let mask=0;for(let j=0;j<8;j++)if(data[start+j])mask|=1<<j;
    out.push(mask);for(let j=0;j<8;j++)if(mask&(1<<j))out.push(data[start+j]);
  }
  const back=[];let i=0;
  while(i<out.length){let mask=out[i++];for(let bit=0;bit<8;bit++)back.push(mask&(1<<bit)?out[i++]:0);}
  if(back.length!==data.length||back.some((v,i)=>v!==data[i]))throw Error("Tile packing round trip");
  return out;
}
  function packAttrs(data){
  if(data.length!==144||data.some(v=>v!==14&&v!==15))throw Error("Unexpected art attribute");
  const out=[];
  for(let i=0;i<144;i+=8){let mask=0;for(let j=0;j<8;j++)mask|=(data[i+j]&1)<<j;out.push(mask);}
  if(data.some((v,i)=>v!==(14|((out[i>>3]>>(i&7))&1))))throw Error("Attribute packing round trip");
  return out;
}
  function header(models){
  const fmt=a=>a.map((v,i)=>(i%16===0?"\n        ":"")+v+"u").join(",")+"\n    ";
  const tiles=new Map();
  const keys=models.map((h,m)=>{
    if(h.map.length!==144||h.map.some(v=>v>=h.unique))throw Error("Invalid showroom tile map");
    const keys=[];
    for(let i=0;i<h.tiles.length;i+=16){
      const raw=h.tiles.slice(i,i+16),key=raw.join(",");
      if(!tiles.has(key))tiles.set(key,{raw,mask:0});
      tiles.get(key).mask|=1<<m;keys.push(key);
    }
    return keys;
  });
  // ROM sharing is independent of VRAM indices. Each hull receives a
  // dense local tile range, avoiding the signed/unsigned boundary.
  const groups=new Map();
  for(const entry of tiles.values()){
    if(!groups.has(entry.mask))groups.set(entry.mask,[]);
    groups.get(entry.mask).push(entry);
  }
  const packed=[],ordered=[...groups.entries()].sort((a,b)=>a[0]-b[0]);
  for(const [mask,entries] of ordered){
    if(entries.length>255)throw Error("Oversize tile group");
    const payload=packTiles(entries.flatMap(e=>e.raw));
    packed.push(mask,entries.length,payload.length&255,payload.length>>8,...payload);
  }
  let out="/* Generated by scripts/generate_showcase_tiles.mjs; original GPL-2.0-or-later art. */\n";
  out+="static const palette_color_t showroom_room[4]={"+roomColors.map(c=>"RGB("+c.join(",")+")").join(",")+"};\n";
  out+="#define ST_SHOWROOM_GROUP_COUNT "+groups.size+"u\n";
  out+="static const uint8_t showroom_patterns[]={"+fmt(packed)+"};\n";
  for(let i=0;i<models.length;i++){
    let h=models[i],local=ordered.filter(([mask])=>mask&(1<<i)).flatMap(([,entries])=>entries);
    if(local.length>=128||local.length!==h.unique)throw Error("Invalid local tile count");
    const localKeys=local.map(e=>e.raw.join(","));
    const map=h.map.map(v=>localKeys.indexOf(keys[i][v]));
    if(map.some((v,j)=>v<0||localKeys[v]!==keys[i][h.map[j]]))throw Error("Shared tile remap changed pixels");
    out+="/* "+h.name+" */\nstatic const uint8_t map_"+i+"[]={"+fmt(map)+"};\nstatic const uint8_t attrs_"+i+"[]={"+fmt(packAttrs(h.attrs))+"};\n";
  }
  out+="static const palette_color_t showroom_hull[][4]={\n"+models.map(h=>"    {"+h.colors.map(c=>"RGB("+c.join(",")+")").join(",")+"}").join(",\n")+"\n};\n";
  out+="static const uint8_t *const showroom_maps[]={"+models.map((_,i)=>"map_"+i).join(",")+"};\n";
  out+="static const uint8_t *const showroom_attrs[]={"+models.map((_,i)=>"attrs_"+i).join(",")+"};\n";
  return out;
}
  const groups=[art.slice(0,4),art.slice(4)];
  return {headers:groups.map(header),counts:art.map(h=>({name:h.name,tiles:h.unique,bytes:packTiles(h.tiles).length+h.map.length+packAttrs(h.attrs).length})),sizes:groups.map(group=>group.reduce((s,h)=>s+packTiles(h.tiles).length+h.map.length+packAttrs(h.attrs).length,0))};
}
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),"..");
const data=buildShowcase(fs.readFileSync(path.join(root,"scripts/generate_hangar_tiles.py"),"utf8"));
for(let i=0;i<2;i++)fs.writeFileSync(path.join(root,"src/showcase_tiles_"+i+".h"),data.headers[i]);
console.log(data.counts);
