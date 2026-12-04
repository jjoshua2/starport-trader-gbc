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
 // Two genuine breaches make even light damage obvious. The third
 // breach and the independent fire overlay distinguish heavy damage.
 // Derive heavy and critical from the original two-gouge base before
 // repairing the exterior rim on the two lesser damage states.
 const reviewedLight=light.slice();
 breach(reviewedLight,...a,2,2);breach(reviewedLight,...b,2,2);
 // Keep actual holes in the critical frame and add a bounded amount
 // of missing metal. No diffuse full-hull recoloring or dotted noise.
 const critical=medium.slice();
 const removed=im=>pts.filter(([x,y])=>!im[at(x,y)]).length;
 function components(im){
  const unseen=new Set(pts.map(([x,y])=>at(x,y)).filter(j=>im[j]!==0));
  let count=0;
  while(unseen.size){
   const first=unseen.values().next().value,stack=[first];unseen.delete(first);count++;
   while(stack.length){
    const j=stack.pop(),x=j%W,y=Math.floor(j/W);
    for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++){
     const u=x+dx,v=y+dy;
     if(u>=0&&u<W&&v>=0&&v<H&&unseen.delete(at(u,v)))stack.push(at(u,v));
    }
   }
  }
  return count;
 }
 const limit=Math.min(removed(medium)+Math.max(10,Math.min(20,Math.round(pts.length*.055))),Math.floor(pts.length*.21));
 const maxComponents=components(medium);
 function cut(x,y){
  if(!inside(x,y)||!critical[at(x,y)]||removed(critical)>=limit)return false;
  const j=at(x,y),v=critical[j];critical[j]=0;
  if(components(critical)>maxComponents){critical[j]=v;return false;}
  return true;
 }
 // Rear-edge chip: a real small missing piece, rather than a broad tear.
 const edge=pts.filter(([x,y])=>!inside(x-1,y)||!inside(x+1,y)||!inside(x,y-1)||!inside(x,y+1));
 const target=[x0+(x1-x0)*.15,y0+(y1-y0)*.22];
 const q=edge.slice().sort(([x,y],[u,v])=>(x-target[0])**2+(y-target[1])**2-(u-target[0])**2-(v-target[1])**2||y-v||x-u)[0];
 const notch=pts.filter(([x,y])=>Math.abs(x-q[0])+Math.abs(y-q[1])<=2)
  .sort(([x,y],[u,v])=>Math.abs(x-q[0])+Math.abs(y-q[1])-Math.abs(u-q[0])-Math.abs(v-q[1])||y-v||x-u);
 let chips=0;for(const [x,y] of notch){if(chips>=4)break;if(cut(x,y))chips++;}
 // Enlarge only the existing breaches. Give the edge an irregular
 // shadow and a bright torn rim so the openings remain discernible.
 const around=core.filter(([x,y])=>medium[at(x,y)]&&
  [[-1,0],[1,0],[0,-1],[0,1]].some(([dx,dy])=>inside(x+dx,y+dy)&&!medium[at(x+dx,y+dy)]));
 const distance=([x,y])=>Math.min(...[a,b,c].map(([u,v])=>(x-u)**2+(y-v)**2));
 around.sort((p,q)=>distance(p)-distance(q)||p[1]-q[1]||p[0]-q[0]);
 for(const [x,y] of around)cut(x,y);
 // Shade only metal touching a newly opened hole. Do not touch the
 // other intact panels or add fake freckles across the entire hull.
 for(const [x,y] of pts){
  const j=at(x,y);if(!critical[j])continue;
  if(inside(x,y-1)&&medium[at(x,y-1)]&&!critical[at(x,y-1)])critical[j]=3;
  else if(inside(x+1,y)&&medium[at(x+1,y)]&&!critical[at(x+1,y)])critical[j]=1;
 }
 // Preserve a complete one-pixel exterior rim, including diagonal
 // edges of slender wings. Do this AFTER generating critical so its
 // approved torn outline is unaffected. Restore only rim pixels; all
 // fully internal breaches and their shading are left alone.
 const rim=pts.filter(([x,y])=>[-1,0,1].some(dy=>[-1,0,1].some(dx=>!inside(x+dx,y+dy))));
 for(const im of [reviewedLight,medium]){
  for(const [x,y] of rim)im[at(x,y)]=clean[at(x,y)];
  if(rim.some(([x,y])=>im[at(x,y)]!==clean[at(x,y)]))throw Error('Damage breaches exterior rim');
 }
 const frames=[clean,reviewedLight,medium,critical];
 const changed=frames.map(im=>pts.filter(([x,y])=>im[at(x,y)]!==clean[at(x,y)]).length);
 const holes=frames.map(removed);
 if(!(holes[0]===0&&holes[1]<holes[2]&&holes[2]<holes[3]&&holes[3]<=limit&&components(critical)<=maxComponents))throw Error('Damage progression/structure');
 return {frames,changed,holes,area:pts.length};
}
export function composite(clean,deck){
 return damageFrames(clean).frames.map(im=>im.map((v,i)=>v||deck[i]));
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 const {clean,deck}=JSON.parse(readFileSync(0,'utf8'));
 process.stdout.write(JSON.stringify(clean.map(im=>composite(im,deck))));
}
