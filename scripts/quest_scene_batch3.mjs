// Original native artwork. GPL-2.0-or-later.
export function drawBatch3(scene){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H),id=scene.art||scene.id;
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const cap=()=>{rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);};
 const stars=()=>{for(let k=0;k<36;k++){const x=(k*71+13)%158+1,y=16+(k*37+11)%(H-25);p(x,y,k%9===0?3:k%3===0?2:1);if(k%11===0){p(x-1,y,1);p(x+1,y,1);}}};
 cap();
 if(id==="reactor"){
  // Freight reactor held in a reinforced loading cradle. Warm shielding
  // and glowing core are illustrative, not a new timer or cargo hint.
  rect(0,14,160,H-14,1);
  poly([[0,14],[35,14],[52,31],[52,66],[28,78],[0,78]],0);
  poly([[160,14],[125,14],[108,31],[108,66],[132,78],[160,78]],0);
  line(35,15,51,31,2);line(125,15,109,31,2);
  for(const x of [9,138]){rect(x,20,12,43,1);rect(x+3,24,6,35,2);for(let y=28;y<59;y+=8)rect(x+3,y,6,2,3);}
  rect(0,H-15,160,15,1);line(0,H-15,159,H-15,2);
  poly([[53,69],[107,69],[125,H],[35,H]],2);poly([[60,71],[100,71],[112,H],[48,H]],1);
  rect(40,26,80,40,0);poly([[43,31],[52,22],[108,22],[117,31],[117,62],[108,71],[52,71],[43,62]],2);
  poly([[48,34],[56,28],[104,28],[112,34],[112,59],[104,65],[56,65],[48,59]],1);
  // Circular core, ribbed containment rings and a luminous warning band.
  for(let y=29;y<65;y++)for(let x=56;x<104;x++){let dx=x-80,dy=y-47,q=dx*dx+dy*dy;if(q<19*19){let c=q>16*16?3:q>12*12?2:q>8*8?1:q>4*4?2:3;if(q>12*12&&(x+y)%9===0)c=1;p(x,y,c);}}
  for(const x of [48,105]){rect(x,34,6,25,0);rect(x+1,36,4,21,2);line(x+1,37,x+4,37,3);}
  rect(61,23,38,3,3);rect(61,68,38,3,3);rect(68,72,24,4,0);
  for(let x=56;x<108;x+=8){rect(x,63,4,2,3);}
  poly([[33,64],[43,64],[48,72],[32,72]],2);poly([[127,64],[117,64],[112,72],[128,72]],2);
 }else if(id==="dragonfly"){
  // Same recognizable ship in the stolen-ship and sightings pages.
  // The background is a generic hangar viewport, never a route map.
  stars();
  rect(0,15,160,4,1);line(0,19,159,19,2);
  poly([[0,20],[14,20],[28,31],[28,H-23],[10,H-10],[0,H-10]],1);
  poly([[160,20],[146,20],[132,31],[132,H-23],[150,H-10],[160,H-10]],1);
  line(14,21,27,31,2);line(146,21,133,31,2);
  rect(5,39,8,29,0);rect(7,43,4,21,2);rect(147,39,8,29,0);rect(149,43,4,21,2);
  // Sleek horizontal arrow silhouette, swept split rear fins and cockpit.
  const cy=49;
  const sym=q=>{poly(q,2);poly(q.map(([x,y])=>[x,2*cy-y]),2);};
  poly([[26,28],[40,29],[53,40],[82,37],[96,41],[117,42],[139,49],[117,56],[96,57],[82,61],[53,58],[40,69],[26,70],[34,57],[26,49],[34,41]],1);
  sym([[29,31],[40,32],[55,43],[81,40],[97,44],[120,45],[135,49],[43,49],[36,42]]);
  sym([[29,32],[40,33],[53,43],[45,44],[36,39]]);
  poly([[40,46],[66,43],[97,44],[126,48],[130,49],[126,50],[97,54],[66,55],[40,52]],3);
  poly([[66,47],[89,45],[106,47],[111,49],[106,51],[89,53],[66,51]],1);
  poly([[82,47],[99,47],[104,49],[99,51],[82,51]],2);
  line(106,47,126,49,3);line(45,45,65,45,3);line(45,53,65,53,3);
  for(const y of [42,56]){rect(28,y-1,12,3,0);rect(27,y,8,1,3);line(16,y,26,y,2);}
  rect(0,H-16,160,16,1);line(0,H-16,159,H-16,2);
  poly([[36,H-16],[124,H-16],[144,H],[16,H]],2);
  poly([[44,H-15],[116,H-15],[128,H],[32,H]],1);
  line(37,H-16,17,H-1,3);line(123,H-16,143,H-1,3);
  for(let x=56;x<=104;x+=12)rect(x,H-7,6,2,3);
 }else if(id==="scarab"){
  // Stylized wormhole and armored oval craft. No coordinates, exit
  // identity or undisclosed information about where the Scarab is.
  stars();
  for(let y=16;y<H-8;y++)for(let x=4;x<114;x++){
   const dx=x-49,dy=y-46,rr=dx*dx+dy*dy*1.45;
   if(rr>43*43)continue;
   let c=0;if(rr>37*37)c=1;else if(rr>33*33)c=2;else if(rr>29*29)c=1;else if(rr>24*24)c=3;else if(rr>20*20)c=2;else if(rr>15*15)c=1;
   if(rr>20*20&&rr<41*41&&Math.abs(dx+dy*0.75)<2)c=3;
   p(x,y,c);
  }
  // Broad hull with the catalog's distinctive twin central armor slots.
  poly([[68,47],[72,34],[86,26],[108,24],[127,28],[143,37],[149,47],[143,58],[127,67],[108,71],[86,68],[72,60]],0);
  poly([[72,47],[76,36],[88,30],[108,28],[126,32],[140,39],[145,47],[140,56],[126,63],[108,67],[88,64],[76,58]],2);
  poly([[79,42],[88,33],[108,30],[124,34],[139,42],[129,43],[109,36],[90,38]],3);
  poly([[79,52],[88,61],[108,65],[124,61],[139,52],[129,51],[109,58],[90,56]],1);
  rect(89,39,7,17,1);rect(115,39,7,17,1);line(91,40,91,54,3);line(117,40,117,54,3);
  poly([[98,42],[108,39],[114,45],[114,50],[108,55],[98,52]],1);
  line(101,43,111,45,3);line(101,51,111,49,2);
  for(let x=80;x<139;x+=12){p(x,47,3);p(x,49,1);}
  rect(0,H-8,160,8,1);line(0,H-8,159,H-8,2);
  for(let x=8;x<152;x+=24)rect(x,H-5,8,2,3);
 }else throw Error("Unknown batch 3 artwork "+id);
 return a;
}
