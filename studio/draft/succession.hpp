#pragma once
#include "plants.hpp"

// Successive communities along the exposed ledges. Each shoot, fork and seed
// has a persistent address. All motion can be reconstructed at an audio sample.
namespace succession {
using namespace plants;
constexpr int barkInk=0x453222, straw=0xf1ce89, chalk=0xfff1c8;
inline void prep(cairo_t*c) {
 cairo_save(c);
 cairo_set_antialias(c,CAIRO_ANTIALIAS_GOOD);
 cairo_set_tolerance(c,.12);
 cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
 cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
}

// Arching cane blades form a little gutter. Drops bead, run along the
// recurved tip, release, then fall under gravity through the near field.
inline void catchRain(cairo_t*c,double t) {
 const double a=gate(t,21.6,24.16,29.2,34.17);
 if(a<.001)return;
 for(int j=0;j<4;j++){
  const int k=939+j*113;
  const double h=115+61*rnd(k);
  const double age=ramp(t,21.22+j*.45,24.48+j*.46);
  const double x=42+j*16;
  auto joint=[&](double u) {
    return P{x+u*h*(.21*r(k+7)+u*(.082*wind(t-u*.21,x)+.10)),430.-u*h};
  };
  P p=joint(0);
  for(int i=1;i<=7;i++){
    const double q=i/7.;
    P next=joint(q*age);
    taper(c,p,next,2.6-1.13*q,2.5-1.15*q,barkInk,a);
    segment(c,p+P{.71,0},next+P{.71,0},0xddb168,a,1.21);
    oval(c,next,2.51-1.1*q,1.,straw,a);
    p=next;
    if(i<3)continue;
    const int z=k+i*37,side=(i+j)%2?1:-1;
    const double g=ramp(t,21.2+.35*i+.27*j,22.6+.34*i+.31*j);
    const double span=(43+41*rnd(z))*g;
    const double wave=wind(t-q*.6,x);
    auto midrib=[&](double u) {
      return p+P{u*span*(side*(.97+.06*sin(3*u))+.074*wave),
       span*u*(-1.13+.27*r(z+1)+u*(1.36+.12*wave))};
    };
    auto w=[&](double u){return P{0,span*.084*sin(pi*u)*(1.3-.7*u)};};
    m(c,p);
    for(int n=1;n<=12;n++)l(c,midrib(n/12.)-w(n/12.));
    for(int n=11;n>=0;n--)l(c,midrib(n/12.)+w(n/12.));
    col(c,i%3?0x67643a:0x92804d,a);cairo_fill_preserve(c);
    ink(c,barkInk,a,.55);
    for(int h=-2;h<2;h++){
      m(c,p);
      for(int n=1;n<=12;n++)l(c,midrib(n/12.)+w(n/12.)*(h*.44));
      ink(c,h==-1?chalk:h?straw:barkInk,a*(h==0?.73:.54),.53);
    }
    double phase=fmod(t*(.72+.39*rnd(z+1))+rnd(z),1.);
    double drop=ramp(phase,0,.77);
    double f=std::max(0.,phase-.77);
    P bead=midrib(.48+.52*drop)+P{19*f,1.2+1014*f*f};
    double intensity=a*gate(phase,.0,.24,.84,1.)*gate(t,23.92,24.44,27.15,29.38);
    oval(c,bead,1.99,2.+f*7,0x463929,intensity);
    oval(c,bead+P{.29,-.32},1.59,1.62+f*6,chalk,intensity);
    glow(c,bead,7.6,intensity*.83);
  }
 }
}

// Mycorrhizal threads cross the fissures below three existing root systems.
// A wave of light passes between the plants as the first flower opens.
inline void threads(cairo_t*c,double t){
 const double a=gate(t,34.96,36.45,41.4,46.32);
 if(a<.001)return;
 for(int j=0;j<5;j++) {
  const int z=1249+j*811;
  const double x0=j<2?191.:430.,x1=j<2?90.:192.;
  auto thread=[&](double u){
   return P{x0+(x1-x0)*u,(j<2?430.:444.)+sin(u*pi)*(19+7*j)+
            4*sin(24*u+z)+2.1*sin(56*u+z*.3)+1.06*sin(118*u+j)};
  };
  const double time=t-35.27-.22*j;
  double front=ramp(time,0.,2.38),pulse=(t-37.54)/2.12;
  P p=thread(0);
  for(int i=1;i<=73;i++){
    double u=std::min(i/73.,front);
    if(u<=(i-1)/73.)break;
    P q=thread(u);
    double bright=gate(pulse-u,-.24,-.08,.065,.27);
    segment(c,p+P{0,.83},q+P{0,.83},barkInk,a*.78,1.58);
    segment(c,p,q,chalk,a*(.7+.30*bright),.92+.65*bright);
    if(i%3==0){
     const int seed=43*i+z;
     P start=thread(i/73.);
     double branch=ramp(time,2.38*i/73.,2.38*i/73.+.9);
     const int side=i%2?1:-1;
     P tip=start+P{r(seed)*28,side*(6+21*rnd(seed+5))}*branch;
     P mid=mix(start,tip,.6)+P{branch*4*r(seed+4),0};
     m(c,start);l(c,mid);l(c,tip);m(c,mid);l(c,tip+P{8.*branch,branch*3.*side});
     ink(c,straw,a*(.48+.5*bright)*branch,.81);
     oval(c,tip,1.2,1.,chalk,a*bright*branch);
    }
    p=q;
  }
  if(front<1)glow(c,p,8,a);
  if(pulse>0&&pulse<1)glow(c,thread(pulse),21,a*.91*sin(pulse*pi));
 }
}

// Forking scale trees and tall jointed horsetails precede the pine.
// The leaf scars stay fixed on the bole as successive whorls climb it.
static void crown(cairo_t*c,P p,double length,double angle,double age,
                  double w,int z,int level,double a,double t) {
 const double g=ramp(age,0.,.81);
 if(g<.01)return;
 double bend=.062*wind(t-.27*level,p.x);
 double direction=angle+.093*r(z)+bend;
 P q=p+pol(length*g,direction);
 taper(c,p,q,w,w*.66,barkInk,a);
 taper(c,p+P{.27*w,0},q+P{.25*w,0},w*.51,w*.34,0xb6905d,a);
 if(level>0) {
  for(int side:{-1,1})crown(c,q,length*(.62+.16*rnd(z+7*side)),
    -pi*.5+.79*(angle+.5*pi)+side*(.38+.08*r(z+19)),age-.61-.08*r(z+side),
    w*.61,z*2+side*27,level-1,a,t);
 } else {
  double fan=ramp(age,.35,1.32);
  for(int i=0;i<13;i++){
   double s=(i-6)/6.;
   double len=fan*(17+15*rnd(z+i));
   P tip=q+pol(len,direction+s*(1.01+.15*r(z+i+47)));
   tip.y+=s*s*len*.61;
   blade(c,q,tip,pol(len*.29,direction),.102*len,
       i%3?0x585136:0x817246,a,false);
   if(i%3==0)segment(c,mix(q,tip,.57),tip,straw,a*fan*.84,.42);
  }
 }
}
inline void coalForest(cairo_t*c,double t) {
 double a=gate(t,73.2,78.24,97.19,108.06);
 if(a<.001)return;
 for(int j=0;j<13;j++){
   if(j==0||j==3||j==8)continue;
   int seed=518+j*921;
   bool far=j<6;
   double x=far?1332.+r(seed)*96:19.+(j-6)*29.8+9.7*r(seed+11);
   double height=(far?104:139)+59*r(seed+1);
   double y=far?321.+r(seed+3)*5:369.+.18*x+r(seed+2)*9;
   double age=t-73.37-rnd(seed+9)*9,high=ramp(age,0.,4.53);
   if(high<.003)continue;
   bool club=(j%3==1||j==6||j==9);
   double w=(club?.044:.019)*height*(.48+.52*high);
   double opacity=a*(far?.68:.89)*ramp(age,0.,1.8);
   auto tr=[&](double u) {
    return P{x+height*u*(r(seed+7)*.094+u*(wind(t-u*.36,x)*.022+
        .073*gate(t,91.41,93.1,94.41,96.25))),y-height*u};
   };
   const P root=tr(0.);
   oval(c,root,3.*w,w*.65,barkInk,opacity*.69);
   P p=root;
   for(int i=1;i<=19;i++){
    double u=std::min(i/19.,high);
    if(u<=(i-1.)/19.)break;
    P q=tr(u);
    double width=w*(1.-.54*u);
    taper(c,p,q,width*1.08,width,barkInk,opacity);
    taper(c,p+P{.16*width,0},q+P{.16*width,0},width*.79,width*.79,0x9a7849,opacity);
    segment(c,p+P{.56*width,0},q+P{.56*width,0},straw,.79*opacity,.79);
    if(club) {
     for(int k=-1;k<=1;k++){
      P o=mix(p,q,.43+.2*(k==0))+P{.51*k*width,0};
      double span=(p.y-q.y)*.41;
      m(c,o+P{0,-span});l(c,o+P{width*.25,0});l(c,o+P{0,span});l(c,o-P{width*.25,0});
      cairo_close_path(c);ink(c,barkInk,opacity*.88,.64);
      oval(c,o,.61,.85,straw,opacity);
     }
    } else if(i>2) {
     double reach=height*(.23-.088*u)*ramp(age-u*3.16,.09,1.53);
     for(int k=-3;k<=3;k++){
      double h=reach*(.68+.31*rnd(seed+3*i+k));
      P tip=q+P{h*k*.34,h*(-.58+.26*r(seed+7*i+k))};
      blade(c,q,tip,P{0,h*.29},h*.077,k%3?0x564b27:0x9e8347,opacity,false);
     }
     oval(c,q,width*1.4,.93,chalk,opacity*.72);
    }
    p=q;
   }
   if(club)crown(c,p,.255*height,-pi*.5,age-4.44,.44*w,seed,3,opacity,t);
 }
}

// A miniature forest of sporophytes above an expanding cushion. The
// capsules tilt and shed their contents in a travelling pulse on "sang".
inline void capsules(cairo_t*c,double t){
 const double a=gate(t,119.32,123.1,139.1,143.71)
               +gate(t,147.94,150.44,155.15,163.18);
 if(a<.001)return;
 const double clock=t<145?t-119.32:t-147.94;
 for(int j=0;j<26;j++){
  int seed=977+j*181;
  double x=8.+235*rnd(seed);
  double y=457.-8*sin(.051*x)+6*r(seed+6);
  double age=clock-(t<145?x*.012:2.*rnd(seed+2));
  double w=ramp(age,0.,2.47)*(8.+10*rnd(seed+7));
  if(w<.02)continue;
  P p={x,y};
  oval(c,p,w*1.12,w*.39,0x403823,a*.79);
  for(int i=0;i<16;i++){
   int z=seed*13+29*i;
   double u=r(z+11);
   P start=p+P{u*w,-w*(.35*(1-u*u)+.18*r(z+7))};
   oval(c,start,.22*w,.14*w,i%2?0x655c34:0x8a7942,.92*a);
   oval(c,start-P{0,.10*w},.11*w,.052*w,straw,.86*a);
   if(i%6)continue;
   double f=ramp(age,1.+rnd(z),2.6+rnd(z+5));
   if(f<.005)continue;
   double h=f*(7+18*rnd(z+3)),windage=wind(t+u,x);
   double phase=clock-(t<145?4.81:2.98)-x*.004-.29*rnd(z+8);
   double sing=gate(phase,-.53,.0,.12,.94);
   P end=start+P{h*(.23*r(z+6)+.27*windage+.23*sing),-h};
   m(c,start);bez(c,start+P{0,-.6*h},end-P{.2*h,.08*h},end);
   ink(c,barkInk,a,.87);
   P tip=end+P{f*4.,-f*(1.2+2.6*sing)};
   taper(c,end,tip,1.63*f,.58*f,0xa06926,a);
   segment(c,end,tip,chalk,a,.54);
   if(sing>0)glow(c,tip,9.,sing*a*.93);
   if(phase>0&&phase<2.2)for(int n=0;n<3;n++){
    double k=phase/2.2;
    P spore=tip+P{k*(36+21*r(z+n))+3*sin(5*k+z),-k*(18+57*rnd(z+17*n))};
    oval(c,spore,.92,.77,chalk,a*sin(pi*k));
   }
  }
 }
}

// A small library of leaf sprays. The face and reverse side of each leaf
// pick up different light. The same veins persist as the chlorophyll fades.
struct Rosettes {
 cairo_surface_t* plate[2][8]{};
 Rosettes()=default;
 Rosettes(const Rosettes&)=delete;
 Rosettes &operator=(const Rosettes&)=delete;
 ~Rosettes(){for(auto &season:plate)for(auto im:season)if(im)cairo_surface_destroy(im);}
 cairo_surface_t *get(int z,bool autumn) {
   const int j=z%8;
   auto &im=plate[autumn][j];
   if(im)return im;
   im=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,152,128);
   auto*c=cairo_create(im);
   cairo_scale(c,2,2);cairo_translate(c,38,38);
   prep(c);
   for(int b=0;b<11;b++) {
     int seed=873+j*3551+b*115;
     P tip={22*r(seed),-4-15*rnd(seed+1)+6*r(seed+2)};
     P mid=tip*.62+P{4*r(seed+4),4.+2.*r(seed+5)};
     m(c,{0,0});l(c,mid);l(c,tip);ink(c,barkInk,.94,.82);
     for(int k=0;k<14;k++) {
       int q=seed*11+k*17;
       P p=mix(mid,tip,k/14.)+P{r(q+2)*5.6,r(q+6)*4.6};
       P end=p+pol(5.+3.*rnd(q+1),1.57+1.95*r(q+3));
       double w=1.19+1.4*rnd(q+4);
       P n=norm(end-p);
       P ctrl1=mix(p,end,.39)+n*w*1.54;
       P ctrl2=mix(p,end,.53)+n*w*.91;
       P ctrl3=mix(p,end,.37)-n*w*1.62;
       P ctrl4=mix(p,end,.64)-n*w*.62;
       m(c,p);bez(c,ctrl1,ctrl2,end);bez(c,ctrl4,ctrl3,p);
       int shade=autumn?(b<4?0x733d25:k%3?0xa45b21:0xd69932):
                        (b<4?0x3e4329:k%3?0x666637:0x9b914e);
       col(c,shade,.96);cairo_fill_preserve(c);ink(c,0x392a1f,.82,.46);
       m(c,p);bez(c,ctrl1,ctrl2,end);l(c,p);
       col(c,autumn?0xffce5d:0xebd99d,b>6?.51:.26);cairo_fill(c);
       segment(c,p,mix(p,end,.73),chalk,b>6?.69:.46,.38);
     }
   }
   cairo_restore(c);cairo_destroy(c);
   return im;
 }
};
inline void spray(cairo_t*c,P p,double scale,double theta,int z,double a,double season){
 if(a<.003||scale<.012)return;
 static thread_local Rosettes leaf;
 // Clip on device pixels, outside the rotated stamp. A fractional or
 // rotated clip would rasterize an extra opacity mask per leaf cluster.
 cairo_save(c);
 cairo_matrix_t m;
 cairo_get_matrix(c,&m);
 double x=p.x,y=p.y;
 cairo_user_to_device(c,&x,&y);
 double w=54*scale*std::hypot(m.xx,m.xy),h=54*scale*std::hypot(m.yx,m.yy);
 cairo_identity_matrix(c);
 cairo_rectangle(c,floor(x-w),floor(y-h),ceil(2*w)+2,ceil(2*h)+2);
 cairo_clip(c);cairo_set_matrix(c,&m);
 cairo_translate(c,p.x,p.y);cairo_rotate(c,theta);
 cairo_scale(c,scale*.5,scale*.5);
 auto expose=[&](bool autumn,double opacity) {
  if(opacity<.001)return;
  cairo_set_source_surface(c,leaf.get(z,autumn),-76,-76);
  cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BILINEAR);
  cairo_paint_with_alpha(c,opacity*a);
 };
 expose(false,1.-season);expose(true,season);
 cairo_restore(c);
}

