// Original native reward artwork. GPL-2.0-or-later.
export function drawBatch9(scene){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);
 // Architectural shell and perspective floor shared across installation scenes.
 function bay(){
   rect(0,14,160,65,1);poly([[0,14],[39,14],[52,30],[52,70],[24,85],[0,85]],0);
   poly([[160,14],[121,14],[108,30],[108,70],[136,85],[160,85]],0);
   line(39,15,51,30,2);line(121,15,109,30,2);rect(47,18,66,57,0);
   for(const x of [7,137]){rect(x,25,16,44,2);rect(x+2,28,12,37,1);for(let y=32;y<63;y+=8){rect(x+4,y,8,2,3);rect(x+4,y+3,6,1,0);}}
   rect(0,78,160,H-78,1);line(0,78,159,78,2);poly([[43,78],[117,78],[145,H],[15,H]],2);poly([[51,79],[109,79],[130,H],[30,H]],1);line(43,78,16,H-1,3);line(117,78,144,H-1,3);
 }
 if(scene.id==="lightning_shield"){
   bay();
   // Large hexagonal emitter held in a testing cradle, surrounded by
   // an illustrated energy field. No additional game stats or action.
   poly([[39,32],[61,20],[99,20],[121,32],[131,53],[121,74],[99,84],[61,84],[39,74],[29,53]],1);
   poly([[42,35],[62,24],[98,24],[118,35],[127,53],[118,71],[98,81],[62,81],[42,71],[33,53]],3);
   poly([[46,37],[64,28],[96,28],[114,37],[122,53],[114,69],[96,77],[64,77],[46,69],[38,53]],0);
   poly([[51,41],[70,31],[90,31],[109,41],[114,56],[103,69],[80,75],[57,69],[46,56]],2);
   poly([[55,43],[71,35],[89,35],[105,43],[109,55],[100,65],[80,70],[60,65],[51,55]],1);
   // Insignia and luminous lightning pattern inside the fictional module.
   poly([[85,39],[72,54],[82,54],[76,66],[96,49],[85,49],[90,39]],3);
   line(51,41,70,31,3);line(90,31,109,41,3);
   for(const [x,y,X,Y] of [[39,32,51,41],[121,32,109,41],[39,74,57,69],[121,74,103,69]]){line(x,y,X,Y,2);p(x+1,y,3);}
   rect(68,84,24,4,0);rect(63,88,34,4,2);line(63,88,96,88,3);rect(59,92,42,3,1);
 }else if(scene.id==="hull_upgrade"){
   bay();
   // Heavy armor panels on a shipyard assembly stand. A double-rimmed
   // cutaway communicates strengthened hull without implying ship type.
   poly([[22,46],[39,31],[73,26],[117,30],[139,44],[145,56],[133,68],[103,75],[54,74],[27,62]],0);
   poly([[26,47],[41,35],[73,30],[116,34],[135,46],[140,55],[130,65],[102,71],[55,70],[31,60]],2);
   poly([[33,47],[46,38],[74,34],[114,38],[130,48],[135,54],[126,62],[101,67],[56,66],[36,58]],1);
   poly([[41,46],[54,40],[75,38],[112,42],[122,49],[121,58],[100,62],[60,62],[43,55]],0);
   line(41,35,73,30,3);line(73,30,116,34,3);line(116,34,135,46,3);
   line(36,58,56,66,3);line(56,66,101,67,3);line(101,67,126,62,3);
   for(const [x,y] of [[42,43],[57,35],[81,34],[109,38],[129,49],[43,60],[72,68],[103,66],[124,60]]){rect(x,y,3,2,3);}
   // Lift brackets and workshop arms framing the reinforcement.
   rect(28,72,11,12,0);rect(29,73,9,9,2);rect(121,72,11,12,0);rect(122,73,9,9,2);
   line(9,25,40,18,3);line(40,18,59,31,2);rect(53,29,9,4,3);
   line(151,25,120,18,3);line(120,18,101,31,2);rect(98,29,9,4,3);
   rect(59,84,42,4,2);for(let x=63;x<100;x+=9)rect(x,85,4,2,3);
 }else if(scene.id==="lottery"){
   // Bright prize counter. Original fixed prize, no invented betting UI.
   rect(0,14,160,65,1);poly([[0,14],[160,14],[144,30],[16,30]],2);
   for(let x=6;x<155;x+=20){poly([[x,15],[x+13,15],[x+9,27],[x+3,27]],1);line(x+3,27,x+9,27,3);}
   rect(11,31,138,45,0);rect(16,34,128,38,1);
   // Gold medal-like prize display with star and separate tokens.
   for(let y=24;y<78;y++)for(let x=45;x<115;x++){let dx=x-80,dy=y-50,d=dx*dx+dy*dy;if(d<27*27)p(x,y,d>25*25?0:d>22*22?3:d>19*19?2:1);}
   poly([[80,32],[85,43],[98,45],[88,53],[91,66],[80,58],[69,66],[72,53],[62,45],[75,43]],3);
   line(80,33,84,44,2);line(88,53,91,65,2);
   for(const [x,y] of [[20,45],[32,63],[127,46],[137,60]]){rect(x,y-4,1,9,3);rect(x-4,y,9,1,3);p(x+2,y+2,2);}
   poly([[18,75],[142,75],[154,86],[6,86]],2);rect(6,86,148,13,1);line(6,86,153,86,3);
   for(const [x,y] of [[36,79],[46,81],[116,79],[124,82]]){rect(x-6,y-2,12,4,0);rect(x-5,y-2,10,2,3);line(x-4,y+1,x+4,y+1,2);}
   rect(25,90,110,4,0);for(let x=31;x<130;x+=16)rect(x,91,8,2,2);
 }else throw Error("Unknown reward "+scene.id);
 return a;
}
