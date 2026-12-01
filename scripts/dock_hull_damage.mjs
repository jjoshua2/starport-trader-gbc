// GPL-2.0-or-later. Deterministic native ship damage; no runtime random state.
import {readFileSync} from 'node:fs';
import {pathToFileURL} from 'node:url';
export function damageFrames(clean){
 const W=48,H=24, pts=[];
 const at=(x,y)=>y*W+x;
 for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(clean[at(x,y)])pts.push([x,y]);
 const xs=pts.map(p=>p[0]),ys=pts.map(p=>p[1]);
 const x0=Math.min(...xs),x1=Math.max(...xs),y0=Math.min(...ys),y1=Math.max(...ys);
 const inside=(x,y)=>x>=0&&x<W&&y>=0&&y<H&&clean[at(x,y)]!==0;
 const core=pts.filter(([x,y])=>inside(x-1,y)&&inside(x+1,y)&&inside(x,y-1)&&inside(x,y+1));
 function spot(fx,fy,avoid=[]){
  let best=null,score=Infinity;const tx=x0+(x1-x0)*fx,ty=y0+(y1-y0)*fy;
  for(const [x,y] of core){let s=(x-tx)**2+(y-ty)**2+avoid.reduce((n,[a,b])=>n+(Math.abs(x-a)+Math.abs(y-b)<5?50:0),0);if(s<score){score=s;best=[x,y]}}
  return best;
 }
 const a=spot(.25,.34),b=spot(.67,.64,[a]),c=spot(.49,.42,[a,b]);
 const mark=(im,x,y,v)=>{if(inside(x,y))im[at(x,y)]=v;};
 const light=clean.slice();
 // Two clear diagonal gouges, with dark metal and an irregular exposed lip.
 for(const [x,y] of [a,b]){
  for(const [dx,dy] of [[-2,-1],[-1,0],[0,0],[1,1],[2,1]])mark(light,x+dx,y+dy,1);
  mark(light,x,y,0);mark(light,x+1,y,0);mark(light,x-1,y-1,3);
 }
 function breach(im,cx,cy,rx,ry){
  for(let y=Math.max(0,cy-ry-1);y<=Math.min(H-1,cy+ry+1);y++)for(let x=Math.max(0,cx-rx-1);x<=Math.min(W-1,cx+rx+1);x++){
   if(!inside(x,y))continue;let dx=x-cx,dy=y-cy,d=(dx*dx)/(rx*rx)+(dy*dy)/(ry*ry);
   if(d<=1)mark(im,x,y,0);else if(d<1.9)mark(im,x,y,1);
  }
 }
 const medium=light.slice();
 breach(medium,...a,2,2);breach(medium,...b,2,2);breach(medium,...c,2,1);
 const critical=medium.slice();
 // Broad torn bays and edge breaks, not just recolored damage. Keep the
 // forward nose and a recognizable connected central hull wherever possible.
 const radius=x1-x0>=33?4:3;
 breach(critical,...a,radius,3);breach(critical,...b,radius,3);breach(critical,...c,3,2);
 const edgeTargets=[[.13,.13],[.23,.88]];
 for(const [fx,fy] of edgeTargets){
  const tx=x0+(x1-x0)*fx,ty=y0+(y1-y0)*fy;
  const edge=pts.filter(([x,y])=>!inside(x-1,y)||!inside(x+1,y)||!inside(x,y-1)||!inside(x,y+1));
  let q=edge[0],best=Infinity;for(const [x,y] of edge){let s=(x-tx)**2+(y-ty)**2;if(s<best){best=s;q=[x,y]}}
  breach(critical,...q,radius,3);
 }
 // A little scoring along the surviving bright plating makes the tears
 // readable at one pixel per hardware pixel; no effect outside the hull.
 for(const [x,y] of pts)if(critical[at(x,y)]>=2&&((x*7+y*11)%17===0))mark(critical,x,y,1);
 const frames=[clean,light,medium,critical];
 const changed=frames.map(im=>pts.filter(([x,y])=>im[at(x,y)]!==clean[at(x,y)]).length);
 const holes=frames.map(im=>pts.filter(([x,y])=>!im[at(x,y)]).length);
 if(!(changed[0]===0&&changed[1]<changed[2]&&changed[2]<changed[3]&&holes[1]<holes[2]&&holes[2]<holes[3]))throw Error('Non-monotonic hull damage');
 return {frames,changed,holes,area:pts.length};
}
export function composite(clean,deck){
 return damageFrames(clean).frames.map(im=>im.map((v,i)=>v||deck[i]));
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 const {clean,deck}=JSON.parse(readFileSync(0,'utf8'));
 process.stdout.write(JSON.stringify(clean.map(im=>composite(im,deck))));
}
