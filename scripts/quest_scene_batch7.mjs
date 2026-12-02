// Original native quest artwork. GPL-2.0-or-later.
export function drawBatch7(scene,sceneById,drawBatch2,drawBatch3){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const inside=(q,x,y)=>{let t=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)t=!t;}return t;};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(inside(q,x,y))p(x,y,c);};
 const copy=(src,x0,y0,w,h,dx,dy,mask)=>{for(let y=0;y<h;y++)for(let x=0;x<w;x++){let X=x+x0,Y=y+y0;if(!mask||inside(mask,X,Y))p(x+dx,y+dy,src[Y*W+X]);}};
 rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,5,1);line(0,13,159,13,2);
 const floor=y=>{rect(0,y,160,H-y,1);line(0,y,159,y,2);poly([[52,y],[108,y],[144,H],[16,H]],2);poly([[60,y+1],[100,y+1],[126,H],[34,H]],1);line(52,y,17,H-1,3);line(108,y,143,H-1,3);};
 if(scene.id==="wild_delivery"){
   // Kravat reception alcove, same Wild portrait and disclosed companion.
   rect(0,14,160,H-14,1);poly([[0,14],[56,14],[75,32],[75,75],[0,88]],0);rect(8,21,49,45,2);rect(11,24,43,39,0);
   for(let y=26;y<62;y++)for(let x=13;x<52;x++){let dx=x-33,dy=y-46;if(dx*dx+dy*dy<16*16)p(x,y,1+(Math.floor((y+dx*dx/60)/6)%2));}
   for(const [x,y,w] of [[14,53,8],[24,45,9],[36,51,6],[43,41,8]]){rect(x,y,w,63-y,0);line(x,y,x+w-1,y,2);for(let Y=y+3;Y<62;Y+=5)p(x+2,Y,3);}
   rect(61,20,7,52,2);line(61,20,61,71,3);
   poly([[10,79],[14,65],[24,58],[39,58],[50,66],[57,79]],1);poly([[19,52],[21,43],[29,40],[37,42],[42,51],[39,58],[28,61],[22,57]],2);
   line(23,48,38,48,3);p(27,51,0);p(35,51,0);floor(79);
   const old=drawBatch2(sceneById("wild"));copy(old,79,15,80,65,79,15);
   for(let y=80;y<H;y++)for(let x=79;x<159;x++)p(x,y,old[79*160+x]);rect(75,16,3,62,1);line(75,16,75,78,2);
 }else if(scene.id==="reactor_delivery"){
   // Nix receiving bay: original reactor pixels, Morgan's portrait.
   rect(0,14,160,65,1);poly([[0,14],[40,14],[54,28],[54,72],[26,83],[0,83]],0);
   for(const x of [6,146]){rect(x,22,8,46,2);rect(x+2,25,4,40,1);for(let y=28;y<64;y+=8)rect(x+2,y,4,2,3);}
   rect(20,20,61,57,0);rect(86,18,58,56,0);floor(78);
   const old=drawBatch3(sceneById("reactor"));copy(old,32,20,96,57,4,24,[[40,26],[52,22],[108,22],[120,31],[128,64],[117,73],[43,73],[32,64]]);
   poly([[6,83],[100,83],[113,93],[6,93]],2);line(7,83,99,83,3);
   poly([[90,H],[92,79],[107,68],[128,68],[145,78],[154,H]],0);poly([[95,H],[98,80],[109,74],[127,74],[141,82],[148,H]],2);
   poly([[110,75],[119,85],[128,74],[137,H],[103,H]],1);line(100,82,109,75,3);line(128,75,141,82,3);
   poly([[101,40],[103,29],[111,23],[123,23],[132,29],[136,40],[133,55],[126,65],[116,69],[107,62],[102,52]],0);
   poly([[104,40],[107,32],[114,27],[123,27],[130,33],[132,42],[129,54],[122,63],[115,65],[109,59],[105,50]],2);
   poly([[106,40],[112,31],[119,30],[123,36],[119,44],[120,51],[115,59],[109,54]],3);
   poly([[101,39],[101,30],[107,24],[116,21],[127,22],[133,28],[136,39],[128,34],[121,31],[114,33],[108,31]],1);
   line(108,26,124,25,3);line(108,43,115,43,0);line(123,43,129,43,0);line(120,44,118,50,1);line(114,56,125,56,1);rect(137,88,5,5,3);
 }else if(scene.id==="morgan_laser"){
   // Fictional starship reward on a service cradle.
   rect(0,14,160,62,1);poly([[0,14],[37,14],[49,28],[49,67],[23,77],[0,77]],0);poly([[160,14],[123,14],[111,28],[111,67],[137,77],[160,77]],0);
   line(37,15,48,28,2);line(123,15,112,28,2);for(const x of [8,137]){rect(x,23,15,43,2);rect(x+2,26,11,37,0);for(let y=30;y<61;y+=7)rect(x+4,y,7,2,3);}
   rect(40,19,80,53,0);line(42,21,118,21,1);
   poly([[23,47],[39,35],[102,35],[119,42],[140,44],[140,59],[119,61],[102,68],[39,68],[23,58]],0);
   poly([[27,48],[41,39],[101,39],[117,46],[136,47],[136,56],[117,57],[101,64],[41,64],[27,57]],2);
   poly([[41,39],[101,39],[114,45],[42,45]],3);rect(47,46,53,11,1);rect(101,46,15,12,3);for(const x of [50,64,78,92]){rect(x,44,5,17,0);rect(x+1,45,3,15,2);}
   poly([[29,48],[41,42],[41,61],[29,57]],1);rect(23,49,6,7,3);rect(130,48,6,7,1);
   poly([[42,33],[50,25],[86,25],[95,33]],2);line(50,25,86,25,3);rect(63,28,14,3,3);
   floor(76);poly([[30,68],[130,68],[144,83],[16,83]],2);rect(16,83,128,9,0);rect(20,84,120,6,2);for(let x=25;x<140;x+=18)rect(x,86,8,2,3);
 }else throw Error("Unknown batch 7 artwork "+scene.id);
 return a;
}
