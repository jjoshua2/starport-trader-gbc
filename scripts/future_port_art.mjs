// Advanced arcology city and orbital ring habitat. Original art, GPL-2.0-or-later.
// The shared compositor reinstalls the approved berth and menu coordinates.
export function futurePort(tech,{p,rect,line,poly,palette}){
 if(tech!==6&&tech!==7)throw Error("Invalid future port");
 rect(0,-24,160,112,0);palette(0,-3,20,14,7);
 function ellipse(cx,cy,rx,ry,fill){
  for(let y=cy-ry;y<=cy+ry;y++)for(let x=cx-rx;x<=cx+rx;x++){
   const dx=x-cx,dy=y-cy;
   if(dx*dx*ry*ry+dy*dy*rx*rx<=rx*rx*ry*ry)p(x,y,typeof fill==="function"?fill(dx,dy):fill);
  }
 }
 function ring(cx,cy,rx,ry,thick){
  ellipse(cx,cy,rx,ry,2);ellipse(cx,cy,rx-1,ry-1,3);
  ellipse(cx,cy,rx-thick,ry-thick,0);
 }
 function beam(x,y,X,Y){line(x,y,X,Y,2);line(x,y-1,X,Y-1,3);}
 function terrace(){
  poly([[0,45],[160,45],[160,88],[0,88]],1);
  poly([[47,43],[112,43],[153,79],[9,79]],2);
  poly([[55,46],[103,46],[127,76],[27,76]],1);
  for(const s of [[47,43,9,79],[112,43,153,79],[55,46,27,76],[103,46,127,76]])line(...s,s[0]===47||s[0]===112?3:2);
  line(0,80,159,80,2);
  for(const x of [4,20,137,153])rect(x,84,4,1,3);
 }
 for(const [x,y] of [[5,-19],[28,-21],[39,-9],[73,-22],[95,-18],[151,-20],[155,-4],[4,5]])p(x,y,2);
 if(tech===6){
  // Vertical glass arcologies and a suspended maglev carriage.
  palette(0,-3,20,6,2);
  ellipse(142,-9,16,16,(x,y)=>x+y<0?2:1);
  for(const [x,y,w] of [[0,1,12],[22,4,12],[40,-4,10],[68,0,13],[83,-8,13],[113,2,12],[150,6,10]]){
   rect(x,y,w,38-y,1);line(x,y,x+w-1,y,2);
   for(let j=y+5;j<28;j+=6)p(x+3,j,2);
  }
  function spire(x,w,top){
   const mid=x+(w>>1);
   poly([[mid-2,top],[mid+2,top],[x+w-5,top+12],[x+w,36],[x,36],[x+4,top+12]],2);
   line(mid,top-4,mid,top,3);line(mid-2,top,x+4,top+12,3);
   line(x+4,top+12,x,35,3);line(mid+2,top,x+w-5,top+12,1);
   line(mid,top+4,mid,35,1);
   for(let y=top+13;y<32;y+=5){p(mid-3,y,3);p(mid+3,y,3);}
  }
  spire(9,20,-13);spire(48,22,-20);spire(103,24,-12);
  beam(0,8,39,8);beam(39,8,50,13);beam(50,13,108,13);beam(108,13,120,8);beam(120,8,159,8);
  poly([[70,9],[72,6],[87,6],[92,9],[92,12],[70,12]],3);rect(74,8,13,2,1);p(89,9,2);
  terrace();
  palette(0,2,6,7,1);palette(14,2,6,7,1);palette(7,2,7,3,2);
  function wing(x,y,w){
   poly([[x,y+6],[x+8,y],[x+w-8,y],[x+w,y+6],[x+w,y+17],[x,y+17]],2);
   for(const s of [[x,y+6,x+8,y],[x+8,y,x+w-8,y],[x+w-8,y,x+w,y+6]])line(...s,3);
   for(let i=x+4;i<x+w-4;i+=8){rect(i,y+7,5,8,0);line(i,y+7,i,y+14,3);}
  }
  wing(0,20,48);wing(112,20,48);
  poly([[56,34],[62,23],[100,23],[106,34],[106,40],[56,40]],1);
  line(62,23,100,23,3);line(56,34,62,23,3);line(100,23,106,34,3);
  rect(62,33,38,5,0);for(const x of [66,74,82,90,98])p(x,35,3);
  ellipse(21,54,20,11,2);ellipse(21,55,15,8,0);
  for(let y=52;y<=60;y+=4)line(9,y,33,y,1);line(5,64,37,64,3);
  rect(100,45,29,17,1);rect(104,48,20,11,0);
  beam(105,49,115,49);beam(115,49,120,56);p(119,57,3);p(121,57,3);
  ellipse(145,66,14,9,2);ellipse(145,66,8,6,0);line(143,61,143,71,3);line(148,61,148,71,3);
  wing(8,64,34);
 }else{
  // Orbital-scale engineering, with an enormous ring station in the sky
  // and no ordinary rectangular skyline. The planet shows through the ring.
  palette(14,-3,6,5,2);
  ellipse(151,18,44,42,(dx,dy)=>{
   const d=dx*dx*42*42+dy*dy*44*44;
   return d>42*42*42*42?3:(dx+dy<-22?2:1);
  });

  for(let y=-24;y<=19;y++)for(let x=5;x<=125;x++){
   const dx=x-65,dy=y+4,d=dx*dx*19*19+dy*dy*60*60;
   const inner=dx*dx*15*15+dy*dy*56*56;
   if(d<=60*60*19*19&&inner>=56*56*15*15)p(x,y,dy<0?2:3);
  }
  beam(29,-17,56,-8);beam(96,-17,75,-8);
  ellipse(65,-3,18,7,1);ellipse(65,-5,18,5,2);ellipse(65,-5,13,3,3);rect(61,-5,9,2,0);
  terrace();rect(0,37,160,8,0);line(0,44,159,44,2);
  palette(0,2,6,3,1);palette(14,2,6,3,1);
  palette(7,2,7,3,2);palette(0,5,5,5,1);palette(15,5,5,5,1);
  function pod(cx,cy,rx,ry){
   ellipse(cx,cy+3,rx,ry,1);ellipse(cx,cy,rx,ry,2);
   for(let x=cx-rx+4;x<=cx+rx-4;x+=8)rect(x,cy-1,4,3,0);
   line(cx-rx+4,cy+4,cx+rx-4,cy+4,3);rect(cx-3,cy+ry+5,6,1,3);
  }
  pod(24,23,24,10);pod(136,23,23,10);
  // Navigator hologram; shipyard docking iris; contactless service field.
  ring(81,29,13,11,3);ellipse(81,29,8,6,1);
  line(73,29,89,29,3);line(81,23,81,35,2);
  line(67,39,95,39,3);rect(73,41,16,2,2);
  ellipse(21,53,21,13,1);ring(21,53,18,11,4);ellipse(21,53,12,6,0);
  ellipse(114,53,15,7,1);rect(101,48,4,11,2);rect(124,48,4,11,2);
  for(let y=49;y<59;y+=4){line(106,y,123,y,2);p(113,y,3);p(114,y,3);}
  ring(145,66,14,11,3);ellipse(145,66,8,6,1);rect(143,63,4,5,3);
  pod(23,71,19,7);
 }
}