// The birch shows two growing seasons before the snow. The river willow
// survives the flood. Flexible branchlets hang under the leaf load, then
// sweep in the crest and spring back as each sustained "free" resolves.
struct Tree {
 cairo_t*c;double t;P root;double h,born,lean;int seed;bool willow;
 double windAt(double x,double d)const{
   double wave=willow?gate(t,254.1,255.88,257.18,259.27):
                      gate(t,183.02,184.80,185.92,187.55);
   return wind(t-.43*d,x)+wave*(1.95+.76*sin(4.6*t-2*d));
 }
 void pendant(P p,double length,int z,double a,double grow)const{
   P q=p;
   for(int j=1;j<=7;j++){
    double u=j/7.;
    double s=std::min(1.,grow*7.-j+1.);
    if(s<=0.)return;
    double theta=1.57-r(z)*.27-.23*windAt(p.x+8*r(z+1),u)-.14*sin(4*u+t);
    P tip=q+pol(length*s/7.,theta);
    segment(c,q,tip,0x584327,.94*a,.68);
    {
     P end=tip+pol(length*.31*s,theta+((j%2)?.55:-.53));
     blade(c,tip,end,{r(z+j)*2,1.3},length*.044*s,
        (j+z)%3?0x5e5d2d:0xb29e54,a,false);
     segment(c,tip,end,straw,a*.61,.39);
    }
    q=tip;
   }
 }
 void branch(P p,double len,double theta,double age,double w,int z,
             int depth,double a,double leaf,double amber,double shed)const{
   double g=ramp(age,0.,1.68);
   if(g<.004)return;
   double sway=.053*windAt(p.x+5*r(z+6),1-.27*depth);
   double angle=theta+(.68-.17*depth)*sway;
   double curl=.22*r(z+2)+.14*sin(z);
   P q=p+pol(len*g,angle+curl);
   P mid=p+pol(len*g*.55,angle-.41*curl);
   taper(c,p,mid,w,w*.81,barkInk,a);taper(c,mid,q,w*.84,w*.53,barkInk,a);
   segment(c,p,mid,willow?0xad844b:chalk,a*.88,w*.73);
   segment(c,mid,q,willow?0xc5a566:chalk,a*.92,w*.49);
   if(depth){
    for(int side:{-1,1}){
     double child=angle*.81-.19*pi*.5+side*(.43+.21*r(z+7*side));
     branch(q,len*(.66+.15*r(z+31*side)),child,age-1.17-.15*r(z),w*.69,
            z*2+13*side,depth-1,a,leaf,amber,shed);
    }
    return;
   }
   double bloom=ramp(age,1.,3.57);
   double open=ramp(leaf+.26*r(z+1),.04,.88);
   double fall=ramp(shed+.17*r(z+3),.2,.82);
   double op=a*open*(1.-fall);
   double scale=h*(.0043+.00127*r(z+42))*bloom;
   spray(c,q,scale*(willow?.79:1.),angle*.27+.42+sway,z,op,amber);
   if(willow&&op>.01){
    double len=h*(.13+.16*rnd(z+47))*bloom;
    for(int j=-1;j<=1;j+=2)
     pendant(q+P{j*5.*scale,-3.*scale},len*(1.+.28*r(z+j)),z+j*13,
             op,ramp(age,1.01,3.64));
   }
   // A new flush of leaves buds on the branches. Only autumn sends leaves down.
   const bool falling=willow?(t<234.||(t>245.&&t<260.41)):(t<170.9||t>178.6);
   if(falling&&fall>0&&fall<1&&open>0){
    double span=.16*h;
    for(int i=0;i<2;i++){
      int n=z+i*19;
      double u=ramp(fall,.02+.13*rnd(n),.86+.12*rnd(n+2));
      if(!u||u>=1)continue;
      P leafPos=q+P{u*span*(1.83+.6*r(n+3))+.42*span*sin(14*u+n),
                    u*(root.y-q.y)+6*sin(11*u+n)};
      double spin=n+12*u;
      blade(c,leafPos,leafPos+pol(5+.028*h,spin),{0,1.2},2.+1.6*sin(spin),
            i?0xdfaa4d:0xb9622a,a*sin(pi*u),true);
    }
   }
 }
 void draw(double alpha,double leaf,double amber,double shed)const{
  double age=t-born,g=ramp(age,.0,5.96);
  double a=alpha*ramp(age,.0,1.21);
  if(a<.003||g<.002)return;
  auto node=[&](double u){
   return root+P{u*lean+h*u*(.019*sin(7.3*u+seed)+.013*sin(16*u)+
                 .021*u*windAt(root.x,u)),-h*u};
  };
  oval(c,root,h*.128*g,h*.022*g,barkInk,a*.44);
  for(int i=-3;i<=3;i++){
    P tip=root+P{h*.034*i,.018*h*(1.+r(seed+i))}*g;
    taper(c,root,tip,h*.021*g,.22,barkInk,a*.82);
    segment(c,root,tip,straw,a*.64,.64);
  }
  P p=root;
  for(int i=1;i<=14;i++){
    const double u=std::min(i/14.,g);
    if(u<=(i-1.)/14.)break;
    P q=node(u);
    const double w=h*(willow?.031:.023)*(.38+.62*g)*(1.-.83*u);
    taper(c,p,q,w*1.11,w,barkInk,a);
    taper(c,p+P{.21*w,0},q+P{.21*w,0},w*.78,w*.67,willow?0x997047:0xe1c998,a);
    segment(c,p+P{.55*w,0},q+P{.55*w,0},chalk,a*.79,.68);
    int z=seed+i*135;
    for(int j=0;j<5;j++){
      double u=rnd(z+j*11);
      P from=mix(p,q,u)-P{w*.7,0},to=from+P{w*(.43+rnd(z+j)),.86*r(z+j+9)};
      segment(c,from,to,barkInk,a*.82,.49+.46*rnd(z+j*3));
    }
    if(i>=5&&i<14&&i!=8){
     int side=(i+seed)%2?1:-1;
     double theta=-pi*.5+side*(.25+(1-u)*(willow?1.32:.99)+r(z)*.34);
     double len=h*(.084+(1-u)*.151)*(.95+.22*r(z+4));
     double bAge=age-5.96*(.14+.75*u)-rnd(z+1)*.72;
     if(u>=i/14.)branch(q,len,theta,bAge,w*.67,z,i%3==0?1:2,a,leaf,amber,shed);
    }
    p=q;
  }
 }
};
inline void wood(cairo_t*c,double t,bool far) {
 if(t<148.2)return;
 double recovery=gate(t,148.2,154.1,186.48,193.42);
 if(recovery>.002){
  const double winter=gate(t,161.5,166.6,169.12,173.26)+ramp(t,178.6,184.8);
  const double fall=gate(t,167.6,170.2,170.9,172.28)+ramp(t,182.17,187.55);
  const double clear=gate(t,169.57,170.62,171.6,174.98);
  for(int j=0;j<(far?4:3);j++){
   if(j==1)continue;
   int z=3757+132*j;
   double height=(far?131.:141.)+r(z)*56;
   P p=far?P{1381.+r(z+3)*74,325.+r(z+2)*3.}:
           P{196.+r(z+5)*38,405.+r(z+4)*9.};
   Tree{c,t,p,height,149.20+1.21*j,27*r(z+7),z,false}
       .draw(recovery*(far?.69:.85),1-clear,winter,fall);
  }
 }
 if(far)return;
 double willow=gate(t,198.76,204.,224.05,235.)+ramp(t,245.,251.);
 if(willow>.002) {
   bool late=t>240;
   double amber=gate(t,216.6,224.,228.9,236.)+gate(t,247.,251.,258.9,264.);
   double shed=gate(t,221.1,228.8,234.,239.)+gate(t,254.78,258.98,260.41,264.34);
   double bare=gate(t,258.47,259.62,262.,266.37);
   Tree{c,t,{190.,408.},late?121.:153.,late?245.:198.76,late?23.:11.,4131,true}
     .draw(willow*.94,1.-bare,amber,shed);
 }
}

inline void distance(cairo_t*c,double t){
 if(t<73.2||t>193.42)return;
 prep(c);coalForest(c,t);wood(c,t,true);cairo_restore(c);
}
inline void draw(cairo_t*c,double t){
 if(t<21.6)return;
 prep(c);catchRain(c,t);threads(c,t);capsules(c,t);wood(c,t,false);
 cairo_restore(c);
}
}
