// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <new>

namespace nature {
constexpr int W=135,H=240;
constexpr float tau=6.283185307f;
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static uint32_t hash(uint32_t n) {
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; return n^(n>>16);
}
bool Scene::begin(int w,int h) {
    if (w< W/2 || w>2*W || h<H/2 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; clock_=0; theme_=config::InitialTheme%3; paused_=false;
    mode_=config::InitialMode%3;
    update(0);
    return true;
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        clock_=(clock_+dt%240000)%240000;
    }
    draw(clock_*.001f,mode_);
}
void Scene::add(int x,int y,int r,int g,int b) {
    if (unsigned(x)>=W || unsigned(y)>=H) return;
    auto& c=pixels_[y*W+x];
    c=rgb((c>>11)*8+r,((c>>5)&63)*4+g,(c&31)*8+b);
}
void Scene::glow(int x,int y,int radius,int r,int g,int b) {
    int rr=radius*radius;
    for (int j=-radius;j<=radius;j++) for (int i=-radius;i<=radius;i++) {
        int f=rr-i*i-j*j;
        if (f<=0) continue;
        int a=f*256/rr;
        a=a*a/256;
        add(x+i,y+j,r*a/256,g*a/256,b*a/256);
    }
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

struct Sphere { float x,y,z; int color; };

void Scene::draw(float t,int mode) {
    constexpr int cx=67,cy=120;
    const int palette[3][3]={
        {0x40dfff,0xbb6aff,0xffac38},
        {0x54ffbb,0x33b8ff,0xd4ff75},
        {0xff6d22,0xff4386,0xffce65}
    };
    float spin=t*tau/8;
    for (int j=0;j<H;j++) for (int i=0;i<W;i++) {
        int d=(i-cx)*(i-cx)+(j-cy)*(j-cy);
        int haze=std::max(0,8400-d)/240+int(hash(i+j*W)%6);
        pixels_[j*W+i]=rgb(haze/3+2,haze/2+3,14+haze);
    }
    for (int i=0;i<130;i++) {
        unsigned h=hash(i+81);
        int l=46+int(30*cosf(i+spin*2));
        glow(h%W,(h>>12)%H,i%14?1:3,l/2,l/2,l);
    }
    glow(cx,cy,57,51,26,66);
    // Draw the far arcs first, then the rotating cluster and near arcs.
    for (int pass=0;pass<2;pass++) {
        for (int ring=0;ring<3;ring++) {
            int color=palette[theme_][ring];
            float a=(ring-1)*.84f+.066f*sinf(spin);
            float ca=cosf(a),sa=sinf(a);
            float major=(ring==1?93.f:71.f)*(mode==1?.86f:1.f);
            float minor=19+6*cosf(spin+ring*2);
            float electron=spin*(ring+3)+ring*2.1f;
            int samples=mode==2?700:620;
            for (int i=0;i<samples;i++) {
                float u=tau*i/samples;
                float sn=sinf(u),cs=cosf(u);
                if ((sn>=0)!=(pass==1)) continue;
                float z=sn*.9f;
                float x=minor*sn,y=major*cs;
                if (mode==2) {
                    unsigned h=hash(317*ring+i);
                    x+=int(h%19)-9+4*sinf(spin*2+i);
                    y+=int((h>>12)%17)-8+5*cosf(spin*2+i);
                }
                int px=cx+int(x*ca-y*sa),py=cy+int(x*sa+y*ca);
                float tail=fmodf(electron-u+tau,tau);
                float v=(mode==2?.29f:.255f)+z*.15f;
                if (tail<1.6f) v+=(1.6f-tail)*.42f;
                int r=int((color>>16)*v),g=int(((color>>8)&255)*v),b=int((color&255)*v);
                add(px,py,r,g,b);
                if (i%2==0) glow(px,py,4,r/6,g/6,b/6);
                if (tail<tau/samples && mode!=2) {
                    glow(px,py,13,r,g,b);
                    glow(px,py,5,255,255,255);
                }
            }
        }
        if (pass) break;
        // A small depth-sorted cluster of illuminated spheres.
        Sphere balls[14];
        int size=mode==1?12:7;
        for (int i=0;i<14;i++) {
            float v=2*(i+.5f)/14-1,theta=i*2.4f+spin;
            float radius=size*1.72f*sqrtf(1-v*v);
            float x=radius*cosf(theta),y=v*size*1.72f;
            balls[i]={cx+x*.93f-y*.36f,cy+y*.93f+x*.36f,radius*sinf(theta),
                      (i%2)?0xff443d:0x649aff};
        }
        std::sort(balls,balls+14,[](const Sphere& a,const Sphere& b){return a.z<b.z;});
        for (const auto& b:balls) {
            for (int y=-size;y<=size;y++) for (int x=-size;x<=size;x++) {
                int q=size*size-x*x-y*y;
                if (q<0) continue;
                int diffuse=int((sqrtf(float(q))*176-54*x-67*y)/size+50+b.z*2);
                int spec=std::max(0,170-((x+size/3)*(x+size/3)+(y+size/3)*(y+size/3))*1200/(size*size));
                int c=b.color;
                pixels_[(int(b.y)+y)*W+int(b.x)+x]=rgb((c>>16)*diffuse/255+spec,
                    ((c>>8)&255)*diffuse/255+spec,(c&255)*diffuse/255+spec);
            }
        }
    }
}
}  // namespace nature
