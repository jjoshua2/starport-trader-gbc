// Original frontier settlement. GPL-2.0-or-later.
// Coordinates match the shared full-screen terminal scene. The central
// landing surface is supplied by the caller, preserving owned-hull tiles.
export function frontierPort({p,rect,line,poly,palette}){
 // Clear the previous architecture: dark sky above a distant rocky ridge.
 rect(0,-24,160,112,0);
 palette(0,-3,20,14,7);
 for(const [x,y] of [[5,-19],[27,-15],[41,-22],[65,-9],[85,-18],[102,-11],[153,-19],[16,-3],[49,3],[115,8],[3,9]]){
  p(x,y,3);if(x%3===0)p(x+1,y,1);
 }
 // Crescent moon. Dark limb and rim are a different silhouette from T7.
 for(let y=-24;y<17;y++)for(let x=115;x<155;x++){
  const dx=x-136,dy=y+4,d=dx*dx+dy*dy;
  if(d<=18*18){let shade=(dx+dy<-4)?2:1;if(d>=16*16&&dx+dy<2)shade=3;
   if((x*3+y*5)%19===0&&shade===2)shade=1;p(x,y,shade);}
 }
 // Jagged, layered plateaus behind low imported modules.
 poly([[0,3],[13,-6],[24,-6],[34,3],[45,3],[55,-3],[69,8],[83,8],[98,0],[111,12],[124,10],[139,4],[159,10],[159,44],[0,44]],1);
 line(0,3,13,-6,2);line(13,-6,24,-6,2);line(34,3,45,3,2);line(55,-3,69,8,2);line(98,0,111,12,2);line(139,4,159,10,2);
 poly([[0,17],[13,11],[31,13],[42,23],[65,18],[81,26],[103,17],[123,24],[144,15],[159,19],[159,44],[0,44]],2);
 poly([[0,23],[20,20],[40,29],[62,24],[85,31],[111,26],[136,27],[159,23],[159,88],[0,88]],1);
 for(const [x,y,X,Y] of [[4,24,18,21],[45,24,59,22],[103,24,115,22],[140,24,156,20]])line(x,y,X,Y,3);
 // Common imported landing surface is surrounded by rough ground and
 // short approach tracks, not the futuristic station's elevated deck.
 poly([[45,43],[110,43],[156,88],[4,88]],2);
 poly([[56,44],[100,44],[120,88],[30,88]],1);
 line(45,43,4,86,3);line(110,43,155,86,3);
 for(const [x,y,w] of [[3,45,7],[25,51,5],[129,45,7],[149,68,6],[9,76,7],[41,81,4],[143,83,8],[116,74,4]]){
  poly([[x,y],[x+2,y-3],[x+w-2,y-2],[x+w,y],[x+w-1,y+2],[x,y+2]],0);
  line(x+2,y-3,x+w-2,y-2,2);p(x+1,y,1);
 }
 // Small tents/huts around the commercial modules.
 function tent(x,y,w,h){
  poly([[x,y],[x+(w>>1),y-h],[x+w,y],[x+w,y+6],[x,y+6]],1);
  poly([[x,y],[x+(w>>1),y-h],[x+w,y]],2);
  line(x,y,x+(w>>1),y-h,3);line(x+(w>>1),y-h,x+w,y,3);
  rect(x+(w>>1)-2,y,4,6,0);line(x+1,y+6,x+w,y+6,2);
 }
 tent(2,22,18,8);tent(27,28,20,9);tent(132,25,19,8);
 // Market: a canvas awning and visible crates, with the market sign above.
 palette(0,0,7,4,1);
 rect(4,16,40,5,2);line(4,16,43,16,3);line(4,21,43,21,0);
 for(let x=5;x<44;x+=8)rect(x,17,3,4,1);
 for(const x of [6,41])line(x,21,x,36,3);
 for(const [x,y,w,h] of [[9,29,9,7],[19,26,10,10],[31,30,7,6]]){
  rect(x,y,w,h,2);line(x,y,x+w-1,y,3);line(x,y,x,y+h-1,3);line(x+1,y+1,x+w-2,y+h-2,1);
 }
 // Navigator: a communication dish, mast and small radio shelter.
 palette(7,2,7,3,2);
 rect(65,31,31,9,1);line(65,31,95,31,3);rect(72,34,8,6,0);rect(84,34,8,3,2);
 line(83,31,83,15,2);line(74,17,88,26,3);line(74,17,78,25,2);line(78,25,88,26,2);p(88,26,3);line(83,21,89,16,3);p(89,15,3);
 // Shipyard: single corrugated hangar, grounded on the left approach.
 palette(0,5,6,3,1);
 poly([[1,43],[12,34],[33,34],[43,43],[43,63],[1,63]],2);
 line(1,43,12,34,3);line(12,34,33,34,3);line(33,34,43,43,3);
 rect(7,48,29,14,0);line(7,48,35,48,3);
 for(let y=51;y<62;y+=3)line(9,y,33,y,2);
 // Service: squat fuel tanks and a hose, not a futuristic coupler.
 palette(12,5,5,3,2);
 for(const x of [99,114]){
  rect(x,43,12,15,1);line(x+2,41,x+9,41,3);line(x,43,x+11,43,2);line(x,44,x,57,3);line(x+2,48,x+9,48,2);line(x+2,54,x+9,54,2);
 }
 line(124,55,129,55,3);line(129,55,129,61,3);line(129,61,123,62,2);
 // Bank: one secure prefabricated module, and Career: a low office hut.
 palette(16,7,4,2,1);rect(132,57,26,15,2);line(132,57,157,57,3);rect(137,60,15,11,0);line(140,60,140,70,2);line(148,60,148,70,2);rect(143,64,4,3,3);
 palette(1,8,5,2,2);tent(11,66,28,9);rect(16,67,5,4,3);rect(30,67,5,4,2);
 // Apron lights and scuffed tracks taper into the natural surroundings.
 for(const [x,y] of [[45,47],[107,47],[38,64],[117,64],[31,79],[129,79]]){rect(x,y,4,1,3);p(x+1,y+1,2);}
}
