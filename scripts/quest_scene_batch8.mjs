// Original native boss reward artwork. GPL-2.0-or-later.
export function drawBatch8(scene,sceneById,drawOriginal,drawBatch3){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const inside=(q,x,y)=>{let v=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)v=!v;}return v;};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(inside(q,x,y))p(x,y,c);};
 const copy=(src,x0,y0,w,h,dx,dy,mask)=>{for(let y=0;y<h;y++)for(let x=0;x<w;x++){const X=x+x0,Y=y+y0;if(inside(mask,X,Y))p(x+dx,y+dy,src[Y*W+X]);}};
 // Live world label remains outside the illustration's focal points.
 rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);
 if(scene.id==="monster_reward"){
  // Acamar celebration plaza: bright dawn, raised podium and holographic
  // commemorative relief using the actual monster's earlier silhouette.
  rect(0,14,160,66,0);
  for(let y=15;y<62;y++)for(let x=89;x<160;x++){let dx=x-125,dy=y-45,d=dx*dx+dy*dy;if(d<25*25)p(x,y,d>23*23?3:2);else if((x*37+y*13)%317===0)p(x,y,2);}
  poly([[0,64],[17,51],[38,55],[55,43],[76,58],[96,48],[117,55],[140,47],[160,55],[160,80],[0,80]],1);
  for(const [x,y,w] of [[89,48,11],[102,39,13],[118,54,7],[127,46,13],[143,36,13]]){rect(x,y,w,79-y,0);rect(x+1,y+2,w-2,77-y,2);for(let Y=y+4;Y<76;Y+=6)rect(x+3,Y,w-6,1,3);line(x,y,x+w-1,y,3);}
  // Relief in a large circular frame; no living or wounded creature.
  for(let y=18;y<83;y++)for(let x=7;x<84;x++){let dx=x-46,dy=y-50,d=dx*dx+dy*dy;if(d<33*33)p(x,y,d>31*31?1:d>28*28?3:d>26*26?2:0);}
  const old=drawOriginal("monster");
  const shape=[[50,54],[58,41],[69,36],[77,26],[95,21],[113,25],[132,36],[141,50],[138,63],[126,71],[111,76],[98,72],[87,74],[74,69],[60,67]];
  // Scale 2:3 into the center of the commemorative disc.
  for(let y=32;y<69;y++)for(let x=15;x<78;x++){let X=50+Math.floor((x-15)*91/63),Y=21+Math.floor((y-32)*55/37);if(inside(shape,X,Y))p(x,y,old[Y*160+X]);}
  rect(0,80,160,H-80,1);line(0,80,159,80,2);
  poly([[14,81],[78,81],[91,92],[2,92]],2);rect(2,92,89,6,0);line(3,92,90,92,3);
  rect(32,84,26,3,3);rect(38,87,14,2,1);
  for(const x of [99,122,145]){rect(x,70,2,22,3);poly([[x+2,70],[x+13,73],[x+2,78]],2);}
  // Tiny celebratory lights and landing shuttle at right.
  poly([[100,91],[112,85],[133,85],[146,91],[134,97],[111,97]],0);
  poly([[104,91],[114,87],[130,87],[141,91],[131,94],[113,94]],3);rect(118,88,9,2,1);
 }else if(scene.id==="dragonfly_reward"){
  // Zalkon salvage hangar: same swept Dragonfly shape on a raised cradle.
  rect(0,14,160,76,1);poly([[0,14],[43,14],[56,31],[56,77],[23,92],[0,92]],0);
  poly([[160,14],[117,14],[104,31],[104,77],[137,92],[160,92]],0);
  line(43,14,55,31,2);line(117,14,105,31,2);
  rect(31,18,98,63,0);rect(34,20,92,3,2);for(let x=39;x<124;x+=14)rect(x,20,6,2,3);
  for(const x of [8,139]){rect(x,30,13,48,2);rect(x+2,33,9,41,1);for(let y=36;y<71;y+=8)rect(x+4,y,5,2,3);}
  // Overhead hoist and fixed maintenance cradles.
  rect(67,24,26,4,1);rect(78,28,4,12,2);line(69,39,79,29,2);line(91,39,81,29,2);
  rect(0,86,160,H-86,1);line(0,86,159,86,2);poly([[40,86],[120,86],[147,H],[13,H]],2);poly([[46,87],[114,87],[131,H],[29,H]],1);
  poly([[25,75],[135,75],[147,87],[13,87]],2);rect(13,87,134,8,0);line(13,87,146,87,3);for(let x=22;x<141;x+=15)rect(x,90,8,2,2);
  const old=drawBatch3(sceneById("dragonfly"));
  const mask=[[26,28],[40,29],[53,40],[82,37],[96,41],[117,42],[139,49],[117,56],[96,57],[82,61],[53,58],[40,69],[26,70],[34,57],[26,49],[34,41]];
  copy(old,26,28,114,43,23,35,mask);
  // Dark dents and interrupted highlights remain inside the silhouette.
  poly([[71,50],[79,51],[84,55],[80,59],[75,54]],0);line(91,54,96,57,1);
  poly([[36,38],[43,38],[46,43],[40,44]],0);rect(55,75,10,4,1);rect(103,76,12,3,1);
  for(const [x,y] of [[34,82],[120,79],[94,82]]){rect(x,y,4,2,2);p(x,y-1,3);}
 }else if(scene.id==="scarab_destroyed"){
  // Recovery dock beside a starfield. Amber-armored Scarab is the same
  // oval hull as the offer, with visible dents, supported by a gantry.
  rect(0,14,160,80,0);
  for(let k=0;k<31;k++){let x=(k*73+19)%160,y=16+(k*29+9)%55;p(x,y,k%6===0?3:2);}
  for(let y=18;y<79;y++)for(let x=0;x<53;x++){let dx=x-9,dy=y-59,d=dx*dx+dy*dy;if(d<39*39)p(x,y,d>36*36?3:1+(Math.floor((y+dx*dx/100)/8)%2));}
  poly([[0,17],[160,17],[160,23],[0,23]],1);line(0,23,159,23,2);
  for(const x of [15,139]){rect(x,23,7,73,2);rect(x+2,26,3,65,1);for(let y=30;y<89;y+=12)rect(x+1,y,5,3,3);}
  rect(38,26,84,4,2);line(38,26,121,26,3);rect(46,30,3,20,1);rect(110,30,3,20,1);
  poly([[32,87],[128,87],[151,100],[9,100]],2);rect(9,100,142,12,1);line(10,100,149,100,3);
  for(let x=20;x<143;x+=19){rect(x,104,8,3,0);p(x+1,105,3);}
  const old=drawBatch3(sceneById("scarab"));
  const mask=[[68,47],[72,34],[86,26],[108,24],[127,28],[143,37],[149,47],[143,58],[127,67],[108,71],[86,68],[72,60]];
  copy(old,68,24,82,48,39,39,mask);
  // Impact scars inside the armored rim, not a new ship or reward hint.
  poly([[68,47],[75,45],[80,49],[78,55],[73,57],[69,53]],0);line(70,47,76,46,1);
  poly([[104,64],[109,62],[114,65],[108,69]],0);line(105,64,109,63,1);
  rect(47,87,12,5,0);rect(102,87,12,5,0);line(47,92,58,92,3);line(102,92,113,92,3);
  for(const [x,y] of [[29,82],[126,84],[85,91]]){rect(x,y,5,2,2);p(x+1,y,3);}
 }else throw Error("Unknown boss reward "+scene.id);
 return a;
}
