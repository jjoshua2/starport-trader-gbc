/* Local chart geometry and bitplane properties. GPL-2.0-or-later. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "local_chart_raster.h"
#include "local_chart_font.h"

typedef STLocalPoint Point;
typedef STLocalLabel Label;
enum { QUEST=4, TRACKED=8, HOME=16, WIDTH=ST_LOCAL_WIDTH, HEIGHT=ST_LOCAL_HEIGHT };

/* Signed half-open rectangles, independent of the renderer's byte wrap. */
static int fits(int x,int y,int w,const Point *p,int n,const Point *a,int na,
                const Label *l,int nl){
    int i;
    if(x<2 || y<2 || x+w>WIDTH-2 || y+7>HEIGHT-2)return 0;
    for(i=0;i<n;i++){
        int r=(p[i].kind&3)==1 && !(p[i].kind&QUEST)?2:5;
        if(p[i].x+r>=x-1 && p[i].x-r<x+w+1 && p[i].y+r>=y-1 && p[i].y-r<y+8)return 0;
    }
    for(i=0;i<na;i++)
        if(a[i].x>=x-1 && a[i].x<x+w+1 && a[i].y>=y-1 && a[i].y<y+8)return 0;
    for(i=0;i<nl;i++)
        if(l[i].x+l[i].width>x-1 && l[i].x<x+w+1 && l[i].y+7>y-1 && l[i].y<y+8)return 0;
    return 1;
}

static int reference(const Point *p,int n,const Point *a,int na,Label *out){
    int pass,i,side,count=0;
    for(pass=0;pass<4;pass++)for(i=0;i<n && count<(int)ST_RASTER_LABEL_MAX;i++){
        int k=p[i].kind,world=p[i].world,w=label_widths[world],x=p[i].x,y=p[i].y;
        int priority=k&TRACKED?0:k&HOME?1:k&QUEST?2:(k&3)==2?3:4;
        int left=x-w-6,right=x+7;
        int xs[]={x<72?left:right,x<72?right:left,x-w/2,x-w/2};
        int ys[]={y-3,y-3,y-13,y+7};
        if(priority!=pass)continue;
        for(side=0;side<4;side++)if(fits(xs[side],ys[side],w,p,n,a,na,out,count)){
            out[count++]=(Label){xs[side],ys[side],w,world,k&QUEST?3:2};
            break;
        }
    }
    return count;
}

static uint8_t sample(void){
    static uint32_t seed=1234567;
    seed=1664525u*seed+1013904223u;
    return (uint8_t)(seed>>24);
}

static void placement(void){
    static const uint8_t kinds[]={1,2,1|QUEST,2|QUEST,1|QUEST|TRACKED,2|HOME};
    Point p[ST_SYSTEMS],a[ST_RASTER_ARROW_MAX];
    Label want[ST_RASTER_LABEL_MAX],got[ST_RASTER_LABEL_MAX];
    for(int t=0;t<2048;t++){
        int n=t%(ST_SYSTEMS+1),na=t%(ST_RASTER_ARROW_MAX+1),i;
        for(i=0;i<n;i++)p[i]=(Point){sample()%WIDTH,sample()%HEIGHT,kinds[sample()%6],i};
        for(i=0;i<na;i++)a[i]=(Point){sample()%WIDTH,sample()%HEIGHT,0,0};
        int count=reference(p,n,a,na,want);
        assert(st_local_raster_labels(p,n,a,na,got)==count);
        assert(!memcmp(want,got,count*sizeof(Label)));
#ifdef ST_LOCAL_PRECACHE_PREVIEW
        uint8_t pass=0,index=0,side=0,placed=0;
        memset(got,0,sizeof(got));
        for(i=0;!st_local_raster_label_next(p,n,a,na,got,&placed,&pass,&index,&side);i++)
            assert(i<5*(n+1));
        assert(placed==count && !memcmp(want,got,count*sizeof(Label)));
#endif
    }
}

