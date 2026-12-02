// Original technology-specific terminal environments. GPL-2.0-or-later.
// The shared compositor reinstalls the exact approved berth and labels.
export function regionalPort(t,{p,rect,line,poly,palette}){
 if(t<1||t>6)throw Error("Invalid regional technology");
 rect(0,-24,160,112,0);
 for(const [x,y] of [[4,-19],[19,-10],[37,-22],[63,-16],[78,-7],[98,-20],[151,-17],[155,2]]){p(x,y,2);if((x+t)%3===0)p(x+1,y,1);}
 const r=12+t;
 for(let y=-24;y<20;y++)for(let x=112;x<158;x++){
  const dx=x-134,dy=y+3,d=dx*dx+dy*dy;
  if(d<=r*r)p(x,y,d>=(r-2)*(r-2)&&dx+dy<0?3:dx+dy<-4?2:1);
 }
 if(t<=3){
  poly([[0,15],[12,5],[26,8],[40,1],[55,10],[72,6],[90,17],[109,8],[124,13],[146,4],[159,12],[159,43],[0,43]],1);
  for(const s of [[0,15,12,5],[26,8,40,1],[55,10,72,6],[109,8,124,13]])line(...s,2);
 }else{
  const skyline=t===4?[[2,13,15],[23,19,18],[48,8,12],[67,16,23],[96,12,12],[143,19,15]]:
   t===5?[[1,5,13],[18,-2,11],[34,10,12],[48,3,17],[73,-5,14],[96,6,12],[145,10,12]]:
   [[1,-5,12],[17,-15,13],[34,2,9],[46,-10,15],[66,-18,13],[85,-4,16],[104,9,9],[148,0,12]];
  for(const [x,y,w] of skyline){
   rect(x,y,w,42-y,1);line(x,y,x+w-1,y,2);line(x,y,x,39,2);
   for(let j=y+5;j<36;j+=5)for(let i=x+3;i<x+w-2;i+=5)p(i,j,2);
   if(t===6){line(x+4,y-4,x+4,y,3);p(x+4,y-5,2);}
  }
 }
 poly([[0,30],[37,27],[75,33],[118,27],[159,32],[159,88],[0,88]],1);
 poly([[47,43],[112,43],[153,79],[9,79]],2);
 poly([[55,46],[103,46],[127,76],[27,76]],1);
 for(const s of [[47,43,9,79],[112,43,153,79],[55,46,27,76],[103,46,127,76]])line(...s,s[0]===47||s[0]===112?3:2);
 line(0,80,159,80,2);
 for(const [x,y] of [[43,48],[110,48],[37,64],[121,64],[26,79],[136,79]])rect(x,y,4,1,3);
 palette(0,0,6,9,1);palette(7,0,7,5,2);palette(14,0,6,9,1);
 function house(x,y,w,h,roof){
  rect(x,y,w,h,2);poly([[x-2,y],[x+(w>>1),y-roof],[x+w+2,y],[x+w+2,y+2],[x-2,y+2]],1);
  line(x-2,y,x+(w>>1),y-roof,3);line(x+(w>>1),y-roof,x+w+2,y,3);
  rect(x+3,y+5,5,4,0);rect(x+w-7,y+5,4,h-5,0);line(x,y+h-1,x+w-1,y+h-1,1);
 }
 function block(x,y,w,h){
  rect(x,y,w,h,1);line(x,y,x+w-1,y,3);line(x,y,x,y+h-1,2);
  for(let j=y+4;j<y+h-3;j+=5)for(let i=x+4;i<x+w-2;i+=7)rect(i,j,3,2,2);
 }
 function hangar(x,y,w,h,rise){
  poly([[x,y],[x+8,y-rise],[x+w-8,y-rise],[x+w,y],[x+w,y+h],[x,y+h]],2);
  for(const s of [[x,y,x+8,y-rise],[x+8,y-rise,x+w-8,y-rise],[x+w-8,y-rise,x+w,y]])line(...s,3);
  rect(x+5,y+4,w-10,h-4,0);line(x+5,y+4,x+w-6,y+4,3);
  for(let j=y+8;j<y+h;j+=4)line(x+7,j,x+w-8,j,1);
 }
 function tank(x,y,w,h){
  rect(x,y,w,h,1);line(x+2,y-2,x+w-3,y-2,3);line(x,y,x+w-1,y,2);line(x,y+1,x,y+h-1,3);
  line(x+2,y+5,x+w-3,y+5,2);line(x+2,y+h-2,x+w-3,y+h-2,2);
 }
 function dish(x,y){
  line(x,y,x,y+15,2);line(x-7,y-2,x+5,y+7,3);
  line(x-7,y-2,x-4,y+6,2);line(x-4,y+6,x+5,y+7,2);p(x+5,y+7,3);
 }
 function vault(x,y,w,h){
  rect(x,y,w,h,2);line(x,y,x+w-1,y,3);rect(x+4,y+4,w-8,h-4,0);
  line(x+7,y+4,x+7,y+h-1,2);line(x+w-8,y+4,x+w-8,y+h-1,2);rect(x+(w>>1)-2,y+7,4,3,3);
 }
 function glass(x,y,w,h){
  rect(x,y,w,h,2);line(x,y,x+w-1,y,3);rect(x+2,y+4,w-4,h-7,0);
  for(let i=x+4;i<x+w-2;i+=8){line(i,y+4,i,y+h-4,2);line(i+1,y+h-6,i+5,y+5,1);}
 }
 if(t===1){
  // Agricultural village: crop rows, pitched roofs and greenhouses.
  palette(0,-3,20,6,2);
  for(let j=17;j<34;j+=4){line(0,j,54,j,2);line(105,j,159,j,2);}
  for(const x of [3,18,33,117,132,147])line(x,18,x+6,32,1);
  house(5,17,18,14,8);house(30,21,16,11,6);
  glass(108,23,46,14);line(109,23,130,17,3);line(130,17,153,23,3);
  hangar(1,47,42,17,6);house(64,27,30,13,8);dish(91,15);
  tank(103,44,12,17);tank(118,47,10,14);vault(132,58,25,15);house(10,67,28,13,9);
  for(let j=69;j<=85;j+=5){line(0,j,7,j,2);line(146,j,159,j,2);}
 }else if(t===2){
  // Fortified trading town: crenellated stone walls and gates.
  function wall(x,y,w,h){
   rect(x,y,w,h,2);for(let i=x;i<x+w;i+=8)rect(i,y-4,4,4,2);
   line(x,y,x+w-1,y,3);for(let j=y+5;j<y+h;j+=5){line(x,j,x+w-1,j,1);for(let i=x+((j%2)?4:8);i<x+w;i+=12)p(i,j-2,1);}
  }
  wall(0,17,51,23);wall(105,15,55,26);wall(4,10,12,29);wall(39,12,12,26);wall(145,7,15,31);
  rect(20,25,20,15,0);line(20,25,39,25,3);wall(65,22,31,18);dish(80,9);
  wall(2,45,40,19);rect(8,49,27,15,0);line(8,49,34,49,3);
  for(let j=53;j<64;j+=4)line(10,j,32,j,1);
  tank(102,45,12,15);tank(118,45,11,15);wall(131,56,28,17);vault(135,60,20,13);house(11,67,28,13,7);
 }else if(t===3){
  // Early industrial: brick works, smokestacks, domed observatory.
  block(1,22,47,17);
  for(const x of [6,22,38]){rect(x,8,6,15,2);line(x,8,x+5,8,3);line(x,10,x,21,3);p(x-2,4,1);p(x-4,1,1);}
  for(let y=8;y<29;y++)for(let x=60;x<102;x++){const dx=x-81,dy=y-29;if(dx*dx+dy*dy<20*20)p(x,y,dx<-5?2:1);}
  line(61,29,101,29,3);block(62,29,39,12);line(81,8,81,3,3);block(113,20,43,20);
  for(let x=3;x<43;x+=12){poly([[x,45],[x+8,36],[x+12,45]],2);line(x,45,x+8,36,3);}
  rect(1,45,43,19,2);rect(7,50,29,14,0);for(let y=53;y<63;y+=3)line(9,y,33,y,1);
  tank(103,39,24,12);line(107,51,107,61,3);line(123,51,123,61,3);line(107,55,123,60,2);
  vault(131,58,28,15);block(10,66,30,15);rect(22,71,7,10,0);
 }else if(t===4){
  // Heavy industrial: overhead crane, large factories and pipe manifolds.
  block(0,18,48,23);block(111,20,49,23);
  for(const x of [9,34,116,146]){rect(x,2,5,17,2);line(x,2,x+4,2,3);line(x,3,x,17,3);}
  for(const s of [[4,15,54,15],[4,17,54,17],[11,17,11,35],[46,17,46,35],[44,17,36,25],[54,15,54,26]])line(...s,2);
  p(53,27,3);block(60,26,40,14);rect(67,30,26,6,0);line(68,30,92,30,3);
  hangar(0,45,43,19,7);tank(102,44,13,16);tank(118,44,13,16);line(105,42,128,42,3);line(128,42,128,55,3);
  vault(132,57,26,16);block(9,66,31,15);rect(16,72,10,9,0);
  for(let x=1;x<20;x+=6)line(x,83,x+4,87,3);for(let x=140;x<158;x+=6)line(x,83,x+4,87,3);
 }else if(t===5){
  // Modern commercial: glazed halls, a control tower and paved apron.
  glass(0,18,49,22);glass(111,19,49,22);rect(70,3,17,33,2);line(70,3,70,35,3);glass(62,0,33,12);
  line(78,0,78,-8,3);p(78,-9,3);glass(59,28,43,13);
  hangar(1,44,41,20,5);line(4,47,39,47,2);glass(101,44,29,16);line(107,59,107,65,3);line(108,65,117,65,3);
  vault(132,58,27,15);glass(9,66,31,15);rect(21,72,7,9,0);
  for(const y of [83,86])for(let x=4;x<156;x+=20)rect(x,y,9,1,2);
 }else{
  // Advanced metropolis: spired arcologies and sweeping skybridge.
  palette(0,-3,20,5,2);
  for(const s of [[0,17,55,17],[55,17,64,11],[64,11,107,11],[107,11,122,17],[122,17,159,17]]){line(...s,3);line(s[0],s[1]+3,s[2],s[3]+3,2);}
  function wing(x,y,w){
   poly([[x,y+6],[x+12,y],[x+w-10,y],[x+w,y+6],[x+w,y+19],[x,y+19]],2);
   for(const s of [[x,y+6,x+12,y],[x+12,y,x+w-10,y],[x+w-10,y,x+w,y+6]])line(...s,3);
   for(let i=x+4;i<x+w-4;i+=9){rect(i,y+8,6,9,0);line(i,y+8,i,y+16,3);line(i+1,y+15,i+5,y+10,1);}
  }
  wing(0,21,48);wing(112,21,48);wing(58,22,45);hangar(0,44,43,20,6);
  line(4,46,39,46,3);line(6,61,35,61,2);
  rect(100,45,30,16,2);rect(104,49,22,8,0);line(104,49,125,49,3);for(const x of [108,115,122])rect(x,51,2,4,3);
  vault(132,57,27,16);wing(9,64,31);
  for(const x of [5,20,137,152]){rect(x,81,5,2,3);rect(x,85,5,1,2);}
 }
}
