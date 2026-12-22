#pragma once
#include "plants.hpp"

// Four coastal tree architectures and two smaller communities. All clocks
// run on the original recording. A branch carries its own child nodes from
// germination to leaf fall, independent of the order frames are requested.
namespace botany {
using namespace plants;
enum Kind { FAN, MAGNOLIA, MAPLE, ACACIA };
constexpr int sepia=0x362524, light=0xffdfa2;
inline int blend(int a,int b,double u) {
 int v=0;
 for(int i=0;i<=16;i+=8)v|=(int(((a>>i)&255)*(1-u)+((b>>i)&255)*u+.5)<<i);
 return v;
}
inline void leaf(cairo_t*c,Kind kind,P p,double ang,double len,int tone,int key,double a){
 if(len<.25)return;
 P tip=p+pol(len,ang), bend=pol(len*.15*r(key),ang+1.57);
 if(kind==MAGNOLIA||kind==ACACIA){
   blade(c,p,tip,bend,len*(kind==MAGNOLIA?.38:.118),tone,a);
   for(int d:{-1,1})for(int j=0;j<3;j++){
     P q=mix(p,tip,.17+.19*j)+bend*.66;
     m(c,q);l(c,q+pol(len*.24,ang+d*(kind==MAGNOLIA?.87:.39)));
   }
   ink(c,light,.68*a,.36);
   return;
 }
 // Fan leaves have a divided blade with fine veins fanning from the stalk.
 // Maple has five deep sinuses. Both lobes and teeth persist through autumn.
 auto pos=[&](int i) {
   double u=(i-10)*.1;
   double scale=kind==FAN?(i==10?.66:1.-.09*u*u-.068*(i%2)) :
      (1.-.34*std::abs(u))*(i%4==0?.47:i%4==2?1.:.73);
   return p+pol(len*scale,ang+u*(kind==FAN?.75:1.39)+r(key+i)*.036);
 };
 m(c,p);for(int i=0;i<=20;i++)l(c,pos(i));cairo_close_path(c);col(c,tone,a);cairo_fill_preserve(c);ink(c,sepia,.8*a,.43);
 for(int i=2;i<20;i+=kind==FAN?2:4){m(c,p);l(c,pos(i));}
 ink(c,light,.68*a,.42);
}
// Cache only the tiny rosettes at the tips of live branches. Each twig is
// drawn several times on a rising spiral, with older leaves below the new.
struct Sprays {
 cairo_surface_t* tiles[4][8][2]{};
 ~Sprays(){for(auto&set:tiles)for(auto&pair:set)for(auto&s:pair)if(s)cairo_surface_destroy(s);}
 cairo_surface_t* get(Kind k,int n,int bronze){
   auto&im=tiles[k][n][bronze];
   if(im)return im;
   im=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,132,114);
   auto*c=cairo_create(im);cairo_scale(c,2,2);cairo_translate(c,33,39);
   int id=k*372+n*47;
   int dark[]={0x38422a,0x1f3a33,0x353d2d,0x294338};
   int pale[]={0xb9b361,0x8a9c68,0x99a052,0xa4a579};
   for(int j=0;j<32;j++){
     int z=id+j*1297;
     double angle=-1.57+1.96*r(z), len=7+12*rnd(z+1);
     P node=pol(len,angle);
     m(c,{0,0});bez(c,node*.28+P{2.,1.8},node*.68,node);ink(c,sepia,.88,.63);
     double shed=std::clamp(.34-.02*node.y+.29*r(z+8),0.,1.);
     int color=bronze?blend(k==MAPLE?0x842a1d:0x925121,k==MAPLE?0xf99233:0xffdb66,shed):blend(dark[k],pale[k],shed);
     leaf(c,k,node,angle+.66*r(z+3),5.+6.9*rnd(z+4),color,z,.98);
   }
   cairo_destroy(c);return im;
 }
};
inline void spray(cairo_t*c,P p,Kind k,int z,double factor,double angle,double a,double fall){
 if(factor<.04||a<.002)return;
 static thread_local Sprays s;
 cairo_save(c);cairo_translate(c,p.x,p.y);
 // Clip before rotation so the rasteriser uses a rectangular scissor.
 cairo_rectangle(c,-46*factor,-50*factor,92*factor,87*factor);
 cairo_clip(c);cairo_rotate(c,angle);
 cairo_scale(c,.5*factor,.5*factor);

 auto layer=[&](int stage,double alpha){
   if(alpha<.001)return;
   cairo_set_source_surface(c,s.get(k,(unsigned(z)>>2)%8,stage),-66,-78);
   cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BILINEAR);
   cairo_paint_with_alpha(c,alpha);
 };
 layer(0,a*(1-fall*fall));layer(1,a*fall);
 cairo_restore(c);
}
// The bracts open first, exposing the centre, after which a red cone
// develops. Acacia produces a pendant of fine golden florets instead.
inline void bloom(cairo_t*c,P p,Kind k,int z,double age,double sz,double a){
 if(age<=0||age>9)return;
 double bud=ramp(age,0,.97)*sz,open=ramp(age,.61,2.67),release=ramp(age,3.7,6.1);
 if(k==ACACIA){
   P q=p;
   for(int i=0;i<7;i++){
     double f=ramp(age,.08*i,.08*i+.56);
     if(!f)continue;
     P end=p+P{(i+1)*1.3*r(z),3.*(i+1)}*bud;
     segment(c,q,end,sepia,a*(1-release),.73);
     P b=end+P{(i%2?1:-1)*2.2*bud,0};double r0=3.1*f*bud;
     oval(c,b,r0,r0,0xe59529,a*(1-release));
     for(int j=0;j<8;j++){P v=b+pol(.81*r0,.785*j); oval(c,v,.97*f,.87*f,j>3?0xffe987:0xfeac12,a*(1-release));}
     q=end;
   }
   return;
 }
 for(int i=0;i<7;i++){
    double spin=2.4*i+.73*r(z),droop=std::clamp(release*1.6-.1*i,0.,1.);
    if(droop>=1)continue;
    double angle=-1.57+cos(spin)*(.31+1.24*open)+droop*5.4;
    P b=p+P{droop*(26.+9*sin(11*droop+z)),droop*droop*70};
    P tip=b+pol(bud*(15.+4*sin(spin)+r(z+i)),angle);
    P bow=pol(bud*3,angle+(cos(spin)>0?1.57:-1.57));
    blade(c,b,tip,bow,bud*(2.8+open*4.3),i<3?0xd9866b:0xffe3c1,(1-droop)*a);
 }
 double fruit=ramp(age,3.86,6.2),fat=sz*(1+fruit*3.6);
 oval(c,p-P{0,4*fruit},fat,1.69*fat,blend(0xffbf38,0xbd4726,fruit),a*gate(age,1.,2.3,7.4,9.));
}
struct Tree{
 cairo_t*c;
 Kind kind;
 double t,born,peak,end,height;
 P base;
 int seed;
 double season(double x)const{return born+(end-born)*x;}
 void tip(P p,double age,double angle,double w,int z,double alpha){
   double leafOut=ramp(age,.01,1.47);
   double bronze=ramp(t,season(.56+.095*r(z+3)),season(.79+.035*r(z+1)));
   double drop=season(.78+.075*r(z+4)),duration=(end-born)*.124;
   double shed=ramp(t,drop,drop+duration);
   double pulse=.12*wind(t+z*.16,p.x);
   // Petals precede the leaves on magnolia. A second flush of foliage
   // replaces damaged twigs following the first pollination.
   double wait=kind==MAGNOLIA?.87*ramp(age,0.,1.8)*(1-ramp(age,2.2,5.9)):0;
   double size=(1.02+.25*r(z+7))*(height/222.)*w;
   double opacity=alpha*(1.-shed);
   spray(c,p,kind,z,leafOut*size*(1.-wait),pulse+.27*(angle+1.57),
         opacity,(kind==ACACIA?.46:1.)*bronze);
   if((kind==MAGNOLIA||kind==ACACIA)&&z%4)
    bloom(c,p,kind,z,age-.44*rnd(z),size,opacity);
   if(shed<=0||t>drop+duration+3.4)return;
   for(int i=0;i<3;i++){
     int key=z+431*i;
     double u=(t-drop-duration*rnd(key))/(2.+1.4*rnd(key+9));
     if(u<0||u>1)continue;
     double turn=key+u*16;
     P q=p+P{59*u+24*sin(12*u+key)*u,(base.y-p.y)*(u*.68+.32*u*u)-16*sin(11*u)*u};
     leaf(c,kind,q,turn,(7.+5*sin(turn))*size,kind==MAPLE?0xcd4520:0xe3a33f,key,alpha*sin(pi*u));
   }
 }
 void grow(P p,double birth,double angle,double len,double radius,int z,int depth,double alpha){
   double dt=(peak-born)*(depth==2?.68:depth==1?.29:.22),age=t-birth;
   if(age<=0)return;
   double g=std::min(1.,age/dt);
   int n=depth==2?11:depth==1?5:4;
   Grove wood{c,t,alpha,1};
   double axis=angle;
   for(int i=0;i<n;i++){
     double f=std::clamp(n*g-i,0.,1.);
     if(f<=0)break;
     int key=z+i*49;
     double u=(i+1.)/n;
     double swing=wind(t-u*.18,p.x+z*.08);
     axis+=.17*r(key+9)+.17*(-1.57-axis);
     double drift=axis+swing*(depth==2?.024:.084)*u+.14*r(key);
     P q=p+pol(len*f/n,drift);
     auto width=[&](double v){return radius*(.28+.72*ramp(age,0.,dt*1.74))*pow(1.-.94*v,.76);};
     double a=width(u-1./n),b=width(u-(1.-f)/n);
     if(depth==2&&a>1.8)wood.trunk(p,q,a,b,key,q-p,q-p);
     else wood.bark(p,q,a,b,key);
     if(f>=.99999){
       int side=(z+i)%2?1:-1;
       double start=birth+dt*u+.33*rnd(key+15);
       if(depth>0&&i>=(depth==2?3:1)&&i<n-1){
         double spread=(kind==FAN?.73:kind==ACACIA?1.44:1.22)+.28*r(key+2);
         double bearing=depth==2?(-1.57+side*spread):axis+side*.88;
         double limb=len*(depth==2?.29:.55)*(1.+.31*r(key+81))*(1.29-.46*u);
         grow(q,start,bearing,limb,b*.61,key*3+17,depth-1,alpha);
       }
       if((!depth&&i==1&&z%3==0)||i==n-1)
         tip(q,t-start,drift,i==1?.78:1.,key,alpha);
     }
     p=q;
   }
 }
 void draw(double lean){
   if(t<=born||t>=end)return;
   double a=gate(t,born,born+.72,season(.895),end);
   double weight=ramp(t,born,peak);
   oval(c,base,43*weight,4.3*weight,sepia,.48*a);
   for(int i=0;i<9;i++){
     P p=base+P{r(i+7)*5.,-height*.09*weight};
     P q=base+P{37*r(seed+21*i)*weight,6.*weight*r(i+16)};
     m(c,p);bez(c,p+P{0,15*weight},mix(base,q,.45),q);ink(c,sepia,.92*a,3.9*weight+.01);
     m(c,p);bez(c,p+P{1,15*weight},mix(base,q,.45),q);ink(c,0xb19570,.92*a,1.37*weight+.01);
   }
   grow(base,born,-1.57+lean,height,height*.034,seed,2,a);
 }
};
// Off-centre folds and branching veins follow the same curved spine as the
// contour. Only the front surface catches the pale copper edge of light.
inline void meadowLeaf(cairo_t*c,P root,double angle,double len,int tone,int key,double a){
 if(len<.32)return;
 double depth=.134+.067*rnd(key+77),width=len*depth;
 P u=pol(len,angle),n=norm(u);
 double bow=.136*r(key+9),curl=.042*r(key+41);
 auto spine=[&](double t){
  return root+u*t+n*(len*(4*t*(1.-t)*bow+curl*sin(t*pi*2.)));
 };
 auto point=[&](double t,int side){
  double w=width*sin(t*pi)*(1.09-.19*t)*(.92+.11*r(key+side));
  return spine(t)+n*(side*w*(1-.06*cos(32*t+key)));
 };
 for(int side:{-1,1}){
   m(c,root);
   for(int j=1;j<=12;j++)l(c,point(j/12.,side));
   for(int j=11;j>=0;j--)l(c,spine(j/12.));
   col(c,blend(tone,side==1?0xfbe1ad:0x2d3227,side==1?.27:.22),a);
   cairo_fill(c);
   m(c,root);
   for(int j=1;j<=12;j++)l(c,point(j/12.,side));
   ink(c,side==1?0xf6dfae:sepia,.84*a,side==1?.47:.74);
   if(len<8)continue;
   for(int j=0;j<6;j++){
    double z=.105+.125*j+.017*r(key+41*j);
    P start=spine(z),end=point(z+.145,side);
    m(c,start);bez(c,spine(z+.095),mix(start,end,.67),end);
   }
   ink(c,side==1?0x473c27:0xffdfa2,.66*a,.46);
 }
 m(c,root);for(int j=1;j<=12;j++)l(c,spine(j/12.));
 ink(c,light,.93*a,.66);
}
// Each flower stem has a curved trajectory. The outer rays roll away
// before the disc florets mature into a head of windborne achenes.
inline void meadow(cairo_t*c,double t,double start,int count,double maxX,double size,int seed,bool alpine){
 for(int i=0;i<count;i++){
   int z=237*i+seed;
   double x=7.+maxX*(i+rnd(z))/count;
   double age=t-start-(.62*x/maxX+.38*rnd(z+72))*6.8;
   if(age<0||age>13.4)continue;
   double lift=ramp(age,0,3.02),a=gate(age,0,.7,10.2,13.4);
   double h=(55+87*rnd(z+11))*size;
   P root={x,424.+.09*x+11*r(z+3)};
   double ground=lift*a;
   for(int j=0;j<5;j++){
    P base=root+P{6*r(z+j+52),1.92*r(z+j+37)};
    oval(c,base,7.3*lift,1.39,sepia,ground*.38);
    P end=base+P{7*r(z+j),-lift*(4+11*rnd(z+j+18))};
    taper(c,base,end,1.3*lift,.03,j%2?0x49432b:0x807345,ground*.92);
    segment(c,base,end,light,ground*.89,.4);
   }
   double turn=wind(t+z*.03,x),bend=.24*r(z+52)+.136*turn+.48*ramp(age,8.9,13.);
   auto node=[&](double q){
    return root+P{h*q*(bend*q+.05*sin(z+q*5.)),h*q*(-1+ramp(age,8.,13.)*.34*q)};
   };
   P p=root;
   for(int j=1;j<=9;j++){
     if(lift<=(j-1)/9.)break;
     double u=std::min(j/9.,lift);
     P q=node(u);
     segment(c,p,q,0x38402c,a,1.87);
     segment(c,p+P{.43,0},q+P{.43,0},0xdeceb0,a,.63);
     if(u>=j/9.&&j<=5){
       double v=(j%2?1:-1)*(i%2?1:-1);
       double len=(.41-.041*j)*h*ramp(age,u*2.8,u*2.8+1.48)*(.93+.19*r(z+j*13));
       double theta=-1.57+v*(1.31-.081*j+.24*r(z+j*7)+.14*turn+.49*ramp(age,8.2,11.));
       int green=blend(0x434f32,0x919754,.52+.39*r(z+5*j));
       int amber=blend(0x855232,0xb58b4a,.55+.42*r(z+9*j));
       meadowLeaf(c,q,theta,len,blend(green,amber,ramp(age,7.+r(z+5),10.9)),z+j,a);
     }
     p=q;
   }
   // Sheltered heads retain their petals longer than exposed ones.
   // Seed exposure and lift-off follow the same individual clock.
   double season=age-1.83*rnd(z+77);
   double bud=ramp(age,2.1,3.43),open=ramp(age,2.79,5.02),shed=ramp(season,6.1,8.39);
   if(!bud)continue;
   double width=(16.+8.*rnd(z+4))*size*bud;
   double rock=.19*turn+.15*r(z+11);
   for(int j=0;j<13;j++){
     double theta=j*2.4+z,phase=std::clamp(shed*1.61-j*.051,0.,1.);
     if(phase>=1)continue;
     double span=width*(.83+.19*r(z+j+3));
     P petal=p+P{phase*(47+10*sin(theta+13*phase)),phase*phase*h*.74};
     double turnPetal=theta+phase*8;
     P tip=petal+P{span*cos(turnPetal)*(.16+.84*open),
                 span*(-1.18*(1-open)+(.68*sin(turnPetal)+rock*cos(turnPetal))*open)};
     int shade=alpine?(j%2?0xe9eaf0:0xfff9d9):blend(0xad461e,0xf2b244,.5+.5*r(z+19*j));
     P curve={.056*turn*span,-(.21+.068*r(z+j))*span};
     blade(c,petal,tip,curve,.24*span,shade,a*(1-phase));
     m(c,petal);bez(c,mix(petal,tip,.29)+curve,mix(petal,tip,.71)+curve*.8,tip);
     ink(c,alpine?0x85664b:0xffebaf,a*(1-phase)*.75,.52);
   }
   double fruit=ramp(season,5.2,8.),spent=ramp(season,8.3,10.2);
   double pitch=.87+.21*r(z+61);
   cairo_save(c);cairo_translate(c,p.x,p.y);cairo_rotate(c,rock);cairo_scale(c,1,pitch);
   oval(c,{0,0},width*.32,width*.24,0x4a2a22,a*open);
   oval(c,{0,-width*.054},width*.286,width*.196,blend(0xb2722a,0x76432a,fruit),a*open);
   for(int j=0;j<17;j++){
    double theta=j*2.4+z;
    P q=pol(sqrt(j+.02)*width*.068,theta);
    q.y=.73*q.y-width*.041;
    oval(c,q,width*.048,width*.059,j%3?0x402719:0xe3af5c,.86*a*open);
   }
   cairo_restore(c);
   for(int j=0;j<17;j++){
     double f=std::clamp((season-8.-rnd(z+j)*1.32)/3.48,0.,1.);
     if(f==1)continue;
     P pos=pol(sqrt(j+.01)*width*.067,j*2.4+z);
     P q=p+pol(pos.x,rock)+pol((.73*pos.y-width*.066)*pitch,rock+pi*.5);
     q=q+P{f*(121+64*r(z+j)+13*sin(14*f+j)),-f*(29+91*rnd(z+j+24)+17*sin(11*f))};
     double liftOff=ramp(f,0,.09),seedAlpha=a*open*(1.-f);
     oval(c,q,.89,.67,blend(0xffd67b,0x7d5234,liftOff),seedAlpha*(1.-.36*spent));
     if(f<=0||j%3==0)continue;
     double angle=-1.36+.48*sin(j*1.7+14*f+z),rise=2.85+.94*r(z+7*j);
     P tuft=q+pol(rise,angle);
     segment(c,q,tuft,0xefdeb6,.74*seedAlpha*liftOff,.46);
     for(int k=-2;k<=2;k++){
      m(c,tuft);l(c,tuft+pol(1.81+.4*r(z+j+12*k),angle+k*.68));
     }
     ink(c,0xfff2c9,.7*seedAlpha*liftOff,.56);
   }
 }
}
// Scars of previous fronds remain on the expanding caudex. The oldest
// fronds unroll first and hang under the weight of younger fronds.
inline void treeFern(cairo_t*c,double t,double born,double last,P root,int key,double size){
 if(t<=born||t>=last)return;
 double age=t-born,span=last-born,g=ramp(age,0.,span*.56);
 double a=gate(t,born,born+1.,last-3.38,last);
 double fall=ramp(age,.76*span,.98*span);
 P p=root;
 for(int i=1;i<=30;i++){
   double u=std::min(i/30.,g);
   if(u<=(i-1)/30.)break;
   P q=root+P{size*u*(13*sin(4*u+key)+2*wind(t,root.x)+23*fall),-size*u*(191.-41*fall)};
   double w=size*(6.5+.67*r(i))*(1.-.36*u);
   taper(c,p,q,w,w*.94,sepia,a);
   taper(c,p+P{w*.17,0},q+P{w*.17,0},w*.76,w*.75,0x614532,a);
   for(int j=-1;j<=1;j++){
     P b=mix(p,q,j==0?.38:.57)+P{j*w*.61,0};
     oval(c,b,w*.33,w*.44,0x392e24,a);
     oval(c,b+P{.8,-.7},w*.20,w*.19,0x9f8154,a);
   }
   p=q;
 }
 for(int j=0;j<8;j++){
   double since=age-(.018+.079*j)*span;
   if(since<0)break;
   double bend=ramp(since,.24*span,.54*span);
   double f=since/(span*.22);
   double theta=(j%2?-1:1)*(.51+1.92*rnd(j+2)+2.67*bend+1.64*fall);
   double len=size*(103+64*rnd(key+j+72));
   fern(c,p,len,theta,key+j*77,f,a*(1.-.68*bend),t);
 }
}
inline void draw(cairo_t*c,double t){
 cairo_save(c);cairo_set_tolerance(c,.11);cairo_set_antialias(c,CAIRO_ANTIALIAS_GOOD);
 cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 if(t<21.)meadow(c,t,-.62,16,271,.88,340,false);
 if(t>24&&t<45)meadow(c,t,24.31,10,202,.71,851,true);
 treeFern(c,t,40.13,63.,{74.,413.},4201,.68);
 treeFern(c,t,53.66,82.,{165.,413.},1208,1.21);
 treeFern(c,t,64.21,87.,{17.,418.},2133,.89);
 Tree{c,FAN,t,84.6,93.4,110.3,248.,{252.,426.},1221}.draw(.27);
 Tree{c,MAGNOLIA,t,118.87,127.22,144.37,182.,{229.,422.},3312}.draw(-.27);
 treeFern(c,t,148.19,166.3,{79.,421.},872,.96);
 if(t>157&&t<178)meadow(c,t,157.3,10,236,.97,108,false);
 if(t>182&&t<203)meadow(c,t,182.3,17,266,.63,721,true);
 Tree{c,ACACIA,t,197.84,204.79,220.,189.,{118.,399.},1973}.draw(.11);
 Tree{c,MAPLE,t,217.11,226.11,243.1,238.,{184.,408.},538}.draw(.17);
 if(t>236&&t<257)meadow(c,t,236.38,12,311,.63,982,false);
 Tree{c,MAGNOLIA,t,244.51,252.24,262.31,178.,{240.,428.},913}.draw(.33);
 Tree{c,ACACIA,t,258.61,269.22,291.,234.,{187.,419.},2213}.draw(.38);
 if(t>260)meadow(c,t,260.7,14,317,.82,162,true);
 cairo_restore(c);
}
}
