// Original native artwork. GPL-2.0-or-later.
export function drawBatch4(scene){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H),id=scene.art||scene.id;
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const cap=()=>{rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);};
 const floor=(top)=>{rect(0,top,160,H-top,1);line(0,top,159,top,2);poly([[52,top],[108,top],[144,H],[16,H]],2);poly([[60,top+1],[100,top+1],[126,H],[34,H]],1);line(52,top,17,H-1,3);line(108,top,143,H-1,3);};
 cap();
 if(id==="merchant"){
  // Ornate bazaar stall. Geometric fabric canopy and hanging lights.
  rect(0,14,160,60,1);poly([[0,14],[160,14],[143,33],[17,33]],2);
  for(let x=8;x<160;x+=24){poly([[x,15],[x+16,15],[x+10,29],[x+4,29]],1);line(x+4,29,x+10,29,3);}
  rect(13,31,134,47,0);rect(17,35,126,39,1);
  for(const x of [18,132]){rect(x,35,10,40,2);rect(x+2,38,6,34,1);rect(x+3,40,4,4,3);}
  // Merchant's warm-lit portrait, robed shoulders and headpiece.
  poly([[68,77],[72,55],[89,46],[116,46],[133,55],[141,77]],0);
  poly([[74,76],[80,57],[92,51],[114,51],[128,57],[135,76]],2);
  poly([[90,52],[103,64],[116,52],[124,76],[84,76]],1);
  line(81,58,91,52,3);line(116,52,128,58,3);
  poly([[88,34],[91,25],[103,22],[114,25],[119,34],[116,44],[108,51],[99,50],[92,44]],0);
  poly([[92,34],[95,28],[103,26],[112,28],[115,35],[112,43],[106,48],[99,46],[94,41]],2);
  poly([[94,33],[100,28],[105,29],[107,35],[103,40],[101,45],[96,41]],3);
  poly([[88,31],[91,25],[97,20],[109,20],[116,24],[120,31],[112,31],[105,28],[97,32]],1);
  line(94,24,114,24,3);rect(102,22,4,3,2);
  line(96,35,100,35,0);line(108,35,112,35,0);line(104,36,103,40,1);line(100,43,108,43,1);
  rect(26,48,28,20,0);rect(28,50,24,16,2);rect(31,53,18,10,1);line(34,56,46,56,3);
  floor(78);
  // Counter with a dark inset; gift remains sealed until purchase.
  poly([[23,69],[137,69],[150,83],[10,83]],2);rect(10,83,140,11,1);line(11,83,148,83,3);
  rect(19,86,122,5,0);for(let x=26;x<140;x+=24)rect(x,87,12,2,2);
  if(scene.id==="merchant"){
    poly([[52,66],[57,61],[85,61],[80,66]],3);rect(52,66,28,15,2);
    poly([[80,66],[85,61],[85,76],[80,81]],1);
    rect(64,66,4,15,1);line(52,72,79,72,1);rect(63,61,5,3,1);
    line(60,61,65,58,3);line(65,58,69,61,3);line(69,61,73,58,3);line(73,58,76,61,3);
  }else{
    // Buyer sees already-disclosed fluffy creatures, not a count/size hint.
    for(const [cx,cy,rr] of [[49,73,9],[67,70,11],[84,74,8]]){
      for(let y=cy-rr-1;y<=cy+rr;y++)for(let x=cx-rr-1;x<=cx+rr;x++){
        const dx=x-cx,dy=y-cy,d=dx*dx+dy*dy;
        if(d>rr*rr+2*((x+y)%3))continue;
        let c=d>(rr-2)*(rr-2)?1:dx<2&&dy<1?3:2;
        if(c>1&&(x*3+y)%7===0)c=2;p(x,y,c);
      }
      p(cx-3,cy+1,0);p(cx+3,cy+1,0);p(cx,cy+4,1);
    }
  }
 }else if(id==="skill"){
  // Training simulator: a pilot seat viewed from behind against a
  // large luminous navigation exercise, not a promise of a specific skill.
  rect(0,14,160,62,1);poly([[0,14],[40,14],[53,29],[53,62],[25,76],[0,76]],0);
  poly([[160,14],[120,14],[107,29],[107,62],[135,76],[160,76]],0);
  line(39,15,52,29,2);line(121,15,108,29,2);
  poly([[35,20],[125,20],[135,31],[135,62],[123,73],[37,73],[25,62],[25,31]],2);
  poly([[39,24],[121,24],[130,33],[130,60],[120,69],[40,69],[30,60],[30,33]],0);
  line(39,24,120,24,3);line(30,33,30,59,3);
  // Simulated horizon, concentric course rings and perspective markers.
  for(let y=29;y<66;y++)for(let x=34;x<127;x++){
    const dx=x-80,dy=y-48,q=dx*dx+dy*dy*3;
    if(q>26*26&&q<28*28)p(x,y,2);
    if(q>15*15&&q<17*17)p(x,y,3);
    if((Math.abs(dx)<1&&Math.abs(dy)<13)||(Math.abs(dy)<1&&Math.abs(dx)<18))p(x,y,1);
  }
  for(const [x,y] of [[42,37],[113,38],[47,58],[108,58],[80,32]]){rect(x-1,y,3,1,3);rect(x,y-1,1,3,3);}
  line(36,63,63,53,1);line(124,63,97,53,1);
  floor(75);
  // Headrest and controls in the foreground create a physical training bay.
  poly([[61,96],[61,78],[68,69],[92,69],[99,78],[99,96]],0);
  poly([[65,96],[65,79],[71,72],[89,72],[95,79],[95,96]],2);
  rect(72,76,16,12,1);line(73,76,87,76,3);rect(77,86,6,7,0);
  for(const x of [5,113]){poly([[x,87],[x+6,79],[x+36,79],[x+42,87],[x+42,95],[x,95]],0);rect(x+4,86,34,6,2);for(let k=0;k<4;k++)rect(x+7+k*7,87,3,2,3);}
 }else if(id==="record"){
  // Discreet security records terminal behind a scan gate. Abstract
  // marks are decoration, not actual police data or a new game action.
  rect(0,14,160,58,1);
  poly([[0,14],[36,14],[48,28],[48,69],[26,80],[0,80]],0);
  poly([[160,14],[124,14],[112,28],[112,69],[134,80],[160,80]],0);
  line(36,15,47,28,2);line(124,15,113,28,2);
  for(const x of [8,144]){rect(x,23,8,44,1);rect(x+2,27,4,36,2);rect(x+2,31,4,5,3);rect(x+2,53,4,4,3);}
  poly([[43,27],[52,19],[108,19],[117,27],[117,65],[108,73],[52,73],[43,65]],2);
  rect(48,27,64,37,0);line(48,27,111,27,3);line(48,27,48,63,3);
  // Generic record card with segmented lines and a stylized shield.
  rect(55,32,50,26,1);rect(57,34,46,22,0);
  poly([[62,36],[75,36],[78,40],[76,48],[69,53],[62,48],[60,40]],2);
  poly([[64,39],[73,39],[75,42],[72,48],[69,50],[64,46]],1);
  line(64,44,68,48,3);line(68,48,74,41,3);
  for(let y=37;y<=51;y+=5){rect(82,y,15-(y%3),2,2);p(99,y,3);}
  rect(62,67,36,3,3);floor(75);
  poly([[52,73],[108,73],[127,87],[33,87]],2);rect(33,87,94,9,1);
  rect(44,82,72,3,0);for(let x=47;x<116;x+=8)rect(x,82,5,2,3);
  line(34,87,125,87,3);
 }else throw Error("Unknown batch 4 artwork "+id);
 return a;
}
