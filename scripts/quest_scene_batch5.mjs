// Original native delivery artwork. GPL-2.0-or-later.
export function drawBatch5(scene,sceneById,drawJarek,drawBatch2){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const inside=(q,x,y)=>{let yes=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)yes=!yes;}return yes;};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(inside(q,x,y))p(x,y,c);};
 const copy=(src,x0,y0,w,h,dx,dy,mask)=>{for(let y=0;y<h;y++)for(let x=0;x<w;x++){const X=x+x0,Y=y+y0;if(!mask||inside(mask,X,Y))p(x+dx,y+dy,src[Y*W+X]);}};
 const cap=()=>{rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);};
 const floor=(y)=>{rect(0,y,160,H-y,1);line(0,y,159,y,2);poly([[52,y],[108,y],[144,H],[16,H]],2);poly([[60,y+1],[100,y+1],[126,H],[34,H]],1);line(52,y,17,H-1,3);line(108,y,143,H-1,3);};
 cap();
 if(scene.id==="jarek_delivery"){
  // New reception hall and exactly the original ambassador portrait.
  rect(0,14,160,H-14,1);poly([[0,14],[56,14],[72,27],[72,72],[0,86]],0);
  rect(9,20,49,49,1);rect(13,24,41,41,0);
  for(let y=26;y<65;y++)for(let x=14;x<54;x++){const dx=x-35,dy=y-42;if(dx*dx+dy*dy<14*14)p(x,y,2);}
  for(const [x,y,w] of [[14,52,7],[21,45,8],[30,55,6],[36,40,8],[44,49,9]]){rect(x,y,w,65-y,1);line(x,y,x+w-1,y,3);for(let t=y+4;t<63;t+=5)p(x+2,t,2);}
  for(const x of [3,61]){rect(x,16,6,58,2);line(x,17,x,73,3);rect(x-2,73,10,4,2);}
  for(const x of [15,42]){rect(x,15,12,22,1);rect(x+1,16,10,2,3);poly([[x,36],[x+12,36],[x+6,42]],2);}
  floor(76);rect(10,78,47,4,2);rect(14,83,39,2,3);
  const old=drawJarek();copy(old,72,16,88,80,72,16);
  rect(70,15,2,58,1);line(70,16,70,73,2);
  for(let y=96;y<H;y++)for(let x=72;x<160;x++)p(x,y,old[95*160+x]);
 }else if(scene.id==="medicine_delivery"){
  // Japori clinic. Same protected antidote carrier as the pickup.
  rect(0,14,160,63,1);rect(4,18,152,55,0);
  rect(8,22,65,29,2);rect(11,25,59,23,1);for(let x=14;x<68;x+=8)rect(x,26,2,21,0);
  rect(78,22,74,27,2);rect(81,25,68,21,0);
  line(85,37,96,37,2);line(96,37,102,29,3);line(102,29,108,42,3);line(108,42,113,37,3);line(113,37,145,37,2);
  rect(91,48,54,6,1);rect(91,55,54,14,2);rect(96,57,42,8,1);
  rect(88,69,60,5,3);rect(92,74,4,9,1);rect(139,74,4,9,1);
  poly([[101,57],[112,51],[127,51],[135,57],[137,65],[98,65]],1);
  rect(97,58,13,6,3);rect(104,57,8,8,2);floor(78);
  const old=drawBatch2(sceneById("medicine"));
  copy(old,42,32,76,55,8,40,[[43,39],[50,32],[110,32],[118,39],[118,79],[109,86],[50,86],[42,79]]);
  line(8,94,83,94,3);rect(13,95,65,3,1);
 }else if(scene.id==="artifact_delivery"){
  // Berger laboratory: original relic on receiving pedestal, researcher.
  rect(0,14,160,66,1);poly([[0,14],[40,14],[52,26],[52,72],[28,82],[0,82]],0);
  rect(6,22,28,31,1);rect(9,25,22,25,2);rect(11,27,18,21,0);for(let y=29;y<47;y+=5){line(14,y,25,y,2);p(27,y,3);}
  rect(43,17,43,58,0);rect(88,16,64,58,0);rect(153,16,4,60,2);floor(77);
  const old=drawBatch2(sceneById("artifact"));
  copy(old,50,18,61,55,15,24,[[80,19],[103,32],[109,49],[96,66],[79,72],[61,63],[51,47],[58,31]]);
  poly([[24,79],[67,79],[78,88],[68,100],[24,100],[13,88]],0);
  poly([[25,80],[66,80],[74,88],[66,96],[25,96],[17,88]],2);line(25,80,66,80,3);rect(31,87,29,3,1);
  poly([[78,104],[83,83],[96,71],[119,70],[140,77],[154,96],[156,104]],0);
  poly([[84,104],[89,84],[98,76],[120,75],[137,82],[149,104]],2);
  poly([[97,76],[108,88],[121,76],[131,104],[89,104]],1);
  line(88,85,98,77,3);line(121,76,137,82,3);rect(132,89,6,4,3);
  poly([[95,43],[97,30],[105,24],[119,24],[128,30],[132,42],[129,56],[122,67],[111,71],[102,65],[96,56]],0);
  poly([[98,42],[100,32],[107,27],[118,27],[125,32],[128,42],[126,55],[120,64],[110,67],[104,62],[99,54]],2);
  poly([[99,41],[104,33],[112,31],[117,38],[114,47],[115,55],[109,62],[103,56]],3);
  poly([[95,42],[95,31],[102,25],[109,22],[118,22],[127,26],[131,34],[131,41],[125,35],[120,31],[112,33],[104,31],[99,35]],1);
  line(102,27,115,24,3);line(116,25,125,29,2);
  rect(101,42,9,6,1);rect(117,42,9,6,1);rect(103,44,5,2,3);rect(119,44,5,2,3);line(110,44,117,44,1);
  line(113,47,112,52,1);line(108,57,119,57,1);
  poly([[105,65],[120,64],[123,74],[111,82],[101,74]],2);line(106,69,119,68,1);
 }else throw Error("Unknown delivery art "+scene.id);
 return a;
}
