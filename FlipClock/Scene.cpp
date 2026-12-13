// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <new>

namespace nature {
constexpr int W=240,H=135;
constexpr float tau=6.283185307f;
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static uint32_t hash(uint32_t n) {
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; return n^(n>>16);
}

// Tiny panel lettering adapted from ESP32-EnterpriseD.
static void label(uint16_t* buf,int x,int y,const char* s,uint16_t c,int scale=1) {
    static const uint16_t glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        027575,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,057775,075557,075744,075573,075765,074717,072222,
        055557,055552,055775,055255,055222,071247
    };
    for (;*s;s++,x+=4*scale) {
        int n=*s>='0' && *s<='9'?*s-'0':*s>='A' && *s<='Z'?*s-'A'+10:-1;
        if (n<0) continue;
        for (int j=0;j<5*scale;j++) for (int i=0;i<3*scale;i++)
            if (glyphs[n] & (1<<(14-3*(j/scale)-i/scale))) buf[(y+j)*W+x+i]=c;
    }
}

bool Scene::begin(int w,int h) {
    if (w< W/2 || w>2*W || h<H/2 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; clock_=0; theme_=config::InitialTheme%3; edit_=0;
    mode_=config::InitialMode%2;
    update(0);
    return true;
}
void Scene::setTime(uint32_t sec) { clock_=(sec%86400)*1000; }
void Scene::edit() {
    edit_=(edit_+1)%3;
    if (!edit_) setTime(seconds()/60*60);
}
void Scene::advance() {
    uint32_t s=seconds();
    if (edit_==1) setTime(s+3600);
    if (edit_==2) setTime(s/3600*3600+(s/60+1)%60*60+s%60);
}
void Scene::digits(uint32_t s,int* values) const {
    int hour=s/3600;
    if (mode_) hour=(hour+11)%12+1;
    values[0]=hour/10; values[1]=hour%10;
    values[2]=s/600%6; values[3]=s/60%10;
    values[4]=s/10%6; values[5]=s%10;
}
void Scene::update(uint32_t dt) {
    if (!edit_) clock_=(clock_+dt%86400000)%86400000;
    draw();
    if (edit_) {
        label(pixels_.get(),8,5,edit_==1?"SET HOUR":"SET MIN",rgb(255,230,173));
    }
    if (mode_) {
        label(pixels_.get(),edit_?48:8,5,seconds()>=43200?"PM":"AM",rgb(255,230,173));
    }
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

// Rounded strokes in a 32 x 54 coordinate system.
static bool glyph(int n,float x,float y) {
    auto line=[&](float a,float b,float c,float d) {
        float dx=c-a,dy=d-b;
        float f=std::max(0.f,std::min(1.f,((x-a)*dx+(y-b)*dy)/(dx*dx+dy*dy)));
        float u=x-a-f*dx,v=y-b-f*dy;
        return u*u+v*v<12.5f;
    };
    auto loop=[&](float cy) {
        float dx=x-16,dy=(y-cy)*1.13f;
        float d=dx*dx+dy*dy;
        return d>=57 && d<=215;
    };
    float u=x-16, v=y-27;
    switch(n) {
    case 0: {
        float h=std::max(0.f,fabsf(v)-11);
        float d=u*u+h*h;
        return d>56 && d<216;
    }
    case 1:return line(6,14,17,5)||line(17,5,17,49)||line(7,49,26,49);
    case 2:return (y<=16 && loop(16))||line(27,16,25,22)||line(25,22,5,48)||line(5,49,27,49);
    case 3:return ((y<16 || x>15) && y<=27 && loop(16)) ||
                  ((y>38 || x>15) && y>=27 && loop(38)) || line(14,27,20,27);
    case 4:return line(22,5,4,34)||line(4,34,29,34)||line(22,5,22,49);
    case 5:return line(26,5,7,5)||line(7,5,5,26)||line(5,26,14,22)||
                  (loop(35) && (x>14 || y>37))||line(14,48,6,43);
    case 6:return loop(38)||line(5,37,5,22)||line(5,22,9,12)||line(9,12,20,5)||line(20,5,25,6);
    case 7:return line(5,5,27,5)||line(27,5,10,49);
    case 8:return loop(16)||loop(38);
    default:return loop(16)||line(27,16,27,33)||line(27,33,23,43)||line(23,43,14,49)||line(14,49,7,48);
    }
}
void Scene::draw() {
    int now[6],old[6];
    digits(seconds(),now);
    digits((seconds()+86399)%86400,old);
    auto box=[this](int x,int y,int w,int h,uint16_t c) {
        for (int j=y;j<y+h;j++) std::fill_n(pixels_.get()+j*W+x,w,c);
    };
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
        int f=int(hash(x+y*W)%6)+12+std::max(0,22-y);
        pixels_[y*W+x]=rgb(f,f+1,f+3);
    }
    int ms=clock_%1000;
    for (int i=0;i<6;i++) {
        bool small=i>=4;
        int w=small?19:49,h=small?14:40;
        int x0=small?99+(i-4)*22:10+52*i+(i/2)*15;
        int mid=small?116:51;
        box(x0-1,mid-h-1,w+2,h*2+2,0);
        float progress=std::min(1.f,ms/420.f);
        bool changing=old[i]!=now[i] && !edit_ && progress<1;
        float cosine=cosf(progress*tau/2);
        // Fixed rear cards hold the incoming top and outgoing bottom.
        // Project the hinged leaf onto each row with perspective shortening.
        for (int y=-h;y<h;y++) {
            float v=(y+.5f)/h;
            bool leaf=changing && ((v<0 && cosine>0 && v>=-cosine) ||
                                  (v>0 && cosine<0 && v<=-cosine));
            int number=changing && y>=0?old[i]:now[i];
            float depth=0;
            if (leaf) {
                number=cosine>0?old[i]:now[i];
                v/=fabsf(cosine);
                depth=fabsf(v)*sinf(progress*tau/2);
            }
            int shade=(y<0?57:37)+int(12*fabsf(v));
            if (changing && !leaf && y>=0) shade-=16;
            int light=leaf?int(123+126*fabsf(cosine)):y<0?247:207;
            for (int x=0;x<w;x++) {
                float u=(x+.5f-w*.5f)/(w*.5f);
                if (fabsf(u)>.9f && fabsf(v)>.94f) continue;
                float gx=16+u*20/(1+depth*.09f);
                bool ink=glyph(number,gx,27+v*33);
                int l=ink?light:shade;
                uint16_t color=rgb(l-5,l-3,l);
                if ((small || theme_==1) && ink) color=rgb(l,l*2/3,l/4);
                if (theme_==2) color=ink?rgb(21,24,28):rgb(152+l,144+l,122+l);
                pixels_[(mid+y)*W+x0+x]=color;
            }
        }
        box(x0,mid-1,w,small?1:2,0);
        if (!small) {
            for (int x:{x0,x0+w-3}) {
                box(x,mid-5,3,10,rgb(10,11,14));
                box(x+1,mid-4,1,7,rgb(128,125,115));
            }
            if (edit_ && i/2==edit_-1) box(x0,94,w,2,rgb(255,154,56));
        }
    }
    for (int y:{38,60}) glow(119,y,5,ms<650?254:86,ms<650?175:55,42);
    label(pixels_.get(),12,113,"FLIP CLOCK",rgb(191,185,173));
    label(pixels_.get(),208,113,mode_?"12 H":"24 H",rgb(191,185,173));
    for (int i=0;i<60;i++) {
        int x=i<30?9+i*3:143+(i-30)*3;
        box(x,125,2,i%5?2:4,i<=int(seconds()%60)?rgb(238,147,59):rgb(50,53,56));
    }
}
}  // namespace nature
