// Original native quest conclusion art. GPL-2.0-or-later.
export function drawBatch10(scene,drawExperiment,drawMoon){
 const W=160,H=(16-scene.rows.length)*8,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){let [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const disk=(x,y,rx,ry,c)=>{for(let j=-ry;j<=ry;j++)for(let i=-rx;i<=rx;i++)if(i*i/(rx*rx)+j*j/(ry*ry)<=1)p(x+i,y+j,c);};
 if(scene.id==="moon_claim" || scene.id==="moon"){
   // Same gas giant, ridge silhouettes, habitat and landing ship as the
   // purchase offer, now with a larger foreground terrace.
   const old=drawMoon();for(let y=0;y<64;y++)for(let x=0;x<160;x++)p(x,y+16,old[y*160+x]);
   if(scene.id==="moon"){
     // Match the current story header without changing the claim scene.
     rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);
     rect(0,8,160,6,1);line(0,14,159,14,2);
   }
   for(const [x,y] of [[8,11],[31,13],[68,12],[121,10],[145,5],[155,13]])p(x,y,2);
   rect(0,80,160,H-80,1);
   poly([[0,80],[25,83],[47,79],[69,87],[98,82],[126,84],[159,79],[160,H],[0,H]],2);
   poly([[0,93],[19,89],[41,94],[66,89],[85,92],[109,89],[137,94],[160,88],[160,H],[0,H]],0);
   poly([[49,77],[85,77],[118,H],[26,H]],2);
   poly([[55,78],[80,78],[104,H],[40,H]],1);
   line(49,77,27,H-1,3);line(85,77,117,H-1,3);
   for(let y=82;y<H;y+=6){rect(65,y,5,1,3);}
   for(const [x,y,rx,ry] of [[8,88,7,2],[144,88,10,3],[12,100,10,3],[136,100,8,2]]){disk(x,y,rx,ry,1);line(x-rx+2,y-ry,x+rx-2,y-ry,3);}
 }else{
   const old=drawExperiment();for(let y=0;y<Math.min(H,96);y++)for(let x=0;x<160;x++)p(x,y,old[y*160+x]);
   if(scene.id==="experiment_stopped"){
     // Apparatus powered down; portable singularity in a containment
     // cradle, in the familiar laboratory rather than a new location.
     rect(48,19,64,50,0);
     for(let y=20;y<68;y++)for(let x=50;x<110;x++){let dx=x-80,dy=y-44,q=dx*dx+dy*dy;if(q>22*22&&q<25*25)p(x,y,1);if(q>18*18&&q<20*20)p(x,y,2);}
     rect(67,64,26,5,2);line(67,64,92,64,3);
     poly([[66,39],[72,33],[88,33],[94,39],[94,56],[88,62],[72,62],[66,56]],2);
     poly([[69,40],[74,36],[86,36],[91,40],[91,55],[86,59],[74,59],[69,55]],1);
     disk(80,47,10,10,3);disk(80,47,7,7,2);disk(80,47,4,4,0);
     line(70,39,76,34,3);line(84,60,91,54,3);rect(77,62,6,2,3);
     for(const x of [50,105]){rect(x,24,4,3,1);rect(x,61,4,3,1);}
   }else if(scene.id==="experiment_failed"){
     rect(48,16,64,62,0);
     poly([[65,16],[79,27],[73,34],[92,43],[82,52],[102,66],[96,77],[77,68],[79,57],[60,48],[69,39],[54,29]],1);
     poly([[68,17],[75,29],[70,35],[87,43],[77,52],[98,67],[94,75],[85,65],[86,57],[65,47],[73,38],[59,29]],3);
     line(73,32,54,45,2);line(54,45,49,62,2);line(87,43,111,35,3);line(111,35,123,42,2);
     line(81,54,61,61,3);line(61,61,47,76,2);line(97,66,116,70,3);line(116,70,132,63,2);
     for(const [x,y] of [[44,36],[53,21],[100,23],[119,54],[105,78],[59,76],[28,49],[139,34]]){p(x,y,3);p(x+1,y+1,2);}
     rect(10,30,12,32,0);rect(138,30,12,32,0);for(let y=32;y<60;y+=7){rect(12,y,7,2,1);rect(140,y,7,2,1);}
     for(let y=96;y<H;y++)for(let x=0;x<W;x++)p(x,y,old[95*W+x]);
     line(60,82,76,92,0);line(76,92,66,H-1,0);line(60,82,76,90,2);
   }else throw Error("Unknown experiment outcome "+scene.id);
 }
 return a;
}