/* Draw one pixel at a time from the original one-bit name masks. */
static void pixel(STLocalStrip *s,int x,int y,int color){
    if(x<0 || x>=WIDTH || y<0 || y>=HEIGHT)return;
    uint8_t *dst=s[y/8].pixels+(x/8)*16+(y%8)*2,bit=128u>>(x%8);
    s[y/8].used[x/8]=1;
    for(int plane=0;plane<2;plane++){
        dst[plane]&=(uint8_t)~bit;
        if(color&(1<<plane))dst[plane]|=bit;
    }
}

static void raster(void){
    const STSystem home={.x=20,.y=20},east={.x=70,.y=20};
    for(int t=0;t<ST_SYSTEMS*16;t++){
        int world=t/16,w=label_widths[world],shift=t%8,ink=2+(t/8)%2;
        int x=shift+8*((142-w-shift)/8),y=2+(t%94),radius=t%ST_RASTER_RING_MAX;
        Label l={x,y,w,world,ink};
        uint8_t ring[ST_RASTER_RING_MAX];
        Point a[ST_RASTER_ARROW_MAX];
        int edge=t/HEIGHT%16;
        Point star={edge<8?edge:WIDTH-1-(edge-8),t%HEIGHT,2|QUEST|TRACKED,0};
        STLocalStrip want[ST_RASTER_ROWS]={0},got;
        st_local_raster_ring(ring,radius);
#ifdef ST_LOCAL_PRECACHE_PREVIEW
        uint8_t sliced[ST_RASTER_RING_MAX],rx=radius;
        for(int i=0;i<=radius;i+=8)
            rx=st_local_raster_ring_slice(sliced+i,radius,rx,i,i+8>radius?radius+1:i+8);
        assert(!memcmp(ring,sliced,radius+1));
#endif
        for(int i=0;i<WIDTH;i++){pixel(want,i,0,1);pixel(want,i,HEIGHT-1,1);}
        for(int dy=-radius;dy<=radius;dy++){
            int dx=0;
            while((dx+1)*(dx+1)+dy*dy<=radius*radius)dx++;
            assert(dx==ring[dy<0?-dy:dy]);
            if(radius){pixel(want,72-dx,52+dy,1);pixel(want,72+dx,52+dy,1);}
        }
        assert(st_local_raster_arrow(&home,&east,a,3,radius)==16);
        for(int i=0;i<=3;i++)for(int j=-i;j<=i;j++)
            pixel(want,74+(radius<16?16:radius)-i,52+j,3);
        /* A tracked star straddling every scanline and both chart edges. */
        for(int i=-5;i<=5;i++)for(int j=-5;j<=5;j++){
            int d=abs(i)+abs(j),r=abs(i)>abs(j)?abs(i):abs(j);
            if(d<=1)pixel(want,star.x+i,star.y+j,2);
            if(r==3 || d==4 || (r==5 && d==5))pixel(want,star.x+i,star.y+j,3);
        }
        for(int r=0;r<7;r++)for(int c=0;c<w;c++)
            if(label_pixels[label_offsets[world]+r*((w+7)/8)+c/8]&(128u>>(c%8)))
                pixel(want,x+c,y+r,ink);
        for(unsigned row=0;row<ST_RASTER_ROWS;row++){
            st_local_raster_strip(&got,row,radius,ring,&star,1,a,16,&l,1);
            assert(!memcmp(&got,&want[row],sizeof(got)));
#ifdef ST_LOCAL_PRECACHE_PREVIEW
            st_local_raster_base(&got,row,radius,ring);
            st_local_raster_arrows(&got,row,a,16);
            st_local_raster_points(&got,row,&star,1);
            for(int i=0;i<8;i+=2)st_local_raster_label_rows(&got,row,&l,i,i+2);
            assert(!memcmp(&got,&want[row],sizeof(got)));
#endif
        }
    }
}

int main(void){
    placement();
    raster();
    puts("PASS: 2048 label layouts, all system names at every bit shift and ink, arrows and all ring radii");
    return 0;
}
