// Original native quest artwork. GPL-2.0-or-later.
export function drawBatch6(scene){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const cap=()=>{rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);};
 cap();
 if(scene.id==="gemulon_rescued"||scene.id==="gemulon_failed"){
   // Same planetary spaceport skyline before and after the invasion.
   // Warm dawn and lit towers in success; scorched sky, damaged
   // structures and grounded flight in failure. No bodies or new clues.
   const failed=scene.id==="gemulon_failed";
   for(let y=16;y<58;y++)for(let x=0;x<160;x++){
     const dx=x-79,dy=y-47,rr=dx*dx+dy*dy;
     if(rr<28*28){let c=rr>25*25?3:2;if((y+((dx*dx)>>7))%7===0)c=failed?1:3;p(x,y,c);}
     else if((x*71+y*37)%389===0)p(x,y,2);
   }
   poly([[0,56],[16,49],[31,53],[42,44],[60,54],[76,49],[92,57],[110,45],[132,51],[147,43],[160,52],[160,73],[0,73]],1);
   // Landmark central control tower, recurring distinctive antenna.
   poly([[64,70],[64,45],[69,45],[69,39],[75,39],[75,30],[81,30],[81,39],[89,39],[89,45],[94,45],[94,70]],0);
   rect(67,46,24,24,2);rect(71,49,16,21,1);rect(72,40,14,6,2);rect(76,32,4,8,3);
   line(77,22,77,31,2);p(77,22,3);line(68,46,90,46,3);
   const buildings=[[10,49,15],[28,57,11],[43,43,15],[99,51,15],[119,38,14],[139,55,13]];
   for(const [x,y,w] of buildings){rect(x,y,w,70-y,0);rect(x+1,y+2,w-2,69-y,2);line(x+2,y+2,x+w-2,y+2,3);
     for(let Y=y+5;Y<67;Y+=5){rect(x+3,Y,Math.max(2,w-6),2,1);if(!failed||((Y+x)%3===0))p(x+4,Y,3);}
   }
   rect(0,69,160,H-69,1);line(0,69,159,69,2);
   poly([[38,72],[122,72],[150,H],[10,H]],2);poly([[45,73],[115,73],[131,H],[29,H]],1);
   line(38,72,11,H-1,3);line(122,72,149,H-1,3);
   for(let y=78;y<H;y+=8){rect(76,y,8,2,3);}
   if(!failed){
     // Three distant patrol craft, little runway markers and a peaceful
     // arriving transport framed against the sunrise.
     for(const [x,y] of [[15,28],[120,26],[142,37]]){poly([[x-6,y],[x,y-3],[x+7,y],[x,y+2]],2);p(x,y,3);}
     poly([[15,77],[27,70],[42,70],[50,76],[61,80],[46,84],[25,83]],0);
     poly([[19,77],[28,72],[40,72],[45,76],[55,80],[27,80]],3);rect(30,74,8,3,1);
     for(const x of [7,153])for(let y=74;y<H-3;y+=7)rect(x-1,y,3,2,3);
   }else{
     // Broken roofs, dark windows and broken runway lights; no casualties.
     poly([[42,43],[50,45],[45,52],[57,49],[57,43]],1);
     poly([[117,38],[124,41],[119,50],[132,45],[133,38]],0);
     poly([[65,47],[75,49],[70,56],[87,52],[94,47]],0);line(77,22,85,32,1);
     for(const [x,y] of [[16,44],[50,35],[126,27]]){
       for(let k=0;k<4;k++){poly([[x-5-k,y-k*6],[x+2,y-k*6-5],[x+7+k,y-k*6],[x+1,y-k*6+4]],1);}
     }
     for(const [x,y] of [[24,80],[51,88],[110,80],[139,95],[78,93]]){poly([[x-4,y+3],[x-1,y-3],[x+5,y+2]],0);p(x,y,2);}
     line(44,73,59,85,0);line(59,85,46,98,0);
   }
 }else if(scene.id==="compactor"){
   // Installed-looking modular reward on a maintenance cradle, not a
   // different gameplay item. Large ribbed tank with bright connector.
   rect(0,14,160,61,1);poly([[0,14],[39,14],[53,28],[53,67],[27,77],[0,77]],0);
   poly([[160,14],[121,14],[107,28],[107,67],[133,77],[160,77]],0);
   line(39,15,52,28,2);line(121,15,108,28,2);
   for(const x of [8,137]){rect(x,24,15,42,2);rect(x+2,27,11,36,0);for(let y=30;y<61;y+=8){rect(x+4,y,7,2,3);rect(x+4,y+3,5,1,2);}}
   rect(41,20,78,48,0);
   // Broad horizontal cylinder with endcaps, three recessed rings,
   // contrasting central stripe and mounting brackets.
   poly([[32,39],[42,29],[115,29],[128,40],[128,58],[115,69],[42,69],[32,58]],0);
   poly([[36,40],[44,33],[113,33],[124,41],[124,57],[113,65],[44,65],[36,57]],2);
   rect(45,37,68,24,1);rect(45,37,68,5,3);rect(45,55,68,6,2);
   for(const x of [48,70,92]){rect(x,33,8,32,0);rect(x+2,34,4,30,3);rect(x+2,43,4,12,2);}
   poly([[113,37],[121,41],[121,57],[113,61]],1);
   rect(35,45,8,8,3);rect(31,47,5,4,2);
   rect(106,43,10,12,0);rect(108,45,6,8,3);rect(109,47,4,4,1);
   rect(56,24,47,5,2);line(56,24,102,24,3);rect(77,23,7,3,3);
   rect(0,74,160,H-74,1);line(0,74,159,74,2);
   poly([[30,71],[130,71],[144,83],[16,83]],2);
   rect(16,83,128,8,0);rect(20,84,120,5,2);for(let x=26;x<139;x+=18)rect(x,85,8,2,3);
   rect(43,66,11,8,0);rect(106,66,11,8,0);line(43,74,54,74,3);line(106,74,117,74,3);
 }else throw Error("Unknown Gemulon artwork "+scene.id);
 return a;
}
