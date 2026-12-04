// Future-specific skyline overlays; GPL-2.0-or-later.
// Keep the recognizable destination buildings and original berth composition.
export function skyMetro({line,poly,rect,p}){
 function beam(x,y,X,Y){line(x,y,X,Y,2);line(x,y-1,X,Y-1,3);}
 beam(0,1,39,1);beam(39,1,50,6);beam(50,6,108,6);beam(108,6,120,1);beam(120,1,159,1);
 poly([[70,2],[72,-1],[87,-1],[92,2],[92,5],[70,5]],3);
 rect(74,1,13,2,1);p(89,2,2);
}
export function orbitalSky({p,rect,line,palette}){
 // The ring occupies the background above the familiar terminal canopy.
 // Render before architecture so no bright edges cross destination lettering.
 rect(0,-24,160,69,0);palette(0,-3,20,5,7);palette(14,-3,6,5,2);
 function ellipse(cx,cy,rx,ry,fill){
  for(let y=cy-ry;y<=cy+ry;y++)for(let x=cx-rx;x<=cx+rx;x++){
   const dx=x-cx,dy=y-cy;
   if(dx*dx*ry*ry+dy*dy*rx*rx<=rx*rx*ry*ry)p(x,y,typeof fill==="function"?fill(dx,dy):fill);
  }
 }
 function beam(x,y,X,Y){line(x,y,X,Y,2);line(x,y-1,X,Y-1,3);}
 for(const [x,y] of [[5,-19],[28,-21],[39,-9],[73,-22],[95,-18],[151,-20],[155,-4],[4,5]])p(x,y,2);
 ellipse(151,18,44,42,(dx,dy)=>{
  const d=dx*dx*42*42+dy*dy*44*44;
  return d>42*42*42*42?3:(dx+dy<-22?2:1);
 });
 for(let y=-24;y<=6;y++)for(let x=5;x<=125;x++){
  const dx=x-65,dy=y+8,d=dx*dx*14*14+dy*dy*60*60;
  const inner=dx*dx*11*11+dy*dy*56*56;
  if(d<=60*60*14*14&&inner>=56*56*11*11)p(x,y,dy<0?2:3);
 }
 beam(29,-19,56,-11);beam(96,-19,75,-11);
 ellipse(65,-7,18,6,1);ellipse(65,-9,18,4,2);ellipse(65,-9,13,2,3);rect(61,-9,9,2,0);
}
