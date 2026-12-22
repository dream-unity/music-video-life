#pragma once
#include "common.hpp"

namespace plants {
// Continuous wind field and keyed noise. Each shoot has a constant identity
// as it grows; none of the pen strokes change randomly between frames.
using P=Pt;
constexpr double pi=3.14159265359;
static inline double rnd(unsigned a) {
 a^=a>>16;a*=0x7feb352dU;a^=a>>15;a*=0x846ca68bU;a^=a>>16;
 return double(a)/4294967296.;
}
static inline double r(int a){return rnd(a)*2-1;}
static inline double ramp(double t,double a,double b){double q=std::clamp((t-a)/(b-a),0.,1.);return q*q*(3.-2.*q);}
static inline double gate(double t,double a,double b,double c,double d){return ramp(t,a,b)*(1-ramp(t,c,d));}
static inline P operator+(P a,P b){return {a.x+b.x,a.y+b.y};}
static inline P operator-(P a,P b){return {a.x-b.x,a.y-b.y};}
static inline P operator*(P a,double q){return {a.x*q,a.y*q};}
static inline P mix(P a,P b,double q){return a+(b-a)*q;}
static inline P norm(P v){double k=1./std::max(.001,std::sqrt(v.x*v.x+v.y*v.y));return {-v.y*k,v.x*k};}
static inline P pol(double d,double a){return {d*std::cos(a),d*std::sin(a)};}
static inline void col(cairo_t*c,int rgb,double a){cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);}
static inline void m(cairo_t*c,P a){cairo_move_to(c,a.x,a.y);}
static inline void l(cairo_t*c,P a){cairo_line_to(c,a.x,a.y);}
static inline void bez(cairo_t*c,P a,P b,P d){cairo_curve_to(c,a.x,a.y,b.x,b.y,d.x,d.y);}
static inline void ink(cairo_t*c,int rgb,double a,double w){col(c,rgb,a);cairo_set_line_width(c,w);cairo_stroke(c);}
static inline void segment(cairo_t*c,P a,P b,int rgb,double alpha,double w){m(c,a);l(c,b);ink(c,rgb,alpha,w);}
static inline void oval(cairo_t*c,P p,double w,double h,int rgb,double a){
 if(w<.01||h<.01||a<.01)return;
 m(c,{p.x+w,p.y});bez(c,{p.x+w,p.y+h*1.33},{p.x-w,p.y+h*1.33},{p.x-w,p.y});bez(c,{p.x-w,p.y-h*1.33},{p.x+w,p.y-h*1.33},{p.x+w,p.y});col(c,rgb,a);cairo_fill(c);
}
static inline void glow(cairo_t*c,P p,double rad,double a){
 if(a<.01||rad<.01)return;
 auto *g=cairo_pattern_create_radial(p.x,p.y,0,p.x,p.y,rad);
 cairo_pattern_add_color_stop_rgba(g,0,1,.95,.72,a);
 cairo_pattern_add_color_stop_rgba(g,.36,1,.9,.58,.35*a);
 cairo_pattern_add_color_stop_rgba(g,1,1,.8,.48,0);
 cairo_set_source(c,g);cairo_rectangle(c,p.x-rad,p.y-rad,rad*2,rad*2);cairo_fill(c);cairo_pattern_destroy(g);
}
static inline void taper(cairo_t*c,P a,P b,double w,double d,int rgb,double alpha){
 auto n=norm(b-a);m(c,a+n*w);l(c,b+n*d);l(c,b-n*d);l(c,a-n*w);col(c,rgb,alpha);cairo_fill(c);
}
static inline double wind(double t,double x){
 return .63*sin(t*1.38-.007*x)+.31*sin(2.42*t-.024*x)+.13*cos(t*3.66-.032*x)+.13*sin(t*.74)+.8*gate(t,23,26,27,30);
}
// Each mature plant is inked once at double scale. The image remains
// anchored at the root while the wind bends its crown. Independent
// stems continue to have individual wind delays. Wind is evaluated at
// a fixed canonical maturity time, so seeking and chunking agree.
struct Specimen {
 cairo_surface_t *surface=nullptr;
 ~Specimen(){if(surface)cairo_surface_destroy(surface);}
};
template<class Make>
static void sway(cairo_t*c,int key,P pivot,int w,int h,double bend,double opacity, Make make,int shift=0,int bottom=8){
 static thread_local std::map<int,Specimen> shelf;
 auto &stamp=shelf[key];
 int left=w/2+shift,top=h-bottom;
 if(!stamp.surface){
  stamp.surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,2*w,2*h);
  cairo_t*q=cairo_create(stamp.surface);
  cairo_scale(q,2,2);cairo_translate(q,left,top);
  cairo_set_line_cap(q,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(q,CAIRO_LINE_JOIN_ROUND);
  cairo_set_tolerance(q,.11);
  cairo_set_antialias(q,CAIRO_ANTIALIAS_GOOD);
  make(q);cairo_destroy(q);
 }
 cairo_save(c);
 cairo_rectangle(c,pivot.x-left-fabs(bend)*h-1,pivot.y-top-1,w+fabs(bend)*h*2+2,h+2);
 cairo_clip(c);
 cairo_translate(c,pivot.x,pivot.y);
 cairo_matrix_t transform={.5,0,-.5*bend,.5,0,0};
 cairo_transform(c,&transform);
 cairo_set_source_surface(c,stamp.surface,-2*left,-2*top);
 cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BILINEAR);
 cairo_paint_with_alpha(c,std::clamp(opacity,0.,1.));cairo_restore(c);
}
// A curved blade with one sunlit half, a central rib and a bent tip.
static inline void blade(cairo_t*c,P a,P tip,P bow,double w,int shade,double alpha,bool detail=true){
 P n=norm(tip-a),u=mix(a,tip,.29)+bow,v=mix(a,tip,.73)+bow*.9;
 m(c,a);bez(c,u+n*w,v+n*(w*.62),tip);bez(c,v-n*(.36*w),u-n*w,a);
 col(c,shade,alpha);cairo_fill(c);
 if(w>.72&&detail){
  m(c,a);bez(c,u+n*(w*.8),v+n*(w*.53),tip);bez(c,v,u,a);col(c,0xdec28d,.48*alpha);cairo_fill(c);
  m(c,a);bez(c,u,v,tip);ink(c,0xffe9b6,.60*alpha,.42);
  m(c,a);bez(c,u-n*w,v-n*(.36*w),tip);ink(c,0x372415,.66*alpha,.54);
 }
}
// A small set of original woodcut boughs, drawn at 2x. Needle fans attach
// to real secondary twigs with irregular light and dark lobes.
struct Stamps {
 cairo_surface_t* pad[12];
 Stamps(){
  for(int j=0;j<12;j++){
   auto *surf=pad[j]=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,116,62);
   auto *c=cairo_create(surf);cairo_scale(c,2,2);cairo_translate(c,29,24);
   int z=4481+883*j;double tilt=2*r(z);
   for(int i=0;i<25;i++) {
    int seed=z+i*39;double x=21*r(seed+1);
    double y=-3.-(1.-fabs(x)/21.)*6.+tilt*x/21.+r(seed+2)*2.7;
    P b={x,y};P a={.3*x,.3};P q=mix(a,b,.56)+P{r(seed+4),2.};
    m(c,a);bez(c,q,{x-r(seed+7)*2,y+4},b);ink(c,0x463325,.88,.46+rnd(seed+8)*.25);
    int shade=i<8?0x45301f:i<17?0x5c4931:0x6e5b3e;
    oval(c,b,3.2+rnd(seed+9)*1.5,2.1,shade,.76);
    for(int k=0;k<10;k++){
     double dir=-2.88+k*.28+.2*r(seed+21+k)+x*.009;
     P tip=b+pol(2.8+2.55*rnd(seed+10+k),dir);
     taper(c,b+P{0,1},tip,.6,.075,k%3?shade:0x352819,.92);
    }
    for(int k=0;k<5;k++){
     double dir=-2.7+k*.53+.23*r(seed+k+10);
     auto v=pol(2.4+rnd(seed+4*k)*1.9,dir);
     m(c,b+v*.45);l(c,b+v);
    }
    ink(c,0xf3d9a6,i<11?.29:.64,.4);
   }
   cairo_destroy(c);
  }
 }
 ~Stamps(){for(auto *p:pad)cairo_surface_destroy(p);}
};
static void needles(cairo_t*c,P pos,double sz,double angle,int seed,double alpha){
 if(alpha<.005||sz<.018)return;
 static thread_local Stamps stamps;
 cairo_save(c);cairo_translate(c,pos.x,pos.y);cairo_rotate(c,angle);
 cairo_scale(c,sz*.5,sz*(.38+.27*rnd(seed+7)));
 cairo_set_source_surface(c,stamps.pad[unsigned(seed)%12],-58,-48);
 cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BILINEAR);
 cairo_rectangle(c,-58,-48,116,62);cairo_clip(c);cairo_paint_with_alpha(c,alpha);
 cairo_restore(c);
}
// A segmented, tapering, fissured branch. Growth is measured by distance
// from its origin, so offspring move with the bent parent throughout.
struct Grove {
 cairo_t*c;double t,alpha,size;
 void bark(P a,P b,double w,double w2,int z){
  if(w<.43){segment(c,a,b,0x44301e,alpha,.68);return;}
  P n=norm(b-a);P v=b-a;double d=std::max(.1,std::hypot(v.x,v.y));
  P g=a-v*(std::min(.12,w*.4/d));P k=b+v*std::min(.05,w2*.3/d);
  taper(c,g,k,w,w2,0x382719,alpha);
  if(w<1.1)return;
  taper(c,g+n*(w*.16),k+n*(w2*.14),w*.69,w2*.69,0x806146,alpha*.86);
  if(w>1.45){
   taper(c,g+n*(w*.49),k+n*(w2*.62),w*.22,w2*.18,0xd4bc91,alpha*.78);
   for(int i=0;i<int(w*1.5);i++){
    double h=r(z+i*2)*.84,v0=rnd(z+11*i)*.8,v1=std::min(1.,v0+.22+.4*rnd(z+11*i+2));
    P from=mix(a+n*w*h,b+n*w2*h,v0);
    P to=mix(a+n*w*h,b+n*w2*h,v1);
    auto bend=mix(from,to,.5)+n*(r(z+i+1)*.16*w);
    m(c,from);bez(c,bend,bend,to);
   }
   ink(c,0x281910,alpha*.74,.48);
  }
 }
 // Draw the bole as continuous grain between age-dependent growth rings,
 // with longitudinal fibers clustered in ridges and intermittent scars.
 void trunk(P a,P b,double w,double v,int key,P incoming,P outgoing){
  P d=b-a, n=norm(d), n0=norm(incoming), n1=norm(outgoing);
  a=a-incoming*.037;
  P u=a+incoming*.33, h=b-outgoing*.33;
  auto line=[&](double r0,double r1,double drift){
   m(c,a+n0*(w*r0));
   bez(c,u+n0*(w*(r0+drift)),h+n1*(v*(r1-drift)),b+n1*(v*r1));
  };
  auto fill=[&](double r0,double r1,int color,double opacity){
   auto beg=a+n0*(w*r0);
   line(r0,r0,.07);
   l(c,b+n1*(v*r1));
   bez(c,h+n1*(v*(r1-.045)),u+n0*(w*(r1+.033)),a+n0*(w*r1));
   l(c,beg); col(c,color,opacity*alpha);cairo_fill(c);
  };

  fill(-1.,1.,0x453120,.99);
  fill(-.69,.94,0x80694f,.96);
  fill(.2,.86,0xbb9b76,.58);
  int fibres=std::clamp(int(2.3*w),3,24);
  for(int i=0;i<fibres;i++){
   double f=1.82*(i+.5)/fibres-.91+.09*r(key+i);
   auto edge=f+.16*r(key+100+i);
   line(f,edge,.26*r(key+i*77));
   ink(c,i%3?0x2f2015:0xf5dfb6,alpha*(.16+.46*rnd(key+i*3)),.29+.47*rnd(key+11*i));
  }
  for(int i=0;i<fibres*2;i++){
   double t=rnd(key+99*i),q=1-t;
   P p=a*(q*q*q)+u*(3*q*q*t)+h*(3*q*t*t)+b*(t*t*t);
   p=p+n*(r(key+31*i)*(w*q+v*t)*.86);
   P ridge=d*(.05+.22*rnd(key+32*i));
   m(c,p);bez(c,p+n*.71,p+ridge*.65-n*.59,p+ridge);
   ink(c,i%4?0x241910:0xffebc6,alpha*(.3+.44*rnd(key+i)),.36+.57*rnd(key+i+16));
  }
 }
 void bough(P p,double len,int side,double angle,double w,double age,int z,int depth){
  if(age<=0||len<.7||w<.06)return;
  P q=p;double tilt=.022*wind(t-.27*depth,p.x+q.y*.4)+angle;
  double stop=age*5.;
  for(int i=0;i<5;i++){
   double u=i*.2,f=std::min(1.,stop-i);if(f<=0)break;
   const int key=z+103*i;
   auto direction=[&](int j){
    int k=z+103*j;
    auto v=pol(len*(.19+.055*r(k+4)),tilt+r(k+1)*.28+.5*(.2*j-.3));
    return P{side*v.x,-v.y};
   };
   P v=direction(i),next=q+v*f;
   double h=w*std::pow((1-u),.83);
   double h1=w*std::pow(std::max(.02,1-u-f*.2),.83);
   // Adjacent sections share both the contour normal and tangent. The
   // same axial grain runs out from the bole into the primary limbs.
   if(depth>=1&&h>1.45){
    P in=(v+direction(std::max(0,i-1)))*(.5*f);
    P out=(v+direction(std::min(4,i+1)))*(.5*f);
    trunk(q,next,h,h1,key,in,out);
   }else bark(q,next,h,h1,key);
   q=next;
   if(f<.999)break;
   double growth=ramp(age,u+.2,u+.65);
   if(depth>0 && i>0 && i<4){
    auto right=(i==2 && rnd(key+39)>.6)?-side:side;
    bough(q,len*(.43+.10*r(key+8)),right,tilt*.3+.53+.32*r(key+6),h*.61,
        std::max(0.,(age-u-.2)*1.45),key*5+178,depth-1);
   }
   if(depth>0 && i>0 && i<4 && len>18 && growth>.005){
    double reach=len*(.084+.063*rnd(key+39))*growth;
    P tip=q+pol(reach,-1.57+side*(.42+.55*r(key+1)));
    bark(q,tip,std::max(.41,h*.36)*growth,.15,key+74);
    needles(c,tip,growth*(.29+.19*rnd(key+7))*size,.23*r(key+5),key+8,alpha*.98);
   }
   if(i==4 || (depth==0 && i==2)){
    double sway=wind(t-.16*depth,q.x+q.y*.42);
    double span=std::min(.87,.39+len*.008)*size*(1+.23*r(key));
    needles(c,q,span*growth,side*(-.02-.19*r(key+5))+.032*sway,key,alpha);
    if(i==4&&depth>0)
     needles(c,q+P{-side*8.5,-4.2}*(span*growth),span*.68*growth,.23*r(key+17),key+1,alpha*.92);
   }
  }
 }
 void pine(P p,double height,double age,double lean,int seed,bool hero){
  if(age<=0||alpha<.005)return;
  constexpr int segments=16;
  P root=p;
  double thick=ramp(age,0,1.25);
  if(hero){
   // Place the roots in the rocky shelf. The thin pockets of shadow
   // change with the growth rings, independently of the long cast shadow.
   for(int i=0;i<8;i++){
    P pt=p+P{r(seed+11*i)*18*thick,3.1+3.*r(seed+37*i)};
    oval(c,pt,thick*(4.+8*rnd(seed+17*i)),thick*2.63,0x322418,.45*alpha);
   }
   for(int j=0;j<8;j++){
    auto q=p+P{4.*r(j+41),-5.};double ang=(j%2?1.:-1.);
    for(int k=0;k<7;k++){
     double f=std::clamp(age*6.-.21*j-k,0.,1.);if(f<=0)break;
     auto b=q+P{ang*f*(2.3+3.*rnd(j*8+k)),f*((k==0?6.:1.4)+r(j*65+k)*2.08)};
     bark(q,b,(7-k)*.64*thick,(7-k-f)*.64*thick,139+j*8+k);
     q=b;
    }
   }
  }
  P prev=p;
  auto point=[&](double u,int z){
   double windshift=wind(t+.16*u,p.x+u*82.)*u*u;
   double xo=lean*(1.-std::pow(1-u,2.))+height*(.039*sin(u*8.53)+.022*sin(u*19.5)+r(z)*.013);
   if(hero)xo+=-height*.063*std::sin(std::min(1.,u*2.5)*pi);
   return root+P{xo+height*.007*windshift,-u*height};
  };
  for(int k=1;k<=segments;k++){
   double u=double(k)/segments;
   double f=std::min(1.,age*segments-k+1);if(f<=0)break;
   int z=seed+k*151;
   auto q=mix(prev,point(u,z),f);
   double base=(hero?.032:.022)*height*(.3+.7*thick);
   double w=base*std::pow(1.-(k-1.)/segments,.82);
   double w2=base*std::pow(std::max(.001,1.-u),.82);
   if(hero && k<14){
    auto before=k==1?prev-(q-prev):point(u-.125,z-302);
    auto after=point(u+.0625,z+151);
    trunk(prev,q,w,w+(w2-w)*f,z,(q-before)*(.5*f),(after-prev)*(.5*f));
   } else bark(prev,q,w,w+(w2-w)*f,z);
   if(k>1&&hero&&k%3==2&&w>1.8){
     auto pt=mix(prev,q,.54);oval(c,pt,w*.35,w*.51,0xdec392,.46*alpha);oval(c,pt,w*.29,w*.46,0x352211,.78*alpha);
   }
   if(k>=(hero?5:4)&&f>=.999&&k<segments){
    for(int k2=0;k2<(k%3==0?2:1);k2++){
     int side=(k+k2+seed)%2?1:-1;
     double length=height*(.11+.30*std::pow(1-u,.7))*(1.+.31*r(z+39+k2));
     if(hero&&side>0&&k<8)length*=.57;
     double branchAge=(age-u)*1.84;
     bough(q,length,side,.025+.28*r(z+47+k2)+.20*u,std::max(.6,w*1.36)*.66,branchAge,z+k2*3123,hero?2:height>130?1:0);
    }
   }
   if(k==segments){
     double leaf=ramp(age,1.,1.46);
     needles(c,q,1.07*size*leaf,.03*wind(t,q.x),z,alpha);
     needles(c,q+P{9*leaf,-6*leaf},.69*size*leaf,.08,z+7,alpha);
   }
   prev=q;
  }
 }
};
// A grove of thin tidal trees, in successively different stages of growth.
// The reflections widen to short strokes following each passing ripple.
// A shelf of fissured basalt emerges through the advancing swash. Every
// stratum is keyed to the same rock profile. Its highest points shelter
// the new trees, then disappear into the backwash of the next period.
static void outcrop(cairo_t*c,double t,P o,double w,double h,int key,double life){
 if(life<=.001)return;
 h*=life;
 auto rim=[&](double u){
   double profile=std::pow(std::max(0.,1-u*u),.63);
   return P{o.x+u*w,o.y-h*profile*(.9+.11*std::sin(8*u+key)+.045*sin(30*u+key))};
 };
 for(int j=0;j<29;j++){
  double u=j/14.5-1, v=u+1/14.5;
  P a=rim(u),b=rim(v);
  double z=1-u*u;
  P p={a.x+4*z,o.y+1.};P q={b.x+4*(1-v*v),o.y+1.};
  m(c,a);l(c,b);l(c,q);l(c,p);cairo_close_path(c);
  col(c,j%5==0?0x62482d:j%3==0?0x906f48:0x796344,.92*life);cairo_fill(c);
  int s=key+55*j;
  for(int i=0;i<4;i++){
   double f=i*.25;
   auto x=mix(a,b,f),y=mix(p,q,f);
   m(c,x);l(c,mix(x,y,.32+.68*rnd(s+i)));
   ink(c,i==0?0x352112:0xf6d6a4,life*(.4+.24*rnd(s+i+1)),.47+.6*rnd(s+i+4));
  }
  segment(c,a,b,0x372519,.85*life,1.06);
  segment(c,a+P{0,-.62},b+P{0,-.62},0xffefba,.81*life,.63);
  auto from=mix(a,b,.26);
  for(int i=0;i<4;i++){
    P tip=from+P{r(s+i+25)*6,-life*z*(2+6*rnd(s+12+i))};
    taper(c,from,tip,1.15,.08,i%2?0x624c2e:0x938049,.79*life);
  }
 }
 for(int i=0;i<74;i++){
   int z=key+i*7;
   double u=r(z),jump=fmod(t*.63+rnd(z+243),1.);
   double x=o.x+w*u+5*sin(2*t+u*5);
   double y=o.y+jump*9+1.25*sin(4*t+u*4);
   double len=(1-u*u)*(4+12*rnd(z+8));
   segment(c,{x-len*.5,y},{x+len*.5,y-.4},i%3?0x523b25:0xe8d3a5,
         .68*life*(1-jump),1.2);
   segment(c,{x-len*.5,y-1},{x+len*.5,y-1.3},0xfff2d2,life*(1-jump),.93);
 }
}
// The first "trees" are fans in the sea. Branching colonies calcify
// from the bottom up. Kelp holds to its rock while drag on each ribbon
// trails the current at its own depth.
static void fan(cairo_t*c,double t,P p,double size,double angle,double age,double width,int depth,int key,double a){
 if(age<=0||width<.1)return;
 double u=ramp(age,0,.88),b=angle+.17*r(key+45);
 P q=p+pol(size*u,b);
 taper(c,p,q,width,width*.68,key%4?0x84422a:0x99562f,a);
 segment(c,p+P{width*.36,0},q+P{width*.32,0},0xffdfaa,.81*a,width*.44);
 oval(c,q,width*.7,width*.86,0xebaa61,a);
 if(depth==0){
   auto warm=(.7+.23*sin(2.25*t+key));
   oval(c,q,width*.8,width*.81,0xffefd0,a*warm);
   return;
 }
 for(int i=0;i<2;i++){
   int z=key*3+i;
   double turn=.27+.55*rnd(z+61),tilt=(b+pi*.5)*.67-pi*.5+turn*(i?1:-1);
   fan(c,t,q,size*(.66+.26*rnd(z+13)),tilt,age-.51-.18*rnd(z+39),width*.692,depth-1,z,a);
 }
}
static void kelp(cairo_t*c,double t){
 if(t<62.5||t>=79.3)return;
 double life=gate(t,62.5,65.15,74.2,79.3);
 for(int stand:{0,1}){
   // Leave the centre of the marine plate free for the cephalopods.
   const int seed=290+stand*580;
   double centre=stand?1386.:916.;
   outcrop(c,t,{centre,367},stand?83:50,stand?21:15,seed,life);
   for(int j=0;j<(stand?9:4);j++){
     int z=seed+j*147;
     double start=63.+2.71*rnd(z+1);
     double age=ramp(t,start,start+3+rnd(z+75));
     double length=age*((stand?71:25)+rnd(z+3)*(stand?107:41));
     if(length<.5)continue;
     double x=centre+(stand?54:30)*r(z+2);
     P p={x,354.+3*r(z+3)};
     double phase=r(z+41)*1.22;
     for(int i=1;i<=22;i++){
       double f=i/22.;
       double theta=-1.57+.21*r(z+49)+.233*sin(6*f+phase-t*2.14)+.203*sin(12*f-3.31*t)+.38*f*wind(t-f*.3,x);
       P q=p+pol(length/22,theta);
       double w=(.36+.83*sin(f*pi))*(1.7+.78*sin(14*f+phase+t*2.59));
       taper(c,p,q,w,w*.88,0x444a32,.84*life);
       segment(c,p,q,0xebbf78,.71*life,.57);
       if(i%2==1 && i>2){
         double side=((i/2)%2?1:-1),span=(1-f*.54)*length*.181;
         blade(c,q,q+pol(span,theta+side*(.49+.17*sin(i+1.3*t+phase))),P{-side*span*.24,0},w*1.24,0x67592e,life);
       }
       p=q;
     }
   }
   double age=t-(stand?64.54:63.65);
   fan(c,t,{centre-14.,355},stand?17:11,-1.69,age,stand?5.:3.4,6,seed,life);
   fan(c,t,{centre+18.,354},stand?14:7,-1.09,age-.55,stand?4.:3.1,5,seed+43,life);
 }
}
static void shoal(cairo_t*c,double t,double when,int count,int phase){
 double elapsed=t-when;
 double fade=phase==3?1:1.-ramp(elapsed,10.,16.);
 if(elapsed<=-1.5||fade<=.001)return;
 // The earliest canopy and the last one meet the water. The intervening
 // forests are behind a migrating bank shared with the terrestrial fauna.
 bool tidal=phase==3;
 double reef=ramp(elapsed,-1.5,.89);
 if(tidal){
   outcrop(c,t,{971.,364.},90,24,1205+phase*11,reef);
   outcrop(c,t,{1377.,361.},94,16,102+phase*17,reef);
 }
 for(int i=count-1;i>=0;i--){
  int z=1298+phase*3789+i*276;
  double age=(elapsed-(i%3)*.41-.14*i)*.59;
  if(age<=0)continue;
  bool near=i%2==0;
  double x=(near?965.:1371.)+r(z+1)*(near?48:52);
  if(i==0)x=945.+phase*6.;
  x=std::max(917.,x);
  double y=tidal?(i==0?348.:349.5+3.*r(z+3)):324.5+3.*r(z+3);
  double fullHeight=phase==1?158.:phase==2?157.:149.;
  double h=(i==0||(phase==2&&i==1))?fullHeight:fullHeight*(.29+.53*rnd(z+5));
  double strength=(i==0?.93:.58+.23*rnd(z+6));
  double alpha=fade*ramp(age,0,.72)*strength;
  double width=(12+h*.085)*ramp(age,0,.61);
  oval(c,{x,y+2},width,3,0x473319,.57*alpha);
  for(int k=0;k<15;k++){
    double v=r(z+218+k),offset=v*width,lev=(1-v*v);
    P q{x+offset,y+1+3*(1+r(z+942+k))};
    P q1{x+offset*.74,y-6*lev*rnd(z+292+k)};
    segment(c,q,q1,0x654427,alpha,.77+1.13*lev);
    segment(c,q1,q1+P{3,1.2},0xffe7bc,alpha*.65,.56);
  }
  double sz=.25+h*.0041;
  double bias=11.*r(z+13)+(phase==1?-8.:phase==3?4.:0.);
  double bend=bias+wind(t,x)*2.;
  bool umbrella=phase==2;
  auto tree=[&](cairo_t*cr,double now,double len,double lean,double a){
   Grove g={cr,now,a,sz};
   // Delayed reiteration on a neighbouring leader creates a broad,
   // forked crown rather than a row of equal Christmas trees.
   if(umbrella){
     g.pine({x,y},h*.73,len-.37,lean-29,z+593,false);
     g.pine({x+1,y},h*.82,len-.12,lean+23,z+191,false);
   }
   g.pine({x,y},h,len,lean,z,false);
  };
  if(age<2.99)tree(c,t,age,bend,alpha);
  else{
   double mature=t-(age-2.99)/.59;
   double b=bias+wind(mature,x)*2.;
   sway(c,z,{x,y},242,209,(bend-b)/h,fade,[&](cairo_t*q){
    cairo_translate(q,-x,-y);tree(q,mature,2.99,b,strength);
   },0,12);
  }
  if(!tidal)continue;
  double link=ramp(age,0,1.);
  for(int j=0;j<32;j++){
   double q=j/32.;double len=h*link*rnd(z+48*j)*.23;
   double d=sin(t*2.74+x+j*19.471)*4+r(z+38*j)*10;
   double xx=x+d*q+bend*q+3.*sin(.009*x+t*1.63+12*q);
   double yy=364+q*h*.42*link+rnd(z+j)*1.2;
   segment(c,{xx-len*.39,yy},{xx+len*.50,yy-.3},j%4?0x533e21:0xffefc7,(1-q)*alpha*.66,.57+rnd(z+7*j)*.97);
  }
 }
}
// Common reed: arched culms bend most near the panicle. Side blades
// grow node by node, and the torsion of each seed head trails its stem.
static void cane(cairo_t*c,double t,P base,double high,int seed,double born,double alpha){
 double t0=t-born;
 double age=ramp(t0,0.,4.9);
 if(age<.01||alpha<.005)return;
 double lean=high*r(seed)*.27;
 P last=base;double off=rnd(seed+1)*3.56;
 double w=wind(t+off*.2,base.x);
 auto stalk=[&](double q){
  return base+P{lean*q+(.38*lean+high*.081*wind(t-q*.22,base.x))*q*q*q-.055*high*sin(q*pi+off)*q,-high*q+high*.053*q*q*std::pow(lean/high+w*.34,2)};
 };
 for(int i=1;i<=18;i++){
  double q=std::min(age,i/18.); if(q<=(i-1.)/18)break;
  P next=stalk(q);double width=high*(.0108-.008*q);
  segment(c,last,next,0x3b281a,alpha,width*2.26);
  segment(c,last+P{.35*width,0},next+P{.35*width,0},0xd7b77a,.95*alpha,width*.88);
  if(i%3==0 && i<18 && q>=i/18.){
   int z=seed+359*i;double reach=ramp(t0,1.+q*3.3,2.8+q*3.1);
   double d=high*(.2+.19*rnd(z+5))*reach;
   int side=(i+seed)%2?1:-1;
   P tip=next+P{d*(side*.78+.26*w+.12*sin(3.09*t+i)),d*(r(z+2)*.57+.13+.11*sin(2.6*t+off+i))};
   blade(c,next,tip,P{side*-d*.12,-.53*d},d*.123,0x57442b,alpha);
   oval(c,next,width*1.3,.75,0xf1d9a3,alpha);
   double dew=ramp(t,23,24)*(1.-ramp(t,31,34));
   if(dew && d>12){
    double drip=fmod(t*.76+rnd(z),1.);
    P drop=tip+P{w*drip*1.4,97*pow(std::max(0.,drip-.64),2)};
    glow(c,drop,3.1,alpha*dew*.76);oval(c,drop,.76,1.5,0xffffd2,alpha*dew*(1.-ramp(drip,.8,1)));
   }
  }
  last=next;
 }
 double flower=ramp(t0,4.,6.1);
 if(flower<=0)return;
 double length=high*flower*.214;
 double rot=-pi/2+lean/high*2.3+.43*wind(t-.45,base.x);
 P tip=last+pol(length,rot);
 segment(c,last,tip,0x56351b,alpha,.69);
 for(int j=0;j<26;j++){
  double q=j/26.,h=length*(1-q*.67)*(.42+rnd(seed+11*j)*.31);
  P a=mix(last,tip,q);
  double spread=(j%2?1:-1)*(.22+.77*rnd(seed+9*j))*(1.-.38*q);
  P b=a+pol(h,rot+spread);
  taper(c,a,b,.6,.18,0x66401f,.91*alpha);P start=mix(a,b,.28);
  blade(c,start,b+P{0,.13*h},P{.043*h,0},.55+.035*h,j%4?0xa37e50:0xf3ddad,alpha,false);
  segment(c,b,b+pol(h*.31,rot+spread*1.18),0xe5c391,.58*alpha,.4);
 }
}
// Rootlets emerge from an irregular main root, traced down the stone.
// Their leading edges catch the light first, leaving darker lines behind.
static void rootlet(cairo_t*c,P p,double length,double theta,double width,int z,double age,int depth,double a){
 if(age<=0||length<2||a<.01)return;
 int count=depth?14:8;
 for(int i=0;i<count;i++){
  double q=double(i)/count;
  double advance=std::min(1.,(age-q)*count);
  if(advance<=0)break;
  int key=z+11*i;
  theta+=.39*r(key)+.135*(pi*.5-theta);
  P tip=p+pol(length*advance/count,theta);
  if(tip.y>472||tip.x<-8)break;
  double w=width*(1.-.91*q);
  if(depth>0)segment(c,p+P{0,.95},tip+P{0,.95},0x281704,a*.95,2.2*w+.34);
  segment(c,p,tip,depth==0?0xffe3ae:0xffe8b3,a,std::max(.46,w*1.34));
  if(depth>0)segment(c,p+P{.0,-w*.21},tip+P{.0,-w*.21},0xffffe2,a*.87,w*.63);
  if(depth>0&&advance>=1&&i%3==1){
   int d=((z+i)%2)?1:-1;
   rootlet(c,tip,length*(.29+.22*rnd(key+8)),theta+d*(.67+.33*r(key+3)),w*.55,key*3+469,
      (age-q-1./count)*1.74,depth-1,a*.89);
  }
  if(depth>0 && advance<1){
   glow(c,tip,w*3.+2.,a);oval(c,tip,.73,.73,0xfff0b4,a);
  }
  p=tip;
 }
}
// Fern croziers use a changing spiral at the tip rather than scaling a
// finished frond. Individual pinnae open out along the arched rachis.
static void fern(cairo_t*c,P p,double len,double theta,int z,double age,double a,double t){
 if(age<=0||a<.01)return;
 double g=ramp(age,0,1);
 if(g<.02)return;
 double curve=.69+rnd(z)*.99;
 double side=theta<0?-1:1;
 double strength=wind(t,p.x+z*.68)*.1;
 double offset=r(z+1)*.22;
 const int n=40;
 for(int i=0;i<n;i++){
  double u=i/double(n), q=u*g;
  double turn=std::pow(u,4.)*(1-ramp(age,.37,1.21))*6.95;
  double dir=-pi*.5+theta*.31+(curve*q+turn)*side+q*strength+offset;
  P tip=p+pol(len*g/n,dir);
  segment(c,p,tip,0x4a371f,a,(1.-q)*len*.017+.38);
  if(i%2==0 && i>=4){
   for(int h:{-1,1}){
    double expand=ramp(age,q*.83+.15,q*.83+.49);
    double vane=len*.119*expand*std::pow(sin((.89*q+.11)*pi),.74)*(1+.16*r(i+z+h*79));
    if(vane<.2)continue;
    double angle=dir+h*(1.25-q*.44+.07*r(i+z)+.09*wind(t+q,z+h));
    P a0=mix(p,tip,h==1?.32:.92),end=a0+pol(vane,angle);
    blade(c,a0,end,pol(vane*.18,angle+h*1.31),vane*.21,(i/2+h)%3?0x4e482c:0x837346,a,vane>7.5);
    if(vane>6){
     for(int k=0;k<4;k++){
      P from=mix(a0,end,.12+.19*k);
      m(c,from);l(c,from+pol(vane*.22,angle+.58*h));
     }
     ink(c,0xffeda7,.51*a,.39);
    }
   }
  }
  p=tip;
 }
}
static void moss(cairo_t*c,double t,double a){
 if(a<.001)return;
 for(int j=0;j<37;j++){
  int z=447*j+415;
  double grow=ramp(t,119.+rnd(z)*6.,125.+rnd(z)*4.);
  if(grow<.015)continue;
  double x=4+235*rnd(z+1);
  double y=367.+x*.2+32*rnd(z+2)-9*sin(.068*x);
  double w=(7.+14.*rnd(z+3))*grow;
  P p={x,y};oval(c,p,w*.98,w*.24,0x46331f,a*.44);
  for(int i=0;i<23;i++){
   int s=z*12+i*13;
   P b=p+P{r(s+1)*w,r(s+2)*w*.2};
   double h=w*(.09+.33*rnd(s+4));
   auto top=b+P{h*.17*wind(t,x)+r(s+3)*1.1,-h};
   taper(c,b,top,h*.33,.1,i%3?0x554629:0x726440,a*.93);
   oval(c,top,h*.27,.95,i%3?0x9a8849:0xd6bd7e,a*.82);
   if(i%19==0){
    auto end=top+P{wind(t,x+s)*2.,-h*.91};segment(c,top,end,0x65451f,a,.56);
    oval(c,end,1.,.81,0xd0ab51,a);glow(c,end,2.+5.*gate(t,122,124,127,129),a*(.27+.23*sin(t*2.77+s)));
   }
  }
 }
}
static void lily(cairo_t*c,P root,double height,int z,double a,double age,double t){
 if(age<=0 || a<.005)return;
 double h=height*ramp(age,0,2.8);if(h<1)return;
 double lean=r(z+2)*.34+wind(t,z+root.x)*.093;
 auto center=[&](double f){return root+P{h*f*(lean*f+.065*sin(5*f+r(z))),-h*f};};
 P p=root;
 for(int i=1;i<=9;i++){
  P tip=center(i/9.);
  segment(c,p,tip,0x423020,a,1.5);
  segment(c,p+P{.38,0},tip+P{.38,0},0xb19753,a,.61);
  if(i<7){
   int side=(i+z)%2?1:-1; double len=h*(.51-i*.035);
   P to=p+P{len*side*.86,len*(.04*sin(t*2+i)+r(i+z+776)*.21-.4)};
   blade(c,p,to,{-side*len*.21,-len*.37},len*.18,0x655734,a);
  }
  p=tip;
 }
 double swell=ramp(age,1.9,3.5), opening=ramp(age,2.45,5.1);
 if(swell<=.01)return;
 double sz=height*.245*swell;
 cairo_save(c);cairo_translate(c,p.x,p.y);cairo_rotate(c,lean*.5);
 auto petal=[&](int j,double angle,double depth,bool fore){
  double spread=sin(angle)*opening;
  double d=depth*opening;
  double size=sz*(1+.17*r(z+j+310));
  P tip={size*(1.21*spread+.09*cos(angle)),size*(-1.34+.77*opening+d*.77)};
  P a1={size*(spread*.38-.07),size*(-.7+.57*d)};
  P a2=tip+P{size*(-.32*spread-.08),size*(-.12-opening*.34)};
  double w=size*(.12+.27*opening)*(.88+depth*.23);
  P n=norm(tip);
  m(c,{0,0});bez(c,a1+n*(w*1.1),a2+n*w,tip);
  bez(c,a2-n*(w*.47),a1-n*(w*.98),{0,0});
  col(c,fore?0xffefcc:j%2?0xdaba83:0xf2d9a4,a);cairo_fill_preserve(c);
  ink(c,0x69462a,.91*a,.64);
  for(int i=-1;i<=1;i++) {
   m(c,{0,0});
   bez(c,a1+n*(i*w*.45),a2+n*(i*w*.36),tip);
   ink(c,i==1?0xffffff:0x96642f,a*(i==1?.83:.5),.46);
  }
  for(int i=0;i<6;i++){
   double u=.24+.048*i;
   auto q=a1*(3*(1-u)*(1-u)*u)+a2*(3*(1-u)*u*u)+tip*(u*u*u);
   oval(c,q+n*(w*.33*r(z*3+4*j+i)),.51,.37,0x873914,.72*a);
  }
 };
 for(int j=0;j<4;j++){
  double angle=pi*.55+j*pi*.31+.12*r(z+9);
  petal(j,angle,cos(angle),false);
 }
 for(int j=0;j<6;j++){
  P p=pol(sz*opening*(.72+.45*rnd(z+44*j)),-pi*.5+r(z+j*13)*.46);
  m(c,{0,0});bez(c,p*.22,p+P{-.12*sz,.14*sz},p);ink(c,0x694728,.94*a,.55);
  oval(c,p,1.34*opening,.68*opening,0x9c5121,a);
 }
 for(int j=0;j<3;j++){
  double angle=-1.21+j*1.16+.14*r(z);
  petal(j+4,angle,cos(angle),true);
 }
 glow(c,{0,-sz*.44},sz*1.09,a*opening*.38);
 cairo_restore(c);
}
// The tendril meets the observer and then grows a corolla. The veins
// and the two dusted stamens follow the advancing tip, even in the wind.
static void response(cairo_t*c,double t){
 double blooming=gate(t,37.58,40.1,41.27,44.8);
 if(blooming<.001)return;
 double h=71.+32*ramp(t,37.54,39.66);
 P tip={430+sin(t*.89)*1.71,419-h};
 glow(c,tip,32.,blooming*.69);
 for(int i=0;i<8;i++){
  double span=17.+4.*r(i+342),u=ramp(t,37.56+.117*i,39.14+.134*i);
  double z=-pi/2.+(i-3.5)*.516*u+wind(t,444)*.12;
  double a=blooming*(.75+.2*r(i+355));
  P top=tip+pol(span*u,z),bow=pol(.24*span*u,z+1.66);
  blade(c,tip,top,bow,u*4.86,i%3?0xd99b4a:0xffdda4,a);
  segment(c,tip,mix(tip,top,.7)+bow*.56,0xfff7dc,a,.65);
 }
 for(int k=-3;k<=3;k++){
  double u=ramp(t,39.17,40.34);
  P end=tip+pol(11*u,-1.54+k*.32);
  segment(c,tip,end,0x704c25,blooming,.53);
  oval(c,end,1.54,.85,0xac4b21,blooming);
 }
 for(int i=0;i<27;i++){
  double f=ramp(t,39.9+.58*rnd(i+211),43.8+1.2*rnd(i+11));
  if(f<=0||f>=1)continue;
  P centre=tip+P{(32.+72*rnd(i+302))*f+8*sin(6*f+i)*f,-72*f+f*18*r(i+199)};
  oval(c,centre,1.6,.93,0xffedc7,.94*sin(pi*f));
 }
}
// Every seed case opens along three seams. The departing petals tumble
// in different wind layers. Downwind seedlings inherit the parent's colour.
static void release(cairo_t*c,double t,P p,double h,int z,double age,double a){
 double maturity=ramp(age,6.7,9.25);if(maturity<=0)return;
 double fadeout=1.-ramp(age,14.3,17.8),burst=ramp(age,10.,12.);
 double open=gate(age,7.9,10.6,13.,17.);
 double lean=r(z+2)*.34+wind(t,z+p.x)*.093;
 P top=p+P{h*(lean+.065*sin(5+r(z))),-h};
 int seed=z+233;
 if(fadeout>0){
   // A dried stem takes on the weight of the fruit as petals fall.
   P bend=top+P{maturity*(7.+3*r(z)),maturity*12};
   m(c,p);bez(c,p+P{1,-.58*h},top+P{-8,-11.},bend);
   ink(c,0x64432a,maturity*a*fadeout,1.52);
   for(int j=-1;j<2;j++){
     P q=bend+P{j*(3.+burst*6.),-11.+5.*burst};
     blade(c,bend,q,{j*2.,-.86},2.9,0x95592c,maturity*a*fadeout);
     for(int k=0;k<3;k++)oval(c,mix(bend,q,.28+.27*k),.84,.8,0x4e3319,open*a*(1-burst));
   }
 }
 for(int j=0;j<5;j++){
   int key=seed+j*431;
   double advance=(age-7.45-rnd(key+3)*2.36)/(2.3+.78*rnd(key));
   if(advance>0&&advance<1){
    double roll=advance*10+j,dx=advance*(24+68*rnd(key+1))+8*sin(roll);
    P drop=top+P{dx,h*advance*advance-8*sin(advance*pi)};
    blade(c,drop,drop+pol(9+.3*h*.2,roll*.59),P{0,2.7*sin(roll)},1.7+1.4*cos(roll),0xf7e7bd,a*sin(advance*pi)*.9);
   }
   double flight=(age-10.5-rnd(key+1)*1.7)/2.07;
   if(flight<=0||flight>=1.)continue;
   double run=34+72*rnd(key+4);
   P mote=top+P{flight*run,(h+4)*flight*flight-19*sin(flight*pi)};
   oval(c,mote,1.21,.78,0x583518,a*.93);
   segment(c,mote,mote+P{3,1.5},0xebc48b,a*.84,.72);
 }
}
inline void distance(cairo_t*c,double t){
 if(t<62.5)return;
 cairo_save(c);
 cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
 cairo_set_tolerance(c,.12); cairo_set_antialias(c, CAIRO_ANTIALIAS_GOOD);
 cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 // A different stand of trees rises from each tidal shelf as the refrain returns.
 kelp(c,t);
 shoal(c,t,155.81,6,1);
 shoal(c,t,226.17,8,2);
 shoal(c,t,269.12,9,3);
 cairo_restore(c);
}
inline void draw(cairo_t*c,double t){
 if(t<20.8)return;
 cairo_save(c);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_tolerance(c,.12);
 cairo_set_antialias(c, CAIRO_ANTIALIAS_GOOD);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 response(c,t);
 // The rock remains clear for the returning eagle.
 // The first pine fails in the impact. The next falls as the
 // meltwater undercuts the bank on "loss". A third grows from seed
 // after the flood, differently branched and sheltered from the sea.
 const int generation=t<144.8?0:t<198.76?1:2;
 const double start=generation==0?108.5:generation==1?146.4:214.16;
 const double rate=generation==0?.422:generation==1?.29:.108;
 const double stature=generation==0?289.:generation==1?262.:301.;
 const double incline=generation==0?-75.:generation==1?-34.:-51.;
 const int survivor=generation==0?271:generation==1?679:1711;
 const double grown=ramp(t,start,start+2.4/rate);
 const double age=std::min(2.75,(t-start)*rate);
 const double fall=generation==1?ramp(t,187.13,194.65):0.;
 const double collapse=fall*fall;
 const double a=std::min(1.,grown*4.)*(generation==0?1.-ramp(t,143.1,144.8):
    generation==1?1.-ramp(t,193.46,198.35):1.);
 if(a>.001){
  // Shadows shorten as the light moves across the headland.
  double swing=(ramp(t,114.,120.)*1.65-.83+.13*sin(.23*t))*(1.-collapse);
  for(int j=0;j<52;j++){
   P q={(generation==2?116.:151.)+j*2.98*swing+4.2*r(j),380.+j*.81+r(j*3+41)*3.7};
   double w=a*(.73+.18*j)*(1+.91*r(j+106));
   oval(c,q,w*2.3,w*.65,0x2f2319,a*(.033+.086*std::abs(swing)));
  }
  const P base={generation==2?112.:147.,382.};
  const double full=start+2.75/rate;
  cairo_save(c);
  cairo_translate(c,base.x,base.y);
  cairo_rotate(c,-1.34*collapse);
  cairo_translate(c,-base.x,-base.y);
  if(age<2.75)Grove{c,t,a,1.02}.pine(base,stature,age,incline,survivor,true);
  else sway(c,271+generation,base,492,392,.009*(wind(t,226)-wind(full,226)),a,[&](cairo_t*q){
   cairo_translate(q,-base.x,-base.y);Grove{q,full,1.,1.02}.pine(base,stature,2.75,incline,survivor,true);
  },0,42);
  cairo_restore(c);
 }
 if(t>214){
  auto grove=[&](P p,double h,double start,double rate,double lean,int key){
   double full=start+3./rate;
   if(t<full)Grove{c,t,.67*ramp(t,214,221),.63}.pine(p,h,(t-start)*rate,lean,key,false);
   else sway(c,key,p,277,226,.01*(wind(t,p.x+65)-wind(full,p.x+65)),1,[&](cairo_t*q){
    cairo_translate(q,-p.x,-p.y);Grove{q,full,.67,.63}.pine(p,h,3.,lean,key,false);
   });
  };
  grove({20,371},193,214,.43,-11.,774);
  grove({80,388},120,216,.49,-15.,315);
 }
 const double reeds=gate(t,20.8,24.5,44.5,55.5);
 if(reeds>0)for(int i=0;i<10;i++){
  const int z=304+i*73;
  const double x=221+38*r(z+14);
  cane(c,t,{x,416+.15*(x-216)+11*r(z+7)},67+90*rnd(z+16),z,19.6+1.75*rnd(z+62),reeds*.90);
 }
 const double rooting=gate(t,33.43,35.26,41.,47.);
 if(rooting>0)for(int i=0;i<6;i++){
  double age=(t-33.8-.78*rnd(327*i))*.34;
  rootlet(c,{430,417},66+12*r(112+i),.03+i*.615,2.28,7613+i*472,age,2,rooting);
 }
 if(rooting>0)for(int i=0;i<12;i++){
  int z=347+i*196;
  double age=(t-32.4-1.05*rnd(z))*.276;
  P p=i<6 ? P{192.,399.}:P{90.,373.};
  rootlet(c,p,84+23*r(z+9),.08+(i%6)*.605,2.38+r(z+16)*.5,z,age,2,rooting*.97);
 }
 // The carpet recolonises the burned stone in patches and retreats
 // below the snow line before emerging as meltwater recedes.
 const double moisture=(1.-gate(t,143.,144.3,148.,151.))
                    *(1.-.92*gate(t,168.,178.,183.,193.))
                    *(1.-gate(t,191.,195.62,198.76,205.62));
 const double mossClock=t<148.?t:t<195.62?119.+(t-148.):119.+(t-195.62);
 if(mossClock<129.)moss(c,mossClock,.90*moisture);
 else sway(c,1,{127.,457.},302,136,0,moisture,[](cairo_t*q){
  cairo_translate(q,-127.,-457.);moss(q,129.,.90);
 });
 double f1=gate(t,38.2,44.,76.,92.1);
 double f2=gate(t,120.,124.,143.09,144.71)+gate(t,147.97,153.5,177.,196.);
 double f3=ramp(t,198.7,209.);
 double green=f1+f2+f3;
 if(green>.005)for(int i=0;i<4;i++){
  int z=442+i*134;P p={16.+i*67.,407.+i*9.+r(z)*9};
  for(int j=0;j<6;j++){
   int key=z+j*747;
   double len=(49.+rnd(key+11)*43.)*(f2>0?.76:1.);
   double since=t-(f1>0?38.5:f2>0?(t<145.5?119.7:147.9):198.7);
   double age=(since-1.21*i-3.*rnd(key+7))*.24;
   P point=p+P{r(key+2)*5,0.};
   double opacity=.76+.22*rnd(key+4);
   if(age<1.38)fern(c,point,len,-1.5+.58*j,key,age,green*opacity,t);
   else {
    double full=t-(age-1.38)/.24;
    double ph=point.x+key*.68;
    double bend=.052*(wind(t,ph)-wind(full,ph));
    int dir=(-1.5+.58*j)<0?-1:1;
    sway(c,key+(f1>0?0:f2>0?(t<145.5?10000:15000):20000),point,130,119,bend,green,[&](cairo_t*q){
     cairo_translate(q,-point.x,-point.y);fern(q,point,len,-1.5+.58*j,key,1.38,opacity,full);
    },-dir*33);
   }
  }
 }
 double season=gate(t,53.,59.,77.,86.)+.8*gate(t,124.,129.,143.08,144.39)+ramp(t,209.,222.);
 if(season>.01){
  double since=t-(t<90.?53.:t<160.?124.:209.);
  for(int i=0;i<17;i++){
   int z=3551+139*i;
   double x=9+243.*rnd(z+25);
   double y=416.+x*.10+22.*rnd(z+41);
   double h=41.+41.*rnd(z+3);
   if(t>=209){h*=1.22;if(x>127&&x<201)h*=.63;}
   double age=since-rnd(z+5)*(t>209?19.:7.);
   double fade=(t>100.&&t<160.?.8:1.);
   // Successive cohorts overlap across the final long geological period.
   double opening=1;
   if(age>6.7){
    release(c,t,{x,y},h,z,age,season);
    opening=1-ramp(age,7.4,10.25);
    if(t>=209. && age>13.2){
      double secondAge=age-13.2;
      double shift=std::min(69.,269.-x);
      auto seedAt=P{x+shift,y+3.7};
      double h2=h*(.7+.41*rnd(z+213));
      if(secondAge>6.7)release(c,t,seedAt,h2,z+11,secondAge,season);
      double live=1.-ramp(secondAge,7.5,10.);
      if(live>.001)lily(c,seedAt,h2,z+11,season*live,secondAge,t);
      if(secondAge>18){
       auto younger=P{x+13,y+5*r(z+214)};
       auto h3=h*(.69+.5*rnd(z+214));
       double age3=secondAge-18.;
       if(age3>6.7)release(c,t,younger,h3,z+23,age3,season);
       double young=1.-ramp(age3,7.52,10.18);
       if(young>.001)lily(c,younger,h3,z+23,season*young,age3,t);
       if(age3>14)lily(c,{x+17,y},h*.97,z+56,season,age3-14.,t);
      }
    }
   }
   if(opening<.001)continue;
   double full=t-age+5.1;
   if(age<5.1)lily(c,{x,y},h,z,season*.98,age,t);
   else {
    double bend=.093*(wind(t,z+x)-wind(full,z+x));
    sway(c,z+(t<90?0:t<160?10000:20000),{x,y},int(1.44*h)+18,int(1.42*h)+13,bend,season*opening/fade,[&](cairo_t*q){
     cairo_translate(q,-x,-y);lily(q,{x,y},h,z,fade*.98,5.1,full);
    });
   }
  }
 }
 // Windborne down from the reeds crosses the edge of the frame.
 const double drift=gate(t,59.,62.,72.,78.)+gate(t,124.,126.,134.,142.)+gate(t,221.,225.,273.,276.7);
 if(drift>.01)for(int j=0;j<15;j++){
  double unit=fmod(.056*t+rnd(j+4636),1.);
  P d={12.+unit*(176.+rnd(j+131)*83.)+13.*sin(unit*10+j),388.-unit*224.+23.*sin(t*1.19+j)};
  double a=drift*sin(unit*pi)*(.43+.4*rnd(j+201));
  oval(c,d,1.5,.74,0xffefc1,a);
  glow(c,d,4.,a*.57);
 }
 cairo_restore(c);
}
}
