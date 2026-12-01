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
 const heavy=scorch(light.slice(),[a,b],.43,.10);
 const critical=scorch(heavy.slice(),[a,b,c],.72,.12);
 // Keep the original complete silhouette in all four states. Weather
 // a few rim pixels only in the worst condition; they remain metal.
 for(const [x,y] of pts){const j=at(x,y);if(clean[j]===3&&distance(x,y,[a,b,c])<2.1&&(x*7+y*11)%4===0)critical[j]=2;}
 const frames=[clean,light,heavy,critical];
 const changed=frames.map(im=>pts.filter(([x,y])=>im[at(x,y)]!==clean[at(x,y)]).length);
 const holes=frames.map(im=>pts.filter(([x,y])=>!im[at(x,y)]).length);
 if(!(changed[0]===0&&changed[1]<changed[2]&&changed[2]<changed[3]&&holes.every(n=>n===0)))throw Error('Damage must progress without erasing the hull');
 return {frames,changed,holes,area:pts.length,bounds:[x1-x0+1,y1-y0+1]};
}
export function composite(clean,deck){
 return damageFrames(clean).frames.map(im=>im.map((v,i)=>v===4?0:v||deck[i]));
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 const {clean,deck}=JSON.parse(readFileSync(0,'utf8'));
 process.stdout.write(JSON.stringify(clean.map(im=>composite(im,deck))));
}
