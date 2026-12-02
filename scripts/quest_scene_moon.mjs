// Original Starport Trader artwork. GPL-2.0-or-later.
export function drawMoon(){
 const W=160,H=64,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let d=2*e;if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const disk=(x,y,rx,ry,c)=>{for(let j=-ry;j<=ry;j++)for(let i=-rx;i<=rx;i++)if(i*i/(rx*rx)+j*j/(ry*ry)<=1)p(x+i,y+j,c);};
 // Star field with a distant illuminated gas giant. The pale bands follow
 // its curved silhouette; the dark right limb remains visible in relief.
 for(const [x,y,c] of [[7,8,2],[19,20,1],[29,4,3],[38,13,1],[53,7,2],[63,27,1],[76,15,3],[83,3,1],[92,28,2],[148,6,2],[151,23,3],[12,32,2],[44,29,2],[70,5,1],[4,25,1],[139,34,1]])p(x,y,c);
 for(const [x,y] of [[29,4],[76,15],[151,23]]){p(x-1,y,1);p(x+1,y,1);p(x,y-1,1);p(x,y+1,1);}
 for(let y=0;y<40;y++)for(let x=85;x<151;x++){
    const dx=x-118,dy=y-19;
    if(dx*dx+dy*dy>25*25)continue;
    let col=1;
    if(dx<10-Math.floor(dy*dy/85)){
       const curve=y+Math.floor(dx*dx/135)+Math.floor(dx/8);
       col=curve%12<4?3:2;
       if((curve%12===4||curve%12===11)&&((x+y)&1))col=3;
    }
    if(dx*dx+dy*dy>24*24&&dx<1)col=3;
    p(x,y,col);
 }
 // Distant ridgeline, then two overlapping lunar ridges, then the
 // landing terrace. Change palette precisely at the lower ridge horizon.
 poly([[0,40],[0,35],[12,29],[23,34],[36,26],[43,31],[53,34],[65,31],[77,38],[98,32],[110,35],[123,31],[141,36],[159,29],[160,40]],1);
 poly([[0,40],[14,36],[27,39],[48,32],[57,35],[73,40],[91,36],[110,40],[128,36],[146,38],[160,35],[160,40]],2);
 line(0,39,159,39,1);
 rect(0,40,160,24,1);
 poly([[0,40],[24,40],[47,45],[73,42],[92,45],[117,40],[160,40],[160,54],[139,50],[108,53],[82,48],[56,52],[28,47],[0,51]],2);
 poly([[0,54],[19,50],[39,54],[63,50],[79,54],[104,52],[132,56],[160,49],[160,64],[0,64]],0);
 // Landing pad and small ship left, illuminated habitat and connected
 // dome right. Dark outlines separate forms from the landscape.
 poly([[8,52],[54,52],[68,60],[0,60]],2);line(8,52,54,52,3);
 line(4,59,66,59,1);line(24,53,18,57,3);line(37,53,43,57,3);
 poly([[13,50],[22,43],[36,43],[50,49],[55,52],[44,54],[19,54],[9,52]],0);
 poly([[15,50],[24,44],[35,44],[48,50],[41,51],[21,51]],2);
 line(23,44,34,44,3);line(15,50,47,50,3);rect(26,46,10,2,1);rect(29,46,5,1,3);
 rect(18,52,6,2,1);rect(39,52,6,2,1);
 // Domes with stepped rim highlights, low pressure corridor, antenna.
 rect(90,51,53,7,0);rect(91,52,51,4,2);
 disk(111,50,19,11,0);disk(110,49,17,10,2);
 for(let y=40;y<=50;y++)for(let x=94;x<=126;x++){
   const dx=x-110,dy=y-49;if(dx*dx/256+dy*dy/81>1)continue;
   if(dx<0&&dy<0&&((dx*dx/196+dy*dy/49>0.84)||((x+y)%5===0)))p(x,y,3);
 }
 line(95,50,125,50,3);line(110,40,110,50,1);
 for(const x of [98,104,116,122])rect(x,52,3,2,3);
 poly([[128,52],[128,47],[131,44],[138,44],[142,47],[142,52]],2);line(131,44,138,44,3);rect(132,47,7,3,1);p(135,48,3);
 rect(145,48,5,7,0);line(147,48,147,41,1);line(144,42,150,42,3);p(147,40,3);
 line(87,57,146,57,2);line(91,58,141,58,1);
 // Foreground rocks and rim-lit craters, with restrained texture.
 for(const [x,y,w,h] of [[6,62,5,2],[75,57,8,3],[80,62,4,2],[151,61,7,2],[57,63,4,1],[67,48,4,1]]){poly([[x,y],[x+2,y-h],[x+w-2,y-h],[x+w,y]],1);line(x+2,y-h,x+w-2,y-h,2);}
 for(const [x,y] of [[2,42],[17,46],[62,46],[69,48],[78,45],[85,47],[145,45],[155,46],[12,61],[31,62],[50,61],[103,60],[123,62],[137,60]])p(x,y,2);
 return a;
}
