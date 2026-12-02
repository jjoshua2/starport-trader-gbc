// GPL-2.0-or-later. Deterministic native ship damage; no runtime random state.
import {readFileSync} from 'node:fs';
import {pathToFileURL} from 'node:url';
export function damageFrames(clean){
 const W=48,H=24,pts=[];
 const at=(x,y)=>y*W+x;
 for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(clean[at(x,y)])pts.push([x,y]);
 const xs=pts.map(p=>p[0]),ys=pts.map(p=>p[1]);
 const x0=Math.min(...xs),x1=Math.max(...xs),y0=Math.min(...ys),y1=Math.max(...ys);
 const inside=(x,y)=>x>=0&&x<W&&y>=0&&y<H&&clean[at(x,y)]!==0;
 const core=pts.filter(([x,y])=>inside(x-1,y)&&inside(x+1,y)&&inside(x,y-1)&&inside(x,y+1));
 function spot(fx,fy,avoid=[]){
  let best=null,score=Infinity;const tx=x0+(x1-x0)*fx,ty=y0+(y1-y0)*fy;
  for(const [x,y] of core){let s=(x-tx)**2+(y-ty)**2+(clean[at(x,y)]===1?3:0)+avoid.reduce((n,[a,b])=>n+(Math.abs(x-a)+Math.abs(y-b)<5?40:0),0);if(s<score){score=s;best=[x,y]}}
  return best;
 }
 const a=spot(.27,.36),b=spot(.66,.63,[a]),c=spot(.49,.44,[a,b]);
 const sx=Math.max(2,(x1-x0)/8),sy=Math.max(1.4,(y1-y0)/6);
 function distance(x,y,spots){return Math.min(...spots.map(([cx,cy])=>((x-cx)/sx)**2+((y-cy)/sy)**2));}
 // The value 4 is opaque charred material (palette index zero), not
 // transparency. A black scorch mark must not punch a hole in the ship.
 function scorch(im,spots,ratio,blackRatio){
  const candidates=core.slice().sort(([x,y],[u,v])=>distance(x,y,spots)-distance(u,v,spots)||y-v||x-u);
  const n=Math.min(candidates.length,Math.max(1,Math.round(pts.length*ratio)));
  const black=Math.max(1,Math.round(n*blackRatio));
  for(let i=0;i<n;i++){
   const [x,y]=candidates[i],j=at(x,y);
   if(i<black){
    // Short irregular cracks, not a solid void. Leave visible rivets.
    im[j]=((x+y*2)%3!==0)?4:1;
   }else if((x*3+y*5)%9===0 && clean[j]>=2){
    im[j]=Math.min(clean[j],2);
   }else if(im[j]!==4){
    im[j]=1;
   }
  }
  return im;
 }
 const light=scorch(clean.slice(),[a],.22,.10);
 const heavy=scorch(light.slice(),[a,b],.28,.08);
 const critical=scorch(heavy.slice(),[a,b,c],.58,.12);
 // Restore small, actual breaches in the earlier heavy-damage style.
 // Scale their maximum area so a small ship does not lose an entire wing.
 const edge=pts.filter(([x,y])=>!inside(x-1,y)||!inside(x+1,y)||!inside(x,y-1)||!inside(x,y+1));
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
 const initialComponents=components(clean);
 const removed=im=>pts.filter(([x,y])=>im[at(x,y)]===0).length;
 function cut(im,candidates,budget){
  let n=removed(im);
  for(const [x,y] of candidates){
   if(n>=budget)break;
   const j=at(x,y),old=im[j];if(!old)continue;
   im[j]=0;
   if(components(im)>initialComponents){im[j]=old;continue;}
   n++;
  }
 }
 // Same three compact clustered breaches as the previous heavy artwork.
 function breachCandidates(rx,ry,thirdRy){
  const sites=[[a,rx,ry],[b,rx,ry],[c,rx,thirdRy]];
  const rank=([x,y])=>Math.min(...sites.map(([[cx,cy],r,t])=>((x-cx)/r)**2+((y-cy)/t)**2));
  return core.filter(p=>rank(p)<=1).sort((p,q)=>rank(p)-rank(q)||p[1]-q[1]||p[0]-q[0]);
 }
 const heavyBudget=Math.min(33,Math.max(5,Math.floor(pts.length*.13)));
 cut(heavy,breachCandidates(2,2,1),heavyBudget);
 // Critical retains the heavy breaches, adds a small rear-edge chip and
 // expands the holes modestly. Keep at least 80% of the hull connected.
 for(const [x,y] of pts){const j=at(x,y);if(!heavy[j])critical[j]=0;}
 const criticalBudget=Math.min(removed(heavy)+18,Math.floor(pts.length*.20));
 const target=[x0+(x1-x0)*.18,y0+(y1-y0)*.20];
 const nearest=edge.slice().sort(([x,y],[u,v])=>
  (x-target[0])**2+(y-target[1])**2-(u-target[0])**2-(v-target[1])**2||y-v||x-u)[0];
 const notch=pts.filter(([x,y])=>Math.abs(x-nearest[0])+Math.abs(y-nearest[1])<=2)
  .sort(([x,y],[u,v])=>Math.abs(x-nearest[0])+Math.abs(y-nearest[1])-Math.abs(u-nearest[0])-Math.abs(v-nearest[1])||y-v||x-u);
 cut(critical,notch,Math.min(criticalBudget,removed(heavy)+Math.max(2,Math.min(5,Math.floor(pts.length*.025)))));
 cut(critical,breachCandidates(3,2,2),criticalBudget);
 // Weather a few surviving rim pixels only in the worst condition.
 for(const [x,y] of pts){const j=at(x,y);if(critical[j]!==0&&clean[j]===3&&distance(x,y,[a,b,c])<2.1&&(x*7+y*11)%4===0)critical[j]=2;}
 const frames=[clean,light,heavy,critical];
 const changed=frames.map(im=>pts.filter(([x,y])=>im[at(x,y)]!==clean[at(x,y)]).length);
 const holes=frames.map(im=>pts.filter(([x,y])=>!im[at(x,y)]).length);
 if(!(changed[0]===0&&changed[1]<changed[2]&&changed[2]<changed[3]&&holes[0]===0&&holes[1]===0&&holes[2]>0&&holes[3]>holes[2]&&holes[3]<=Math.floor(pts.length*.20)&&frames.every(im=>components(im)<=initialComponents)))throw Error('Damage must progress with bounded connected breaches');
 return {frames,changed,holes,area:pts.length,bounds:[x1-x0+1,y1-y0+1]};
}
export function composite(clean,deck){
 return damageFrames(clean).frames.map(im=>im.map((v,i)=>v===4?0:v||deck[i]));
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 const {clean,deck}=JSON.parse(readFileSync(0,'utf8'));
 process.stdout.write(JSON.stringify(clean.map(im=>composite(im,deck))));
}
