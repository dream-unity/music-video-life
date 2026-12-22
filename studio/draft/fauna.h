#pragma once
#include <cairo.h>
#include <cmath>
#include <algorithm>
#include <array>
#include <initializer_list>
namespace fauna {
/* Scene coordinates are the native 1440 × 536 cinematic crop.
   Animal local frames look along +x with gravity along +y. Distances
   drive the leg cycles, including during acceleration and stops. */
using std::sin; using std::cos;
constexpr double tau=6.283185307179586, pi=tau*.5;
using Col=unsigned;
constexpr Col walnut=0x3c3026, burnt=0x594231, gold=0xb88c56, straw=0xe2c79c, chalk=0xfff2cb, blue=0x445957;
inline double sat(double v){return v<0?0:v>1?1:v;}
inline double S(double a,double b,double t){double v=sat((t-a)/(b-a));return v*v*(3-2*v);}
inline double W(double a,double b,double c,double d,double t){return S(a,b,t)*(1-S(c,d,t));}
inline double fract(double n){return n-std::floor(n);}
inline double hash(int i){unsigned a=unsigned(i)*747796405u+2891336453u;a=((a>>((a>>28u)+4u))^a)*277803737u;return ((a>>22u)^a)/4294967296.;}
struct V {
 double x=0,y=0;
 V operator*(double d)const{return{x*d,y*d};}
 V operator/(double d)const{return{x/d,y/d};}
 V operator+(V p)const{return{x+p.x,y+p.y};}
 V operator-(V p)const{return{x-p.x,y-p.y};}
 V perp()const{return{-y,x};}
 double len()const{return std::sqrt(x*x+y*y);}
 V unit()const{return *this/(len()+1e-8);}
};
inline V lerp(V a,V b,double t){return a+(b-a)*t;}
inline V arc(double t,double r=1){return{cos(t)*r,sin(t)*r};}
struct Knot {V p;double r;};
struct Plate {
 cairo_t* g;
 struct Copper {
  cairo_surface_t* atlas=nullptr;
  cairo_pattern_t* scales[6]={};
  Copper(){
   auto src=cairo_image_surface_create_from_png("fauna/creatures.png");
   if(cairo_surface_status(src)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(src);return;}
   const int w=cairo_image_surface_get_width(src),h=cairo_image_surface_get_height(src);
   if(w!=1254||h!=1254){cairo_surface_destroy(src);return;}
   // Couple the recovered engraved microtexture to newly modeled muscles.
   cairo_surface_flush(src);
   auto px=cairo_image_surface_get_data(src);
   int stride=cairo_image_surface_get_stride(src);
   for(int j=0;j<h;++j)for(int i=0;i<w;++i){
    unsigned char* p=px+stride*j+4*i;
    if(p[3]<5)continue;
    double v=(p[0]*.125+p[1]*.5+p[2]*.375)/p[3];
    p[2]=(unsigned char)(p[3]*sat(.08+v*1.02));
    p[1]=(unsigned char)(p[3]*sat(.066+v*.87));
    p[0]=(unsigned char)(p[3]*sat(.056+v*.665));
   }
   cairo_surface_mark_dirty(src);atlas=src;
   const int areas[][4]={{601,141,55,38},{990,141,105,35},{1043,404,63,43},{188,711,90,51},{595,679,123,85},{1068,1041,64,52}};
   for(int i=0;i<6;i++){
    auto r=areas[i];auto s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,r[2],r[3]);
    auto c=cairo_create(s);cairo_set_source_surface(c,atlas,-r[0],-r[1]);cairo_paint(c);cairo_destroy(c);
    auto p=cairo_pattern_create_for_surface(s);cairo_pattern_set_extend(p,CAIRO_EXTEND_REFLECT);cairo_pattern_set_filter(p,CAIRO_FILTER_BILINEAR);
    cairo_surface_destroy(s);scales[i]=p;
   }
  }
  ~Copper(){for(auto p:scales)if(p)cairo_pattern_destroy(p);if(atlas)cairo_surface_destroy(atlas);}
 };
 static Copper& copper(){static thread_local Copper engravings;return engravings;}
 int texture=0;
 void etch(double op,V anchor={0,0},double a=0){
  if(texture<0)return;
  auto p=copper().scales[texture];if(!p||op<.001)return;
  cairo_save(g);cairo_clip_preserve(g);cairo_translate(g,anchor.x,anchor.y);
  // The large herbivores carry their own unbroken engraving. Keep the
  // repeating ground texture quiet at the moving joints and on the neck.
  if(texture==1)op*=.39;
  cairo_rotate(g,a);cairo_scale(g,.865,.865);cairo_set_source(g,p);
  cairo_paint_with_alpha(g,op);cairo_restore(g);
 }
 // A rigid skull moves as a single bone. The atlas supplies its engraved finish.
 bool skull(V center,double scale,int x,int y,int w,int h,double opacity=1,double fade=0){
  auto a=copper().atlas;if(!a)return false;
  push({},scale,0,-1);
  cairo_rectangle(g,x-center.x,y-center.y,w,h);cairo_clip(g);
  cairo_set_source_surface(g,a,-center.x,-center.y);
  if(fade>0){
   auto mask=cairo_pattern_create_linear(0,y+h-center.y-fade,0,y+h-center.y);
   stop(mask,0,chalk,opacity);stop(mask,1,chalk,0);
   cairo_mask(g,mask);cairo_pattern_destroy(mask);
  }else cairo_paint_with_alpha(g,opacity);
  pop();return true;
 }
 void color(Col k,double o=1){cairo_set_source_rgba(g,(k>>16)/255.,((k>>8)&255)/255.,(k&255)/255.,o);}
 void push(V a={0,0},double s=1,double rot=0,double mirror=1){cairo_save(g);cairo_translate(g,a.x,a.y);cairo_scale(g,s*mirror,s);if(rot)cairo_rotate(g,rot);}
 void pop(){cairo_restore(g);}
 void M(V a){cairo_move_to(g,a.x,a.y);}
 void L(V b){cairo_line_to(g,b.x,b.y);}
 void C(V a,V b,V c){cairo_curve_to(g,a.x,a.y,b.x,b.y,c.x,c.y);}
 void Q(V a,V b,V c){C(lerp(a,b,.666667),lerp(c,b,.666667),c);}
 void close(){cairo_close_path(g);}
 void fill(Col k,double o=1){color(k,o);cairo_fill(g);}
 void stroke(Col k,double w=1,double o=1){color(k,o);cairo_set_line_width(g,w);cairo_stroke(g);}
 void line(V a,V b,Col k,double w=1,double op=1){M(a);L(b);stroke(k,w,op);}
 void bow(V a,V b,V c,Col k,double w=1,double op=1){M(a);Q(a,b,c);stroke(k,w,op);}
 void dot(V p,double x,double y,Col k,double o=1,double r=0){push(p,1,r);cairo_scale(g,x,y);cairo_arc(g,0,0,1,0,tau);fill(k,o);pop();}
 static void stop(cairo_pattern_t* p,double u,Col k,double op){cairo_pattern_add_color_stop_rgba(p,u,(k>>16)/255.,((k>>8)&255)/255.,(k&255)/255.,op);}
 void grad(V a,V b,Col light,Col mid,Col shadow,double op=1,double edge=.9){
  auto p=cairo_pattern_create_linear(a.x,a.y,b.x,b.y);stop(p,0,light,op);stop(p,.46,mid,op);stop(p,1,shadow,op);
  cairo_set_source(g,p);cairo_pattern_destroy(p);
  cairo_fill_preserve(g);if((b-a).len()>17)etch(.56*op,a);if(edge)stroke(walnut,edge,.73*op);else cairo_new_path(g);
 }
 void shade(double x,double y,double rx,double ry,double op=.32,Col k=walnut){
  push({x,y});cairo_scale(g,rx,ry);auto p=cairo_pattern_create_radial(0,0,0,0,0,1);
  stop(p,0,k,op);stop(p,.6,k,.57*op);stop(p,1,k,0);cairo_set_source(g,p);cairo_pattern_destroy(p);cairo_arc(g,0,0,1,0,tau);cairo_fill(g);pop();
 }
 void eye(V a,double r){
  dot(a,r*1.35,r*1.05,walnut);dot(a,r*.89,r*.8,0x1f1c19);dot(a+V{-.31,-.32}*r,.3*r,.29*r,chalk);
  bow(a+V{-2*r,-r},a+V{0,-2.3*r},a+V{2*r,-.7*r},chalk,.61*r,.7);
 }
 void curve(const V* a,int n,bool reverse=false){
  for(int i=0;i<n-1;i++){
   int j=reverse?n-1-i:i,d=reverse?-1:1;
   V p=a[j],q=a[j+d],u=i?a[j-d]:p,v=i+2<n?a[j+2*d]:q;
   C(p+(q-u)*.15,q-(v-p)*.15,q);
  }
 }
 // A graduated, continuous skin around the centreline of a limb or tail.
 void skin(std::initializer_list<Knot> knots,Col base,Col light,Col shade,double w=.77,double grain=.45){
  int n=knots.size(); auto a=knots.begin(); V upper[24],lower[24];
  for(int i=0;i<n;i++){
   V v=((a[std::min(i+1,n-1)].p-a[i].p).unit()+(a[i].p-a[std::max(i-1,0)].p).unit()).unit().perp();
   upper[i]=a[i].p-v*a[i].r;lower[i]=a[i].p+v*a[i].r;
  }
  M(upper[0]);curve(upper,n);L(lower[n-1]);curve(lower,n,true);close();
  color(base);cairo_fill_preserve(g);etch(.51,a[0].p,std::atan2(a[n-1].p.y-a[0].p.y,a[n-1].p.x-a[0].p.x)-pi*.5);if(w>0)stroke(walnut,w,.82);else cairo_new_path(g);
  V a1[24],a2[24];
  for(int i=0;i<n;i++){a1[i]=lerp(upper[i],lower[i],.14);a2[i]=lerp(upper[i],lower[i],.63);}
  M(upper[0]);curve(upper,n);L(a1[n-1]);curve(a1,n,true);close();fill(light,.79);
  M(lower[0]);curve(lower,n);L(a2[n-1]);curve(a2,n,true);close();fill(shade,.62);
  if(grain>0){
   cairo_set_line_cap(g,CAIRO_LINE_CAP_BUTT);
   for(int i=0;i<n-1;i++){
    // Hatches belong to the bone, not its current projected length.
    // Changing that count as the knee flexes reseeds the whole row.
    int count=std::clamp(int(4.+.52*(a[i].r+a[i+1].r)),4,24);
    for(int j=0;j<count;j++){
     double u=(j+.27)/count,v=hash(i*134+j+72);
     V up=lerp(upper[i],upper[i+1],u),dn=lerp(lower[i],lower[i+1],u);
     V p=lerp(up,dn,.04+v*.65),q=lerp(up,dn,.35+v*.58);
     M(p);L(q+V{.44,-.36});
    }
   }
   stroke(shade,.77,grain);cairo_set_line_cap(g,CAIRO_LINE_CAP_ROUND);
  }
 }
 // Engraved curved hatching, following the flank instead of a flat crossfade.
 void coat(V c,double rx,double ry,int count,double curl=1,double amount=.44){
  cairo_set_line_cap(g,CAIRO_LINE_CAP_BUTT);
  count=std::min(count,int(std::sqrt(count)*9.2));
  for(int group=0;group<3;group++){
   for(int i=group;i<count;i+=3){
    double a=tau*hash(i+36),r=.99*std::sqrt(hash(i+168)),u=cos(a)*r,v=sin(a)*r;
    V p=c+V{rx*u,ry*v};
    double l=(.75+hash(i+541)*.7)*std::min(ry*.22,7.);
    M(p);L(p+V{curl*u*l-.7,l});
   }
   stroke(group==2?chalk:walnut,group==2?.9:.77,amount*(group==1?.61:1));
  }
  cairo_set_line_cap(g,CAIRO_LINE_CAP_ROUND);
 }
 void ripple(double x,double y,double span,double t,double gain=1){
  for(int j=0;j<4;j++){
   double v=fract(t*.76+j*.25),r=span*(.32+.68*v),a=(1-v)*gain;
   for(int k:{-1,1}){
    double z=r*k;
    M({x+z*.16,y+2.8*v});C({x+z*.95,y+4*v},{x+z*1.3,y-v},{x+z*.74,y-1.9*v});stroke(chalk,.97,a);
   }
  }
 }
 void fish(double t,double s,double phase,bool primitive){
  double q=t*(s>.8?4.9:8.6)+phase,w=sin(q),l=primitive?35:27;
  double tx=-l-9+4*w,ty=5*cos(q);
  push({},1,.036*sin(q-.6));cairo_scale(g,1-.05*w*w,1);
  M({-19,-2});Q({-19,-2},{tx+6,-6},{tx,ty-10});C({tx+3,ty-4},{tx+5,ty+1},{tx-1,ty+10});Q({tx-1,ty+10},{tx+10,4},{-19,2});close();grad({tx,-7},{tx,10},straw,blue,0x2f3531,.9,.6);
  for(int j=-3;j<=3;j++)line({-20,j*.44},{tx+4,ty+j*2.3},straw,.44,.55);
  M({7,-5});Q({7,-5},{-4,-11},{-12,-17+1.4*sin(q)});Q({-12,-17},{-10,-10},{-19,-3});close();grad({0,-18},{0,-5},blue,blue,0x303836,.95,.6);
  M({-24,-2});C({-16,-3},{-10,-9},{4,-9});C({16,-9},{24,-5},{27,-.4});C({25,3},{13,9},{0,8});C({-10,8},{-12,4},{-24,2});close();
  grad({0,-8},{0,8},0x374a4b,0x8b9482,straw,1,.8);
  bow({-21,0},{-1,1.5},{18,.6},chalk,.74,.76);
  for(int j=0;j<5;j++)line({-10.+j*3,-4.8-.4*j},{-7.+j*3,-1},0x3c4e4b,.85,.58);
  if(s>.75){for(int j=0;j<23;j++)dot({-12+hash(331+j)*22,hash(103+j)*9-4},.48,.43,straw,.72);}
  bow({11,-6},{8,-2},{11,5},walnut,.87,.91);
  bow({12,-5},{9,-2},{12,4.8},chalk,.59,.9);
  M({7,2});Q({7,2},{5,8},{-4+w*3,13+3*w});Q({-4+w*3,13+3*w},{-2,7},{2,2});close();grad({1,2},{-3,12},blue,0x818475,straw,.91,.71);
  eye({18,-2.45},1.38);line({22,1.8},{26,1.1},walnut,.8);pop();
 }

 // Layered colonies, feather stars, trilobites and the seafloor.
 // Emerging in succession keeps marine movement on several different scales.
 void strata(double t){
  for(int j=0;j<11;++j){
   double x=898+50*j+23*hash(342+j),y=359.+9*sin(j*1.8);
   double height=S(53.3+hash(j+9)*5,59.+hash(283+j)*3,t)*(9+hash(256+j)*22);
   if(height<1)continue;
   double width=28+32*hash(541+j);
   shade(x,y,width*1.42,7,.39);
   M({x-width,y});
   C({x-width*.61,y-height*.44},{x-width*.52,y-height*1.24},{x-3,y-height});
   C({x+width*.82,y-height*.62},{x+width*.55,y-height*.42},{x+width,y});
   Q({x+width,y},{x,y+4},{x-width,y});close();
   grad({x,y-height},{x,y},0xcfbd8d,0x766b4b,0x454537,.93,.56);
   for(int k=0;k<10;k++){
    double l=k*.098,r=width*(.13+.84*std::sqrt(l)),h=y-height*(1.-l);
    M({x-r,h+2});C({x-r*.58,h-4*hash(k+20)},{x+r*.35,h-4},{x+r,h+1});
    stroke(k%2?chalk:walnut,.47+.7*hash(k+17),.29);
   }
  }
  // Crinoids bend under a slower wake than the small pinnules.
  for(int j:{0,1,2,3,4,5}){
   double x=975+79.*j+hash(j)*52,s=.46+.47*hash(j+14),k=S(57.2+hash(7+j)*4,63.5+hash(j+72)*4,t);
   if(k<.008)continue;
   push({x,348-13*sin(j*2.81)},s*k);
   double v=sin(t*1.72+j*.81);
   V base={0,0},crown={v*12,-37+v*v*3};
   bow(base,{-8*v,-21},crown,walnut,3.7);bow(base,{-7*v,-21},crown,straw,1.63);
   push(crown,1,v*.24);
   for(int i=-4;i<=4;i++){
    double a=.377*i+.16*sin(t*2+.57*j+i*.16);
    V stem={0,0};
    for(int h=0;h<10;h++){
     V u=arc(a-pi*.5+i*.009*h+.021*h*v,4.85),mid=stem+u;
     line(stem,mid,walnut,.97);line(stem+V{.48,0},mid+V{.48,0},straw,.57,.9);
     for(int d:{-1,1})line(stem+u*.32,mid+u*.31+u.perp()*(d*.64),i%2?straw:walnut,.64,.86);
     stem=mid;
    }
   }
   pop();pop();
  }
  for(int j=0;j<111;j++){
   V p={875+592*hash(95+j),350+23*hash(347+j)+5*sin(j*4.)};
   double u=hash(j*2+67);
   dot(p,.87+6*u,1.25+1.96*u,j%3?0x61594a:0xb3a47a,.48,j*.64);
   line(p+V{-1.4,-1},p+V{1.5,-1},straw,.75,.7);
  }
  // At the floor a metachronal wave travels along each pair of limbs.
  for(int k=0;k<2;k++){
   double age=t-59.-k*5;
   if(age<0)continue;
   double speed=k?24.:32.;
   double x=k?828+speed*age:1495-speed*age;
   if(x<833||x>1496)continue;
   push({x,k?382.:372.},k?.61:1.07,.012*cos(t*6),k?1:-1);
   shade(-3,0,58,5,.6);
   for(int i=0;i<11;i++){
    double a=12*t-i*.68;
    V start={24-5.2*i,-8},foot={start.x+5*cos(a)-2,-4*std::max(0.,-sin(a))};
    bow(start,start+V{-4,-2},foot,burnt,1.62);
    line(foot,foot+V{1.6,0},walnut,1);
   }
   push({0,-7+.5*sin(t*5)});
   for(int i=10;i>=0;i--){
    double x0=18-i*5.8,h=4+16*std::sqrt(1-i*i*.0096);
    M({x0-12,2});C({x0-6,-h*.22},{x0-9,-h},{x0-1,-h});
    C({x0+5,-h},{x0+7,-h*.53},{x0+4,0});close();
    grad({x0,-h},{x0,1},0xe8cb8a,0x937048,0x513f2d,1,.78);
    bow({x0-8,0},{x0-2,-h*.36},{x0-4,-h*.61},chalk,.86,.74);
    bow({x0-4,-h*.65},{x0-1,-h*.78},{x0+5,-h*.62},walnut,.77,.81);
   }
   for(int s:{-1,1}){
    M({34,1});C({46,-3},{49,-14.+s*9.},{58,3.+s*4.+3*sin(5*t)});stroke(walnut,.92);
   }
   M({8,2});C({11,-27},{41,-30},{44,-9});Q({44,-9},{46,-1},{41,1});L({18,-1});L({4,6});close();
   grad({21,-18},{34,3},straw,0x927347,walnut,.98,.89);
   bow({12,1},{24,-8},{43,-2},straw,1.27,.94);eye({26,-15},2.91);
   pop();pop();
  }
 }
 // A pod passing the headland returns off the city. Track the centre of
 // mass on a ballistic arc. Pitch follows velocity, with a delayed tail
 // kick and a second disturbance when the leading animal breaks the water.
 void breach(double u,double x,double y,double s,int direction){
  if(u<-.96||u>2.1)return;
  push({x,y},s,0,direction);
  constexpr double speed=178.,height=68.,g2=195.;
  double surface=-height+g2*u*u;
  V p={speed*u,surface};
  double pitch=std::atan2(2*g2*u,speed);
  auto spray=[&](double time,double center,bool entry){
   double v=u-time;
   if(v<0||v>1.5)return;
   double weight=W(0,.18,.64,1.5,v);
   shade(center,2,19+56*v,3+3*v,.63*weight,0xfffbe6);
   for(int h=0;h<3;h++){
    double age=v-.13*h;
    if(age<=0)continue;
    double r=13+57*age;
    for(int d:{-1,1}){
     M({center+r*d*.39,4.*age});
     C({center+r*1.36*d,6.*age},{center+r*1.36*d,-4.*age},{center+r*d*.31,-4.*age});
     stroke(h==2?blue:chalk,1.96,weight*.88);
    }
   }
   for(int i=0;i<46;i++){
    double a=v-hash(i+14)*.34;
    if(a<0)continue;
    double wx=hash(i+393)*2.-1,vy=89+hash(i+47)*(entry?101:73);
    V pt={center+14*wx+(126*wx+38)*a,-vy*a+g2*a*a};
    if(pt.y>0)continue;
    V vel={126*wx+38,-vy+2*g2*a};
    double w=.67+1.64*hash(i+143);
    line(pt,pt+vel*.016,0xfffee8,w*1.13,weight);
    dot(pt,w*.54,w*.83,0xe7eee6,weight);
   }
  };
  spray(-.71,-102,false);
  if(u<.93){
   // The moving waterline occludes entering flippers and the last fluke.
   push();M({-310,-210});L({310,-210});
   for(int i=70;i>=-70;--i)L({4.5*i,1.76*sin(i*.74-9*u)+.67*sin(i*2.1+17*u)});
   close();cairo_clip(g);
   push(p,1,pitch);
   double beat=.32*sin(u*5.7+.52);
   V joint={-37,2},stem=joint+arc(pi-.19+beat*.55,27),fluke=stem+arc(pi-.38+beat,27);
   Col dark=0x36413f,grey=0x758783,belly=0xe6dcc0;
   push(fluke,1,beat-.24);
   M({6,1});C({1,-5},{-9,-11},{-21,-12});
   Q({-21,-12},{-11,-6},{-10,1});Q({-10,1},{-14,6},{-24,8});
   C({-10,9},{-3,7},{6,1});close();
   grad({-6,-11},{-6,10},dark,grey,belly,1,.9);pop();
   skin({{fluke,2.8},{stem,5.7},{joint,9.5},{{0,-1},13.3}},grey,dark,belly,.71,0);
   M({-25,-9});C({-18,-11},{-23,-24},{-29,-32});C({-10,-31},{-10,-17},{6,-14});close();
   grad({-25,-32},{2,-10},dark,dark,grey,1,.74);
   M({-44,-7});C({-16,-19},{9,-22},{35,-16});
   C({44,-14},{48,-10},{50,-5});Q({50,-5},{72,-4},{68,0});
   C({61,4},{54,3},{45,7});C({22,17},{8,18},{-12,14});
   Q({-12,14},{-33,12},{-44,11});close();
   grad({0,-17},{0,15},dark,grey,belly,1,.98);
   M({-38,-5});C({-7,-18},{21,-19},{38,-13});stroke(0xb9c4b7,1.75,.89);
   M({4,3});C({11,2},{17,4},{22,6});Q({22,6},{15,24},{-6,29});Q({-6,29},{6,17},{4,3});close();
   grad({20,5},{0,28},grey,dark,0x293534,.97,.7);
   bow({41,0},{53,2},{67,-1},dark,1.3);eye({35,-3},1.94);
   bow({26,-16},{36,-17},{44,-11},chalk,1.46,.72);
   pop();pop();
   if(surface<0){
    for(int j=0;j<11;++j){
     double z=j/11.,dx=6*cos(j*2+u*8);
     V c={p.x+dx,5.-surface*(.18+.46*z)};
     double radius=(45+15*sin(j*7.))*std::max(.32,cos(pitch));
     line(c-V{radius,0},c+V{radius,0},j%3?blue:chalk,2.1,.49*(1-z)*S(0,-26,surface));
    }
   }
  }
  spray(.38,104,true);
  pop();
 }
 void pod(double t){
  if(t<10){
   breach(t-.76,1127,331,.392,-1);
   breach(t-1.89,1077,338,.318,-1);
   breach(t-3.42,1003,351,.302,-1);
  }else{
   breach(t-249.12,1008,389,.52,-1);
   breach(t-249.89,1041,395,.366,-1);
   breach(t-252.03,974,396,.59,-1);
   breach(t-253.55,1021,393,.421,-1);
  }
 }
 // In the first swell a drifting colony cleaves repeatedly. Daughters stay
 // within the same current, rotating and diverging as membranes pinch off.
 void plankton(double t){
  for(int n=0;n<23;n++){
   double age=t-52.-hash(n+512)*3.2;
   if(age<0)continue;
   double x=938+452*hash(n+67)-8*age+21*sin(.98*t+n);
   double y=121+216*hash(n+73)-8.6*age+13*sin(t*.88+n*.52);
   double r=(4.+hash(n+92)*12)*S(0,1.25,age);
   if(r<.3)continue;
   double split=S(1.4,4.8,age),fission=S(4.2,7,age);
   push({x,y},r,.39*t+n);
   for(int i:{-1,1})for(int j:{-1,1}){
    double alpha=(i<0?S(0,.4,split):1.)*(j<0?S(0,.4,fission):1.);
    if(alpha<=.001)continue;
    V c={i*split*1.31,j*fission*1.46};
    double rad=1-.31*split-.2*fission;
    dot(c,rad,.93*rad,0x4b746c,.20*alpha);
    shade(c.x,c.y,rad*.92,rad*.9,.47*alpha,0x93c7b0);
    cairo_arc(g,c.x,c.y,rad,.22,5.89);stroke(chalk,.085,.67*alpha);
    dot(c+V{-.13,.15},rad*.39,rad*.34,0x46564b,.71*alpha);
    dot(c+V{-.36,-.52}*rad,.22*rad,.10*rad,chalk,.94*alpha,-.55);
    for(int h=0;h<6;++h){
     V z=c+arc(1.05*h+.18*t,rad*.69);
     dot(z,.079,.079,h%2?blue:straw,.72*alpha);
    }
   }
   pop();
  }
 }
 // Radiodont. A travelling wave along the swimming lobes produces thrust.
 // The far row turns under the thorax one half stroke before the near row.
 void radiodont(double t,int who){
  double u=t-54.12-1.14*who,scale=(who?.56:.95);
  if(u<0 || u>11)return;
  double q=3.4*u+who;
  V p={1510-57*u-6*sin(q),186.+.48*who*100+34*sin(.84*u)+7*cos(2.28*u)};
  push(p,scale,.49*cos(.84*u)-.15*sin(2.28*u),-1);
  auto section=[&](int i){return V{28-8.1*i,2.2*sin(2.28*u-.25*i)+.06*i*i};};
  Col carapace=0xab684a,shadeCol=0x483a34;
  for(int i=-1;i<=1;++i){
   V a=section(12),b=a+arc(pi+i*.42+.22*sin(q-3.4),35-i*i*4);
   M(a+V{1,-6});Q(a+V{1,-6},b+V{7,-6},b);Q(b,b+V{17,10},a+V{2,6});close();
   grad(b+V{0,-5},b+V{0,5},straw,carapace,shadeCol,1,.75);
  }
  auto lobes=[&](int side){
   for(int i=11;i>=0;--i){
    double w=q*2.51-.57*i+side*pi*.5;
    double len=30.-.09*i*i;
    V a=section(i)+V{0.,side*(8.-.42*i)};
    V b=a+V{-.58*len+2*cos(w),side*len*(.54+.43*sin(w))};
    V c=b+V{-8.,-side*3.};
    M(a+V{5,0});Q(a+V{5,0},a+V{1.,side*12.},b);Q(b,c+V{-4.,2.},a+V{-11,0});close();
    grad(a,b,side>0?0x804832:shadeCol,carapace,straw,.98,.73);
    for(int j=0;j<4;j++)bow(a+V{2.-3*j,0},lerp(a,b,.5)+V{3.-j,0},b+V{-2.*j,-1.5},j%2?chalk:shadeCol,.69,.59);
   }
  };
  lobes(-1);
  for(int j=12;j>=0;j--){
   V a=section(j);double r=13.1-.066*j*j;
   dot(a,10,r,shadeCol);
   dot(a,9,r-.92,carapace);
   bow(a+V{0,-r+1},a+V{-13,-1},a+V{-5,r},straw,1.55);
   line(a+V{-2,-4},a+V{3,-2},walnut,1.3);
  }
  lobes(1);
  // Articulated grasping appendages curl towards one another.
  for(int side:{-1,1}){
   V root={44.,side*3.};
   for(int i=0;i<10;++i){
    double a=side*(.72-.098*i-.085*i*sin(q+.2*side));
    V end=root+arc(a,5.4-.22*i);
    line(root,end,shadeCol,7.6-.54*i);line(root,end,carapace,6.3-.54*i);
    line(root+V{0,-1},end+V{0,-1},straw,.87);
    line(root,root+arc(a-pi*.39*side,10.-.65*i),shadeCol,1.47);
    root=end;
   }
  }
  dot({36,0},17,13,shadeCol);dot({36,-1},16,11,carapace);
  coat({36,-1},14,9,54,.5,.6);
  bow({29,-7},{43,-14},{50,-4},straw,1.7);
  for(int side:{-1,1}){
   V stalk={42.,side*(14.+cos(q))};
   line({39.,side*6.},stalk,shadeCol,4);eye(stalk,3.42);
  }
  pop();
 }
 void depths(double t){
  strata(t);
  // Cnidarians contract the bell, then trail their arms in the jet.
  for(int k=0;k<4;k++){
   double q=t*2.56+k*1.7,s=k==0?1.1:.41+.11*k;
   V p={970+k*113.+14*cos(q*.37),339-16.35*(t-54-k)+11*sin(q-.5)-53*k};
   if(p.y<-96||p.y>482)continue;
   push(p,s,sin(t*.8+k)*.18);
   double r=27+6*sin(q),a=29-5*sin(q);
   for(int i=-4;i<5;i++){
    double x=i*4.,h=38+26*hash(29+i)+9*sin(q-2*hash(41+i));
    M({x,0});
    for(int j=1;j<=13;j++){double f=j/13.;L({x*(1.1-.33*f)+sin(q*.83-f*7+i*.6)*7*f+f*5,h*f});}stroke(0x806949,i%2?.92:1.8,.63);
   }
   M({-r,3});C({-r,-a*1.25},{r,-a*1.25},{r,3});
   for(int i=5;i>=-6;i--){double x=i*r/6;Q({x+r/6,3},{x+r/12,8},{x,3});}close();
   grad({-r,-a},{r,8},chalk,0xe1c28a,0x865d40,.79,.9);
   for(int i=-3;i<=3;i++)bow({0,-a*.93},{i*r*.23,-a*.7},{i*r*.29,3},chalk,1.25,.72);
   dot({-r*.4,-a*.56},5,2,chalk,.86,-.62);pop();
  }
  // A chambered nautilus propels itself shell first.
  double q=t*2.4;
  if(t<70.5){
   cairo_push_group(g);
   push({1416-34*(t-56)+5*sin(q),271-37*sin(t*.74)+2*cos(q)},.9+.11*sin(t*.67),.18*sin(t*1.6),-1);
   for(int i=0;i<18;i++){
    double h=i-9,l=34+hash(51+i)*29;
    M({-21,18});C({-39,17+h},{-l+3*sin(q+i),31+h*1.7},{-l-12+5*sin(q+.4*i),26+2.7*h+9*sin(q+i*.6)});stroke(i%4?burnt:straw,.8+hash(i)*1.5,.84);
   }
   dot({-23,16},18,11,0x966d48,.95,.18);eye({-31,13},2.5);
   dot({0,0},35,34,walnut);dot({0,0},34,33,straw);
   for(int i=0;i<19;i++){
    double a=i*tau/19;
    M(arc(a,32.8));C(arc(a+.15,28),arc(a+.54,21),arc(a+.63,13));L(arc(a+.77,12.8));C(arc(a+.48,21),arc(a+.21,25),arc(a+.19,33));close();fill(0x875c40,.9);
   }
   M({-29,12});for(int j=0;j<=97;j++){double u=j/97.;L(arc(2.73+u*tau*2.75,32*std::exp(-u*3.1)));}stroke(walnut,1.2);
   for(int i=0;i<19;i++)line(arc(i*.33,16),arc(i*.33+.04,19),walnut,.89,.51);
   if(copper().atlas){push({},1,.08*sin(t));cairo_arc(g,0,0,32.5,0,tau);cairo_clip(g);skull({292,139},.305,177,25,227,253,.94);pop();}
   shade(-15,-14,21,15,.44,chalk);shade(9,18,21,9,.31);pop();cairo_pop_group_to_source(g);cairo_paint_with_alpha(g,1-S(68.4,70.5,t));
  }
  for(int k=0;k<3;k++){
   double begin=60.1+5.4*k,dt=t-begin;
   if(dt<0||dt>11.3)continue;
   int dir=k==1?1:-1;
   for(int i=0;i<18;i++){
    double ph=hash(7+i*21)*tau,u=dt-i*.137,f=u/7.2;
    V p={dir>0?810+664*f:1493-667*f,174+k*48.+56*sin(f*4+.7*k)+36*(hash(425+i)*2-1)+8*cos(ph+1.37*t)};
    if(p.x<820||p.x>1490)continue;
    if(k==2){
     double dx=(p.x-(1486-102*(t-69.86)))/131.;
     double dy=(p.y-(184+22*cos(.98*(t-69.86))))/93.;
     p.y+=52*std::exp(-dx*dx-dy*dy)*std::tanh(3*dy);
    }
    double s=.27+hash(26+i)*.48+(.56*(i==2));
    push(p,s,.26*cos(f*4+.7*k)-.08*sin(ph+1.37*t),dir);
    fish(t,s,ph,k==0);pop();
   }
  }
  for(int k=0;k<54;k++){
   double v=fract(t*(.06+.04*hash(731+k))+hash(k+91)),r=.44+hash(115+k)*2.15;
   V p={910+hash(35+k)*516+8*sin(2*t+k),369-236*v};
   dot(p,r,r*1.08,blue,.29*(1-v));dot(p+V{-.19*r,-.33*r},.54*r,.47*r,chalk,.82*(1-v));
  }
 }
 // Distance and its analytic first derivative. As a gait decelerates,
 // the last swinging foot lowers to rest instead of hanging in mid-air.
 struct Run { double distance, start, end; };
 double drive=1;
 double advance(double t,std::initializer_list<Run> runs){
  double d=0,v=0;
  for(auto r:runs){
   double dt=r.end-r.start,u=sat((t-r.start)/dt);
   d+=r.distance*u*u*(3-2*u);
   v+=6*r.distance*u*(1-u)/dt;
  }
  drive=S(0,12,v);
  return d;
 }
 struct Step {double x,y,lift,roll;};
 Step step(double travel,double period,double phase,double lift,double stance=.64){
  double cycle=fract(travel/period+phase),b=sat((cycle-stance)/(1-stance));
  double off=(stance*.5-cycle+b*b*(3-2*b))*period;
  // The support part is exactly equal and opposite to the world motion.
  double flight=sin(pi*b); flight*=flight*drive;
  return{off,-lift*flight,flight,flight*cos(pi*b)*.64};
 }
 V knee(V hip,V ankle,double a,double b,int bend){
  V ab=ankle-hip,axis=ab.unit();double d=std::max(.01,ab.len());
  double x=(a*a+d*d-b*b)/2/d,h=std::sqrt(std::max(.0,a*a-x*x));
  return hip+axis*x+axis.perp()*(bend*h);
 }
 void lizard(double t,double d,double s,double age,double wet=0){
  double stride=51+s*6,ph=tau*d/stride;
  double breathe=1.05*sin(3.4*t)+.8*sin(ph*2);
  bool armored=age>.5;
  double up=6+4*cos(t*1.44)+2*sin(t*4.2);
  Col body=armored?0x7d7651:0x877b59,hi=armored?0xc4ac7b:0xe0c597;
  shade(-5,1,97,7,.46*(1.-wet));shade(44,1,55,5,.24*(1.-wet));
  if(wet>.001){
   double flip=sin(3.34*t);
   M({-18,-32});C({-47,-49},{-65,-43},{-98,-34+flip*4});
   Q({-98,-34+flip*4},{-122,-39},{-168,-36+flip*6});
   Q({-168,-36+flip*6},{-158,-14},{-171,-5+flip*5});
   C({-114,-5},{-81,-15},{-28,-16});close();
   grad({-80,-33},{-80,-9},0xa8a573,blue,0x484738,wet,.78);
   for(int i=0;i<34;i++){
    double v=i/34.,x=-38-v*121;
    line({x,-21+6*v},{x-13*v,-40+7*sin(v*4)+flip*4*v},straw,.79,.69*wet);
   }
  }
  auto limb=[&](int i){
   bool front=i&1,near=i>=2;
   Step foot=step(d,stride,(near?0:.5)+(front?.5:0),7,.59);
   double h=front?36:-35;
   V a={h,-19+breathe},b={h+(front?8:-4)+foot.x,foot.y-(near?2:7)};
   b=lerp(b,a+V{-24+9*sin(3.47*t+i),11+3*cos(3.47*t+i)},wet);
   if(wet>.001){
    M(a);L(b+V{4,7});Q(b+V{4,7},b+V{-11,4},b+V{-11,-6});L(a);close();
    grad(b+V{0,-6},b+V{0,7},blue,0x7f7b59,straw,.96*wet,.82);
    for(int i=0;i<6;++i)line(a,b+V{-11+i*2.2,-5+1.9*i},straw,.67,.61*wet);
   }
   // The elbow of a sprawling gait opens to the side, with marked foreshortening.
   V m=lerp(a,b,.47)+V{(front?-1.:1.)*(15-3*foot.lift),-1-5*foot.lift};
   Col c=near?body:0x4c4535;
   skin({{a,8},{lerp(a,m,.53),7.1},{m,5.6},{lerp(m,b,.55),4.5},{b,2.9},{b+V{5,0},2.1}},c,near?hi:body,walnut,.58);
   if(near&&wet<.95){
    for(int j=-2;j<=2;j++){
     V z=b+V{11.-std::abs(j),.86*j-.35+foot.roll};bow(b,b+V{5,j*1.8-1},z,c,1.32);
     line(z,z+V{1,.1},burnt,.83);
    }
    shade(b.x,1,11,1.9,.48*(1-foot.lift));
   }
  };
  limb(0);limb(1);
  push({0,breathe});
  double tw=sin(ph*1.03+t*.74),w=armored?1.:0.;
  // Extended axial wave propagating from the ribs out through the tail.
  skin({{{-38,-20},13},{{-68,-20+2*tw},10},{{-92,-17+5*sin(ph-1)},7},{{-115,-12+5*sin(ph-1.8)},5},
  {{-139,-10+7*sin(ph-2.7)},2.6},{{-159,-12+7*cos(ph-2.5)},.26}},body,hi,burnt);
  M({-61,-27});C({-37,-47-w*2},{4,-46-w*3},{36,-39});C({53,-37},{60,-34-up*.4},{77,-34-up*.6});
  C({93,-30-up*.5},{79,-14-up*.5},{55,-15});C({23,-5},{-24,-1},{-56,-16});close();grad({0,-42},{0,-6},hi,body,burnt);
  coat({0,-24},47,14,122,.9,.58);
  for(int j=0;j<26;j++){
   double x=j*5-72,y=-40+.0038*x*x-3*armored;
   if(j<23){
    double h=armored?1.65+6.5*(1-std::abs(x+16)/86)*(1.1+.38*hash(j+68)):1.8;
    M({x-3.8,y+1});Q({x-3.8,y+1},{x-1.5,y-h},{x+1,y-h});L({x+3.1,y+1});close();grad({x,y-h},{x,y+1},straw,body,walnut,.91,.47);
   }
   if(j>1&&j<24){double r=1.4+hash(j)*1.9;dot({x,y+5.2},r,1.72,walnut,.66);dot({x,y+4},r-.3,1.13,straw,.6);}
  }
  push({47,-26-up*.52},1,-.08+.08*sin(t*2)+.06*cos(ph));
  double mouth=(.5+.5*sin(t*3.9))*W(94,96,98,99,t);
  push({6,1},1,.22*mouth);
  M({-1,7});C({16,12},{54,4},{60,1});C({57,9},{17,17},{-1,13});close();grad({0,4},{0,13},walnut,body,hi);pop();
  M({-8,-7});C({7,-17},{15,-16},{23,-12});C({34,-8},{37,-6},{52,-6});Q({52,-6},{65,-10},{67,1});
  C({51,6},{30,3},{15,10});Q({15,10},{2,12},{-6,8});close();grad({0,-13},{0,9},hi,body,0x544d39);
  eye({17,-8},2.5);dot({58,-4.8},1.7,1,walnut);
  bow({7,7},{29,2},{61,2},straw,.77,.67);
  if(armored){for(int j=0;j<13;j++){double x=22+3.1*j,y=6-(j*.24);line({x,y},{x+.7,y+1.7+hash(j+64)},chalk,.9,.72);}}
  for(int j=0;j<15;j++)line({-2+j*1.5,-8.+hash(392+j)*4},{2+j*1.5,-5.+hash(j+43)*6},walnut,.53,.45);
  if(armored){double f=20*W(99,99.3,99.65,99.9,t);if(f>0){bow({64,3},{67+f*.6,3+sin(t*19)*2},{64+f,4},burnt,.91);line({62+f,4},{66+f,2},burnt,.71);}}
  pop();pop();limb(2);limb(3);
 }
 // The tidal lens shrinks toward the open sea, keeping the exposed
 // pectoral fins and the first weight-bearing steps on one shore.
 void shallows(double t){
  auto pool=[&](bool over){
   if(t>88.)return;
   double u=S(75.4,83.7,t),p=S(79.9,87.9,t),x=1180+228*p,rx=338-119*p;
   double y=332+29*u,ry=81-u*46-p*11;
   double alpha=W(74.5,77.3,83.7,87.95,t);
   shade(x,y,rx,ry,alpha*(over?.33:.89),over?0x9bb2a3:0x4a6768);
   for(int i=0;i<114;i++){
    double a=hash(i*4+27)*2-1,d=(hash(i*8+9)*1.98-.99)*std::sqrt(1-a*a);
    if(over&&d<-.23)continue;
    double f=(1-a*a)*(1-d*d)*alpha;
    V q={x+rx*a+5*sin(2*t+i),y+d*ry+1.4*sin(3*t+i*2)};
    double l=12+21*hash(i+40);
    bow(q+V{-l,0},q+V{3*sin(t),1.7*cos(t*3.44+i)},q+V{l,0},i%3?chalk:blue,.62+hash(i),f*(over?.42:.52));
   }
   if(over)for(int k=0;k<37;k++){
    double v=fract(t*.44+hash(k+152)),a=v*pi;
    V pt={x+cos(a)*rx*.77,y+sin(a)*ry*.72+sin(5*t+k)};
    line(pt,pt+V{13.,-1.},chalk,.84,alpha*.72*sin(a));
   }
  };
  pool(false);
  if(t<92.7){
   double f=W(75.5,77.9,90.2,92.65,t);
   if(f>0){
    cairo_push_group(g);
    double d=advance(t,{{255,75.5,81.4},{179,81.8,86.7},{120,87,92.3}});
    double land=S(79.8,83.8,t),water=1-land;
    double x=1428-.748*d,y=368-6*water+water*3.5*cos(3*t);
    push({x,y},.748,.032*water*sin(4*t),-1);
    lizard(t,d,.748,0,water);
    pop();
    if(t<85.4){
     double m=1-S(81,85.4,t);
     ripple(x-32,y-14*water,66,t+.78,m);ripple(x+54,y-5,82,t+.2,m);
     for(int j=0;j<24;j++){
      double f=fract(1.44*t+hash(j+76)),b=hash(j+7);
      V p={x+60+23*f+b*32,y-8-31*f*(1-f)+2*sin(j)};
      dot(p,.72,.82,chalk,(1-f)*m);
     }
    }
    cairo_pop_group_to_source(g);cairo_paint_with_alpha(g,f);
   }
  }
  pool(true);
  if(t>89){
   double f=S(89,92,t);
   cairo_push_group(g);double d=advance(t,{{51,89,93},{164,95,101.5},{45,102,106}});
   push({1318-.91*d,367},.91,0,-1);lizard(t,d,.91,1);pop();cairo_pop_group_to_source(g);cairo_paint_with_alpha(g,f);
  }
 }
 // A small, fleet theropod uses its tail to counter the pitch of its chest.
 // A compressed hock stores the landing, then opens as the toes leave the bank.
 void runner(double t,double d,double look){
  constexpr double stride=148;
  double ph=tau*d/stride,compression=.5+.5*cos(2*ph-2.64);
  double angle=.058*sin(ph*2+.23)-look*.23;
  V hip={0,-76+7*compression*drive+1.2*sin(4*t)};
  Col ochre=0x975e38,cream=0xe8cc94,lichen=0x4d5140;
  shade(-9,1,113,7,.45);
  auto hindleg=[&](int j){
   Step f=step(d,stride,.5*j,24,.441);
   V pad={f.x-7,-3.+f.y-3*j};
   V heel=pad+arc(-2.06-.49*f.lift+.17*cos(ph+j*pi),22.);
   V stifle=knee(hip,heel,44,45,-1);
   skin({{hip,18},{lerp(hip,stifle,.42),15},{stifle,8},{lerp(stifle,heel,.41),7},{heel,4.5},
         {lerp(heel,pad,.58),3.4},{pad,3.1}},j?lichen:ochre,j?ochre:cream,walnut,.93,.48);
   push(pad,1,f.roll);
   for(int k=-1;k<=1;k++){
    V toe={17.-3*std::abs(k),1.+1.3*k};
    line({},toe,walnut,3.6);
    line({0,-.65},toe+V{0,-.8},j?ochre:cream,1.5);
    bow(toe,toe+V{3,-1},toe+V{5,1},walnut,1.42);
   }
   bow({4,0},{6,-8},{3,-10},walnut,1.3);pop();
   shade(pad.x+6,0,18,2.2,.73*(1.-f.lift));
  };
  hindleg(1);
  push(hip,1,angle);
  double sway=6*sin(1.7*t)+4*cos(ph);
  skin({{{-4,-1},16},{{-37,-6},12},{{-71,-4},8},{{-111,-4+.4*sway},5},
        {{-146,-8+.75*sway},3},{{-168,-11+sway},.25}},lichen,cream,burnt,1.03,.6);
  for(int i=0;i<10;i++){
   V p={-35.-i*11,-17.+i*.9+sway*i*i*.007};
   bow(p,p+V{-8.,5.-i*.2},p+V{-11.,12.-i*.7},walnut,3.-i*.19,.72);
  }
  M({-27,-6});C({-22,-26},{19,-25},{44,-21});
  C({55,-16},{61,-7},{53,1});C({39,21},{8,22},{-16,14});close();
  grad({0,-24},{0,19},lichen,ochre,cream,1,.9);coat({22,-3},27,18,112,.6,.55);
  double tip=.13*sin(ph)+.12*cos(t*3.2)-.45*look;
  V chest={39,-6},collar={59,-21},head=collar+arc(-.71+tip,33);
  skin({{chest,15},{collar,11},{lerp(collar,head,.51),8.8},{head,8}},ochre,cream,burnt,.92,.6);
  for(int j=0;j<16;j++){
   V a=lerp(chest,head,j/16.)+V{-8,-8};
   line(a,a+V{-7+2*sin(.9*j+t*7),-3-5*hash(j+3)},j%3?lichen:burnt,1.67,.68);
  }
  push(head,1,-angle+.19+.091*cos(ph*2)+.14*sin(3*t));
  double gape=.34*W(104,104.55,104.78,105.18,t)+.1+.073*sin(3.8*t);
  push({},1,gape);
  M({-4,0});L({35,3});Q({35,3},{16,12},{-4,7});close();grad({0,0},{0,8},burnt,ochre,cream);pop();
  M({-7,-4});C({-4,-15},{8,-14},{19,-8});L({33,-6});Q({33,-6},{38,-3},{35,2});
  C({20,3},{12,-2},{4,5});L({-5,4});close();grad({0,-13},{0,5},lichen,ochre,cream);
  bow({-4,-3},{7,-10},{20,-3},walnut,3.3);
  dot({8,-6},3.4,3,straw);eye({8,-6},2.22);dot({30,-3.6},1.45,.89,walnut);
  for(int j=0;j<8;j++)line({31.-2.6*j,2},{30.-2.6*j,2.7+hash(j+38)},chalk,.73);
  pop();
  for(int j:{-1,1}){
   V a={42,-5},elbow=a+arc(1.97+.18*j*sin(ph),17),hand=elbow+arc(.48+.24*j*cos(ph),17);
   skin({{a,6.4},{elbow,4.2},{lerp(elbow,hand,.47),3.2},{hand,1.7}},j<0?lichen:ochre,cream,walnut,.74);
   for(int h=0;h<3;h++)bow(hand,hand+V{7.-2*h,4.+h},hand+V{8.-3*h,9.+h},walnut,1.32);
  }
  pop();hindleg(0);
  push(hip,1,-.21+.29*sin(ph));
  dot({1,-1},16,18,ochre,.99);coat({1,-1},16,18,88,1.3,.62);
  bow({-13,-10},{7,-25},{17,-5},cream,1.32);pop();
 }
 void pack(double t){
  for(int k:{1,0}){
   double u=t-.64*k,s=k==0?.68:.43;
   double d=advance(u,{{346,97.9,102.68},{662,104.28,108.38}});
   double x=1436-d*s-6*k;
   if(x<730)continue;
   push({x,k==0?377.:346.+k*6.},s,0,-1);
   runner(u,d,W(102.3,103.08,104.24,105.24,u));pop();
   if(u>104.4){
    double weight=W(104.36,105.2,107.46,108.3,u);
    for(int j=0;j<20;j++){
     double z=fract(u*1.6+hash(j+72));
     shade(x+(26+112*z+22*hash(j+104))*s,374.-(k==0?0:25)-z*(1-z)*44*hash(j+60),
           3+14*z,1.3+7*z,.49*weight*(1.-z),straw);
    }
   }
  }
 }
 void pillar(V root,Step f,bool fore,bool near,Col base,Col hi,double radius){
  Col mid=near?base:0x5c5144,light=near?hi:0x847967;
  V foot={root.x+(fore?1:-4)+f.x,(near?0.:-5.)+f.y};
  V ankle=foot+V{-2-5*f.lift,-12};
  V joint=lerp(root,ankle,.57)+V{(fore?-1:1)*(4.1+10*f.lift),-f.lift*1.8};
  double r=radius*(fore?.86:1);
  shade(foot.x,near?0:-4,21,3.5,.61*(1-.83*f.lift));
  shade(foot.x,near?0:-4,r*1.28,1.8,.89*(1.-f.lift));
  skin({{root+V{0,-6},r*1.38},{lerp(root,joint,.29),r*1.29},{lerp(root,joint,.74),r*.92},{joint,r*.92},{lerp(joint,ankle,.54),r*.71},{ankle,r*.74},{foot+V{0,-6},r*.80}},mid,light,walnut,.94,.59);
  // Broad calf modelling must still read when the fine strokes are
  // lost to compression. Let the tendons follow the weight transfer.
  for(int side:{-1,1}){
   auto tendon=[&](double u){
    V top=lerp(root,joint,.61)+V{side*r*.73,0};
    V knee=joint+V{side*r*.86,0};
    V heel=ankle+V{side*r*.56,0};
    return top*((1-u)*(1-u))+knee*(2*u*(1-u))+heel*(u*u);
   };
   for(int j=0;j<4;j++){
    V z={-side*j*.12*r,0};
    bow(tendon(.18)+z,tendon(.54)+z,tendon(.91)+z,j==1?light:walnut,j==1?1.27:.73,j==1?.43:.31);
   }
  }
  for(int j=0;j<4;j++){
   V q=lerp(joint,ankle,.76+j*.1);
   bow(q+V{-r*.65,-1},q+V{.1*r,3},q+V{r*.62,-.2},walnut,.69,.52);
  }
  push(foot,1,f.roll*.78);
  M({-r*.74,-.7});L({-r*.78,-9});C({-r*.34,-14},{r*.68,-13},{r*1.04,-5});L({r*1.11,-1});Q({r*1.11,-1},{r*.63,.5},{-r*.74,-.7});close();
  grad({0,-12},{0,0},mid,mid,walnut,1,.77);
  for(int j=0;j<3;j++){
   V toe={r*(.24+j*.32),-2.8+.29*j};
   dot(toe,r*.16,2.86,walnut,.81,-.25);
   dot(toe,r*.123,2.28,near?0xd8b785:0x908169,.8,-.25);
   dot(toe+V{-.36,-1.05},r*.096,.49,light,.84);
  }
  pop();
 }
 // Register one contiguous patch of the original engraved ribcage to the
 // thorax. Keep its grain inside the contour and independent of the legs.
 void flank(Col light,Col back){
  M({-77,-103});C({-76,-124},{-52,-137},{-19,-137});
  C({9,-137},{42,-122},{65,-135});C({79,-128},{82,-105},{65,-82});
  C({47,-53},{5,-44},{-34,-58});C({-56,-65},{-73,-78},{-77,-103});close();
  push();cairo_clip(g);
  auto d=cairo_pattern_create_linear(0,-137,6,-52);
  stop(d,0,light,1);stop(d,.25,back,1);stop(d,.53,0xb69f7a,1);
  stop(d,.79,0x786443,1);stop(d,1,0x352e24,1);
  cairo_set_source(g,d);cairo_paint(g);cairo_pattern_destroy(d);
  if(auto s=copper().atlas){
   push({0,-96},.84,0,-1);
   cairo_set_source_surface(g,s,-224,-473);
   cairo_paint_with_alpha(g,.69);pop();
  }
  shade(0,-89,57,32,.44,light);
  shade(3,-55,61,24,.62,walnut);
  // Discontinuous pigment marks follow the back into the lower rib cage.
  for(int i=0;i<18;i++){
   double x=-73+i*8.4+hash(i+8)*4,y=-134+.0046*(x+11)*(x+11);
   double len=11+17*hash(i+21),dx=6*hash(i+34)-4;
   M({x-4,y-8});Q({x-4,y-8},{x-8,y+len*.6},{x+dx,y+len});
   Q({x+dx,y+len},{x-1,y+len*.26},{x+5,y-8});close();fill(0x463322,.26);
   for(int j=0;j<4;j++){
    int id=i*17+j+91;
    V p={x+3*hash(id)-1.5,y+len+hash(id+11)*9};
    dot(p,.71+hash(id+21),1.09+hash(id+8),j%2?light:walnut,.47,.26);
   }
  }
  for(int i=0;i<22;i++){
   double x=-39+i*3.7+1.8*hash(i+41),h=-113+hash(i+16)*23;
   double end=-58.-8.*hash(i+19),flex=7+4*hash(i+77);
   bow({x,h},{x-flex,-76},{x+5,end},walnut,.94,.43);
   bow({x+1,h},{x+1-flex,-77},{x+6,end-1},light,.73,.43);
  }
  for(int j=0;j<5;j++)bow({-47.,-70.+j*1.8},{4.,-46.+j*.84},{49.,-71.+j*2.},j%2?light:walnut,.76,.42);
  // Cross the broad patches with fine stipple so the tones of the crest,
  // hips and neck meet without a stripe of bare underpainting.
  for(int block=0;block<3;block++){
   for(int i=0;i<120;i++){
    int id=394*block+17*i;
    V p={hash(id)*155-77,hash(id+2)*68-137};
    V q=p+V{-1.8+hash(id+5),.9+3.9*hash(id+19)};
    M(p);L(q);
   }
   stroke(block==2?light:walnut,.56+.37*block,.38);
  }
  coat({-4,-92},63,34,170,.71,.31);
  pop();
  M({-75,-110});C({-69,-132},{-42,-137},{-19,-137});
  C({9,-137},{42,-122},{65,-135});stroke(walnut,1.3,.84);
  M({-73,-111});C({-66,-131},{-39,-135.6},{-19,-135.6});
  C({10,-135.6},{40,-119},{65,-133});stroke(light,1.52,.94);
 }
 // The jaw, eye and crown have their own contours. This avoids a hard
 // rectangular edge where the original head engraving met the neck.
 void sauropodHead(double t,Col light,Col back){
  double jaw=.7+.7*sin(5*t);
  M({-7,2});C({2,13},{7,10+jaw},{19,9+jaw});Q({19,9+jaw},{23,8},{20,5});L({6,1});close();
  grad({0,3},{0,10},burnt,back,straw,1,.78);
  auto crown=[&](){
   M({-10,-3});C({-8,-10},{-2,-13},{6,-11});C({10,-10},{11,-6},{17,-5});
   C({22,-5},{24,1},{21,5});C({15,7},{9,3},{5,4});
  };
  crown();C({-6,8},{-14,3},{-10,-3});close();
  grad({0,-11},{0,6},light,back,burnt,1,0);
  crown();stroke(walnut,.84,.9);
  shade(2,-4,7,5.4,.68,walnut);
  bow({-6,-7},{-1,-14},{8,-8},light,1.57,.95);
  bow({-5,1},{-2,-2},{-5,-6},walnut,.91,.63);
  bow({-4,0},{-1,-3},{-4,-6},light,.67,.62);
  for(int j=0;j<5;j++)
   bow({-9.+j,-.3*j},{-6.+j,-2},{-7.+j,-6.},j%2?light:walnut,.59,.53);
  eye({2.9,-4.9},1.72);
  bow({7,-4},{9,-1},{16,-1},light,1.15,.83);
  dot({18,-1.3},1.41,1.01,walnut,.98,.18);
  bow({2,6},{7,2},{20,5},walnut,1.08,.93);
  bow({7,6.6+jaw},{15,9.6+jaw},{20,7.5+jaw},straw,1.13,.92);
  for(int i=0;i<7;i++)line({7.+i*1.74,1.+hash(i+83)},{8.+i*1.74,3},walnut,.71,.46);
 }
 void sauropod(double t,double d,double age){
  double ph=tau*d/88,heave=2*sin(2*ph)+1.07*sin(t*2.3);
  Col back=age>.7?0x8d7c60:0x988962;
  Col light=age>.7?0xddc8a3:0xe1ca8c;
  shade(5,1,96,10,.51);shade(28,0,132,4,.27);
  auto leg=[&](int i){
   bool front=i&1;
   V p={front?43.:-39.,(front?-91.:-86.)+heave};
   pillar(p,step(d,88,(i>=2?0:.5)+(front?.23:0),13,.69),front,i>=2,back,light,14);
  };
  leg(0);leg(1);
  push({0,heave});
  double w=sin(.97*t+age),m=sin(.97*t+age-1.24);
  skin({{{-261,-86+15*cos(t-1.3)},.41},{{-237,-76+12*sin(t-1)},1.9},{{-204,-68+10*m},3.1},{{-164,-69+8*w},5},{{-122,-84+3*w},10},{{-77,-96},17},{{-35,-98},26}},back,light,walnut,1);
  // The neck turns to browse a branch, then follows the juvenile's gaze.
  double bend=age>.72?W(111,114,115,118,t)*.42+W(118,120.2,121.5,124,t)*.31:W(112,115,117,121,t)*.34;
  V a={37,-101},b=a+arc(-.55+.41*bend,45),c=b+arc(-1.07+bend+.09*sin(t),47);
  V e=c+arc(-1.21+1.48*bend+.07*sin(t-.33),44),f=e+arc(-.57+1.33*bend+.16*sin(1.65*t),31);
  skin({{a,30},{b,21},{c,14.4},{e,9.7},{f,8.2}},back,light,walnut,.92,.31);
  // Prominent scales on the dorsal ridge and folds under the throat
  // sit in the moving local frame of each cervical joint.
  V joints[]={a,b,c,e,f};double widths[]={30,21,14.4,9.7,8.2};
  for(int j=0;j<4;j++){
   V along=(joints[j+1]-joints[j]).unit(),normal=along.perp();
   for(int i=0;i<9;i++){
    int id=j*9+i;
    double u=(i+.21+.53*hash(id+76))/9.;
    double r=widths[j]*(1-u)+widths[j+1]*u;
    V p=lerp(joints[j],joints[j+1],u);
    V scale=p-normal*(r*(.47+.16*hash(id+9)));
    double rr=(.54+.63*hash(id+2))*(.84+.114*r);
    dot(scale,rr,rr*1.41,burnt,.68,-.18);
    dot(scale-normal*.53,rr*.47,rr*.61,straw,.53);
    bow(p-normal*(r*.34),p+along*(r*.22)+normal*(r*.12),
        p+normal*(r*.81),walnut,.86,.47);
    bow(p-normal*(r*.32)+along,p+along*(1+r*.22)+normal*(r*.12),
        p+normal*(r*.65)+along,light,.72,.39);
    for(int k=0;k<5;k++){
     V q=p+normal*((hash(id*5+k)-.52)*r);
     line(q,q+normal*1.64+along*(1.1+hash(id*3+k)),k%2?light:walnut,.81,.47);
    }
   }
  }
  push(f,1,.09+.17*sin(t*2.2)+bend*.69);
  sauropodHead(t,light,back);
  pop();
  flank(light,back);
  pop();
  leg(2);leg(3);
  // Sweeping muscle planes blend the femur and scapula into the torso.
  for(int j=0;j<2;j++){
   V p={j?43.:-39.,(j?-93.:-86.)+heave};
   push(p,1,(j?.07:-.13)+.12*sin(ph+j*pi*.5));
   shade(-7,-12,31,34,.38,walnut);
   M({-17,13});C({-28,-8},{-8,-31},{1,-32});C({13,-34},{24,-9},{16,14});C({9,29},{-11,35},{-17,13});close();
   grad({-19,-20},{19,9},light,back,burnt,.72,0);
   shade(1,-11,17,22,.37,light);
   for(int i=0;i<18;i++){
    double x=i*1.62-14.+hash(i+5),end=1.+21*hash(i+93);
    bow({x*.62,-27.+13*hash(i+5)},{x*1.24-8,-11},{x*.87+1,end},i%3?walnut:straw,i%3?.75:1.05,.36);
   }
   bow({13,-22},{22,-4},{16,15},walnut,1.12,.68);
   bow({-6,-26},{-22,-8},{-17,8},light,1.37,.87);
   coat({1,-9},13,20,49,.44);pop();
  }
 }
 void grove(double t){
  double d=advance(t,{{92,107.5,114},{51,115.5,122}});
  push({1219+.46*d,341},.46,0,1);sauropod(t+1.3,d,.61);pop();
  push({1251-.81*d,366},.81,0,-1);sauropod(t,d,.9);pop();
  double n=advance(t,{{134,109.1,115},{142,116,122}});
  push({1156-.42*n,374},.42,0,-1);sauropod(t+.51,n,.37);pop();
 }
 void horns(double t,double d,double age){
  double ph=tau*d/95,heave=sin(2*ph)*2.35+1.2*sin(t*2.7);
  Col base=age>.7?0x916842:0xab8a5f,hi=age>.7?0xe7ca92:0xf6dca3;
  shade(-4,0,110,10,.49);shade(58,0,96,4,.19);
  auto leg=[&](int i){
   bool front=i&1;
   V p={front?48.:-53.,(front?-83.:-87.)+heave};
   pillar(p,step(d,95,(i>=2?0:.5)+(front?.29:0),16,.64),front,i>=2,base,hi,18);
  };
  leg(0);leg(1);
  push({0,heave});
  double u=9*sin(.94*t),v=12*sin(.94*t-1);
  skin({{{-53,-96},31},{{-91,-92},24},{{-121,-77+u*.41},17},{{-149,-61+u},10},{{-175,-53+v},4.4},{{-189,-53+v},.41}},base,hi,walnut,1.3);
  M({-97,-88});C({-92,-143},{-38,-167},{5,-155});C({44,-146},{81,-124},{100,-124});
  C({135,-113},{128,-64},{78,-60});C({37,-43},{-33,-36},{-78,-58});Q({-78,-58},{-98,-65},{-97,-88});close();
  grad({0,-155},{0,-38},hi,base,burnt,1,1.3);
  for(int j=0;j<27;j++){
   double x=-85.+6*j,y=-151+.008*(x+15)*(x+15)+hash(j+2)*3;
   if(j<23){dot({x,y},3,4.5,0x473429,.57);dot({x+.3,y-1},1.9,2.5,hi,.79);}
   bow({x,y+9},{x-7,y+21},{x-2,y+38},walnut,1.16,.23);
  }
  coat({-4,-98},76,39,304,.64,.32);pop();
  leg(2);leg(3);
  for(int j=0;j<2;j++){
   push({j?48.:-53.,(j?-83.:-87.)+heave},1,.05+.19*cos(ph+j*1.52));
   M({-23,23});C({-34,-6},{-22,-40},{-4,-45});C({20,-50},{28,-11},{21,18});C({19,27},{-17,31},{-23,23});close();
   grad({-20,-36},{17,14},hi,base,burnt,1,0);
   bow({-23,21},{-36,-28},{-6,-45},walnut,1.52,.63);
   coat({0,-11},21,28,102,.45);pop();
  }
  double raise=S(136.8,138.7,t),graze=age>.7?W(126.1,128,130.8,133,t):W(128,130.4,133.5,135,t);
  double look=.081*sin(ph)+.047*sin(t*2.4)+.36*graze-.49*raise+.34*S(140,141.3,t);
  push({84,-96+heave+graze*6},1,look);
  push();
  M({-37,-132});L({183,-132});L({183,74});L({65,69});L({49,33});
  Q({49,33},{35,31},{12,44});Q({12,44},{-6,48},{-28,30});close();cairo_clip(g);
  bool head=skull({995,453},1.06,834,332,195,180,1,13);
  pop();
  if(!head){
   dot({17,-18},46,68,base,1,-.31);dot({79,5},65,32,base);
   skin({{{71,-20},9},{{89,-39},6},{{139,-65},.22}},hi,straw,burnt);
   skin({{{120,-6},7},{{131,-24},.41}},hi,straw,burnt);eye({82,-9},3.4);
  }
  for(int j=0;j<7;j++)bow({-27.+j*3,24},{-17.+j*3,37},{-10.+j*3,39},walnut,.87,.59);
  // A sudden snort when the approaching light catches the horns.
  for(int j=0;j<12;j++){
   double s=fract(t*.86+j*.078);
   shade(126+76*s,15+32*s+sin(j*2.1)*8*s,6+s*16,6+s*11,.37*(1-s)*W(136.2,137,140.3,141,t),chalk);
  }
  pop();
 }
 void cretaceous(double t){
  double d=advance(t,{{198,125.1,130.42},{62,131.7,136.7},{399,140,144.3}});
  push({929+.72*d,365},.72,0,1);horns(t,d,1);pop();
  double n=advance(t,{{188,122,128},{201,129.3,136},{545,139.5,143.9}});
  push({941+.376*n,378},.376,0,1);horns(t-.63,n,.4);pop();
  for(int j=0;j<39;j++){
   double z=fract(.6*t+hash(792+j));
   shade(1103+316*S(140,144,t)-69*z+85*hash(93+j),371-z*hash(321+j)*43,12+25*z,4+9*z,.29*(1-z)*S(140,141.1,t),straw);
  }
 }
 void shrew(double t,double d,double survey){
  double f=tau*d/66,bob=sin(2*f)*2.2+.49*sin(t*12);
  shade(-4,0,84,6,.56);
  V hip={-31,-25+bob};
  auto leg=[&](int i){
   bool front=i&1,near=i>=2;
   Step q=step(d,66,(near?.0:.5)+(front?.46:0),10,.52);
   V a=front?hip+arc(-.86*survey,55):hip;
   V b={a.x+(front?1:-7)+q.x,q.y-(near?1:4)};
   if(front){b=b+V{14,-46}*survey;}
   V c=lerp(a,b,.48)+V{(front?-1.:1.)*(9+5*q.lift),-4*q.lift};
   Col k=near?0x8a6649:0x413026;
   skin({{a,front?7.:11.},{c,front?4.:6.7},{b,2.3},{b+V{6,0},1.9}},k,0xb89066,walnut,.57,.24);
   for(int j=-1;j<=1;j++)bow(b,b+V{8,-2.+j},b+V{11.+j,.87*j+survey*2},burnt,1);
  };
  leg(0);leg(1);
  double sw=sin(t*2.3-.62),sw2=cos(t*2.6);
  skin({{hip+V{-11,-1},4},{{-67,-15+bob},3.5},{{-89,-5},2.5},{{-110,-4+2.5*sw},1.8},{{-132,-5+sw2*3},1.4},{{-158,-6+4.2*sw},.19}},0x946449,straw,walnut,.74,.17);
  push(hip,1,-.86*survey);
  M({-24,4});C({-24,-25},{6,-35},{37,-24});C({53,-17},{70,-16},{89,-10});
  C({107,9},{80,14},{57,17});C({24,14},{9,20},{-16,10});close();
  grad({0,-26},{0,16},0x5c412c,0x95714e,straw,.99,1.04);
  coat({22,-6},41,17,259,1.23,.54);
  push({71,-3},1,.13+.12*sin(t*6.6)+.11*cos(f)+.47*survey);
  if(!skull({128,755},.48,6,699,138,113)){
   dot({13,2},25,14,burnt);dot({12,-9},6,7,walnut);
   skin({{{20,3},11},{{39,8},6},{{55,12},1.2}},burnt,gold,walnut);eye({24,-2},2.4);
  }
  dot({54,17+1.21*sin(t*18)},1.86,1.61,walnut);
  for(int j=0;j<7;j++)bow({44,14},{48,4.+j*3},{60+j*1.6,5.+j*3.4+1.34*cos(t*18)},burnt,.53,.84);
  pop();pop();leg(2);leg(3);
 }
 // At the first return after the ash, fungal fruiting bodies uncurl on
 // the decomposing bank. Spores rise in a shared eddy above their gills.
 void regrowth(double t){
  for(int k=0;k<15;k++){
   double u=t-148.43-3.6*hash(46+k),growth=S(.1,2.94,u);
   if(growth<.009)continue;
   double open=S(2.13,3.52,u),scale=.28+.53*hash(k+15);
   double x=989+178*hash(k+49),y=344.+1.67*k;
   double lean=5*sin(4.1*k)+.42*sin(t*2.2+.6*k);
   V base={x,y},bud=base+V{lean,-37*scale}*growth;
   shade(x,y,19*growth,3,.57);
   bow(base,lerp(base,bud,.5)+V{-6.,-2.}*growth,bud,walnut,6.6*scale*growth);
   bow(base,lerp(base,bud,.5)+V{-5.,-2.}*growth,bud,straw,4.9*scale*growth);
   push(bud,scale*(.3+.7*growth),.032*sin(k*3+t*2)+lean*.019);
   double radius=5+(10+7*hash(43+k))*open,h=13-3*open;
   M({-radius,0});C({-radius*.83,-h*1.47},{.91*radius,-h*1.5},{radius,0});
   Q({radius,0},{0,2},{-radius,0});close();grad({0,-h},{0,0},straw,0x9b693f,0x553a2b);
   dot({},radius,2.6,0x673f26);dot({0,-.62},radius*.97,1.97,0xf0cb90);
   for(int j=-5;j<=5;++j)line({j*.169*radius,-1.33},{j*.12*radius,1.11},burnt,.69,.8);
   for(int j=0;j<9;++j){
    double v=hash(12+j)*1.4-.7;
    line({radius*v,-6+3*v*v},{radius*v*1.18,-3+v*v},0xeec48b,.83,.6);
   }
   pop();
   for(int j=0;j<8;j++){
    double age=fract(u*.39+hash(j+k*23+99));
    V spore=bud+V{15*(hash(k+23*j)-.5)-104*age*age+13*sin(t*2.7-age*6)*age,31*age-119*age*age};
    double r=.41+.9*hash(k+11*j+56);
    dot(spore,r,r,chalk,open*sin(age*pi));
   }
  }
 }
 void recovery(double t){
  double d=advance(t,{{210,151.3,154.7},{173,156,158.1},{198,162,165.2},{211,167.5,170}});
  push({1426-.598*d,369},.598,0,-1);
  shrew(t,d,W(158.2,159,161,162,t)+W(165.3,165.8,166.8,167.3,t));pop();
  double d2=advance(t,{{352,153.8,157.2},{303,161.9,164.5},{282,167,170}});
  push({1460-.41*d2,351},.41,0,-1);
  shrew(t+.54,d2,W(159.8,160.3,161.3,161.8,t));pop();
  // A dragonfly hunts above the wet bank. A change in direction
  // foreshortens its abdomen as both pairs of wings beat out of phase.
  double hover=W(156.7,158.86,160.3,162.7,t);
  double a=t-151.;
  V pos=lerp({1438.-31*a+47*cos(t*1.21),276+31*sin(t*1.72)},
      {1157+11*cos(3.15*t),292+5*sin(4.81*t)},hover);
  double turn=cos(t*1.21+.44);
  push(pos,1.07,-.12+.25*sin(t*3.29));
  cairo_scale(g,.14+.86*std::abs(turn),1.);
  if(turn<0)cairo_scale(g,-1,1);
  for(int z:{-1,1}){
   for(int i=0;i<2;i++){
    double phi=sin(35.5*t+.9*i+z*.15);
    push({2.-i*6,-1},1,z*(.62+.66*phi)+.45*i);
    M({0,0});C({-9,-2},{-23,-8},{-32,-6});
    C({-42,-1},{-18,4},{0,0});close();
    grad({-10,-7},{-10,3},chalk,0xd4c8a9,0x948066,.74,.84);
    line({0,0},{-31,-3},burnt,.61,.63);
    for(int j=0;j<6;j++)line({-8.-3*j,-.75-.27*j},{-11.-3*j,-5.},walnut,.45,.68);
    pop();
   }
   if(z==-1){
     for(int i=0;i<8;i++){
      dot({-4-i*3.7,1+.34*i+.26*sin(i*.8+t*7)},2.5,1.47,0x394236);
      dot({-4.3-i*3.7,.5+.34*i},1.5,.81,0xabac7a);
     }
     dot({0,0},6,3.7,burnt);dot({7,0},3.4,3.5,walnut);
     dot({7,-1},2.34,2.52,0x698178);dot({8,-2},1.09,.72,chalk);
     for(int j=0;j<3;j++)bow({1.-j*2,2},{5.-j*3,9},{8.-j*3,6},walnut,.83);
   }
  }
  pop();
  // Small insects fly at a different scale.
  for(int i=1;i<4;i++){
   double u=t+i*.67;
   V a={1316+51*sin(1.55*u)-22*(t-151)+33*i,292+38*cos(1.67*u)+7*sin(4.5*u)-17*i};
   push(a,.89-.12*i,.52*cos(u*1.1),cos(u*1.55)>0?1:-1);
   dot({0,0},6.1,1.35,walnut);dot({5.6,-1},2.1,1.9,burnt);
   for(int k=0;k<2;k++){
    double h=sin(22.1*u+.67*k)*.96;
    M({1,-1});C({-2,-4-7*h},{-9,-5-14*h},{-12,-2-10*h});Q({-12,-2-10*h},{-11,-1-6*h},{1,-1});close();
    grad({0,0},{-9,-8},0x9e7649,straw,chalk,.72,.57);
   }
   pop();
  }
 }
 void wool(double t,double d,bool adult,double reach){
  double ph=tau*d/103,weight=2*sin(2*ph)+1.06*cos(2.33*t);
  Col fur=adult?0x865735:0x996e46,hi=adult?0xcea676:0xdec093;
  shade(15,0,126,9,.46);shade(59,0,111,4,.27);
  auto leg=[&](int i){
   bool front=i&1;
   V p={front?53.:-60.,(front?-98.:-91.)+weight};
   Step f=step(d,103,(i>=2?0:.5)+(front?.32:0),16,.675);
   pillar(p,f,front,i>=2,fur,hi,19.7);
   if(i>1){
    V ankle={p.x+(front?1:-4)+f.x,f.y-14};
    V c=lerp(p,ankle,.46);
    skin({{p,27},{c,20},{lerp(p,ankle,.79),15.3},{ankle,14.4}},fur,hi,walnut,.88,.43);
    coat(c,16,25,94,.48,.6);
   }
  };
  leg(0);leg(1);
  push({0,weight});
  double sway=sin(t*2.9);
  skin({{{-79,-126},3.3},{{-105,-99},2.8},{{-105+sway*6,-71},2.3},{{-107+sway*10,-59},5.3},{{-102+sway*15,-48},.5}},fur,hi,walnut);
  M({-97,-91});C({-99,-127},{-75,-145},{-43,-151});C({-1,-160},{33,-191},{71,-176});
  C({95,-171},{103,-144},{92,-104});C({87,-74},{73,-56},{44,-53});C({-9,-45},{-56,-47},{-81,-63});C({-92,-73},{-96,-78},{-97,-91});close();
  grad({-42,-165},{0,-49},hi,fur,0x483124,1,1.1);
  coat({0,-105},86,52,578,.61,.38);coat({52,-141},36,28,159,.51,.63);
  // The shaggy guard hairs lag the body by a fraction of the step.
  for(int j=0;j<119;j++){
   double x=-72.+151*(j+hash(j+43))/119,y=-54-.0022*x*x,h=1+9*hash(j+62);
   bow({x,y-8},{x-2,y-1},{x-3+1.6*sin(ph-.08*x),y+h},j%7?burnt:gold,.8+1.4*hash(48+j),.65);
  }
  pop();
  leg(2);leg(3);
  for(int j=0;j<2;j++){
   push({j?53.:-60.,(j?-98.:-91.)+weight},1,.03+.13*sin(ph+j*1.7));
   M({-23,28});C({-34,-9},{-18,-48},{-2,-49});C({27,-45},{30,-5},{23,24});Q({23,24},{1,39},{-23,28});close();
   grad({-20,-42},{23,29},hi,fur,0x5b3824,1,0);
   coat({0,-9},21,34,198,.73,.48);pop();
  }
  // Back tusk, jointed proboscis and near tusk inhabit different depth planes.
  push({101,-135+weight},1,.036*sin(ph)+.051*cos(t*1.35)-.058*reach);
  auto ivory=[&](bool near){
   if(!adult)return;
   push({near?0.:11.,near?0.:-5.},near?1:.9,near?0:-.06);
   M({28,17});C({47,63},{93,78},{117,43});C({130,25},{125,4},{103,-7});
   C({143,2},{135,57},{96,68});C({63,79},{27,57},{15,23});close();
   grad({0,10},{0,71},near?chalk:straw,near?0xffedca:0xd4b990,near?0xcfaf78:0x9b7750,1,.85);
   M({25,24});C({37,55},{89,81},{117,48});stroke(chalk,1.45,.79);
   pop();
  };
  ivory(false);
  double u=sin(t*1.77),v=sin(t*1.77-.93),lift=W(184,186.4,187.3,189,t);
  V a={30,4},b=a+arc(1.18-.23*reach+.11*u-.45*lift,31);
  V c=b+arc(1.42-.42*reach+.18*v-.88*lift,34);
  V e=c+arc(1.55-.31*reach+.34*v-1.61*lift,30);
  V h=e+arc(1.55+.46*sin(t*2.1)+.36*reach-2.61*lift,19);
  V z=h+arc(2.19+1.17*cos(t*1.85)-3.28*lift,11);
  skin({{a,18},{b,13.4},{c,10.7},{e,8.6},{h,7.5},{z,4.6}},fur,hi,0x38281f,.98,.78);
  for(int i=0;i<30;i++){
   double f=i/29.;
   V p=f<.33?lerp(a,b,f*3):f<.67?lerp(b,c,f*3-1):lerp(c,e,f*3-2);
   double r=9-4.4*f;
   bow(p+V{-r,-1},p+V{0,2.5},p+V{r,-.4},walnut,.77,.73);
  }
  M({-33,-30});C({-24,-64},{20,-56},{33,-37});C({44,-22},{51,-3},{44,17});C({37,38},{9,42},{-17,32});Q({-17,32},{-45,9},{-33,-30});close();
  grad({0,-48},{0,39},hi,fur,0x4e301e,1,1);
  push();M({-46,-53});L({52,-53});L({52,8});L({15,17});L({1,43});L({-32,42});close();cairo_clip(g);
  if(!skull({546,680},.74,470,606,137,136,1,36))eye({17,-7},2.86);
  pop();
  push({-13,-23},1,.12*sin(3.4*t)+.21*reach);
  M({4,-3});C({-11,-14},{-29,-5},{-28,15});Q({-28,15},{-21,37},{-7,36});C({-2,24},{-6,13},{4,-3});close();
  grad({-20,-4},{-4,37},hi,fur,walnut,.99,.91);
  bow({-3,2},{-16,-2},{-13,23},walnut,2,.73);coat({-15,12},7.6,13,31,.43);pop();
  ivory(true);pop();
 }
 void ice(double t){
  double h=advance(t,{{189,169,176.8},{57,179.3,182.5},{146,184.9,191.4}});
  push({1421-.5*h,344},.5,0,-1);wool(t+.76,h,true,.14);pop();
  double d=advance(t,{{181,169.8,177.3},{71,178.4,182.8},{176,184.3,191}});
  push({1344-.795*d,367},.795,0,-1);wool(t,d,true,W(174.2,177,180.2,183,t));pop();
  double n=advance(t,{{242,169.1,177.3},{126,178.4,183},{342,184.3,191}});
  push({1221-.431*n,380},.431,0,-1);wool(t+.27,n,false,.14);pop();
 }
 void stag(double t,double d,double graze,bool rack,double water){
  double ph=tau*d/109,heave=2.2*cos(ph*2)+1.1*sin(2.8*t);
  Col fur=rack?0x955d36:0xaf814d,hi=0xe1ba81;
  shade(0,0,92,8,.46);
  auto leg=[&](int i){
   bool fore=i&1,near=i>=2;
   Step f=step(d,109,(near?0:.5)+(fore?.21:0),21,.595);
   V root={fore?45.:-51.,(fore?-92.:-97.)+heave};
   V hoof={root.x+f.x+(fore?1:0),-3+f.y-(near?0:5)};
   V pastern=hoof+V{-3-7*f.lift,-7};
   V elbow=lerp(root,pastern,.55)+V{fore?1.5+9*f.lift:-7-6*f.lift,-1.-2*f.lift};
   V hock=lerp(root,pastern,.289)+V{fore?-5.2+2.7*f.lift:10.+5*f.lift,fore?1.9:-2.};
   V haunch=lerp(root,hock,.31);
   skin({{root,fore?13.:17.},{haunch,fore?11.:15.},{hock,fore?7.:10.},{lerp(hock,elbow,.61),fore?4.8:6.},{elbow,4.6},{lerp(elbow,pastern,.46),2.85},{pastern,3.2},{hoof,3.7}},near?fur:burnt,near?hi:0x956843,walnut,.9);
   push(hoof,1,f.roll);M({-4,2});L({-2,-4});L({3,-4});L({8,2});close();fill(walnut);line({2,-3},{6,1},straw,.82,.62);pop();
   if(near){
    shade(hoof.x,0,11,3,.62*(1-f.lift));
    if(water>.01)ripple(hoof.x,-1,26,t+i,.9*water);
   }
  };
  leg(0);leg(1);
  push({0,heave});
  push({-71,-118},1,.28*sin(t*4.6));
  M({0,0});Q({0,0},{-18,2},{-12,24});Q({-12,24},{-5,14},{4,14});close();
  grad({-6,1},{-10,21},hi,fur,straw,.97,.72);pop();
  M({-78,-98});C({-82,-118},{-64,-130},{-45,-130});C({-25,-129},{15,-125},{46,-133});C({77,-138},{83,-93},{53,-80});C({30,-61},{3,-73},{-21,-75});C({-49,-74},{-74,-79},{-78,-98});close();
  grad({0,-130},{0,-73},hi,fur,0x583a24,.99,1.03);coat({-8,-100},57,25,214,.59,.48);
  push({47,-105},1,graze*1.76+.053*cos(2.3*t)+.036*sin(ph));
  M({-8,-20});C({13,-28},{31,-40},{40,-62});L({67,-52});C({64,-18},{44,5},{11,20});Q({11,20},{-15,17},{-8,-20});close();
  grad({0,-52},{51,-8},hi,fur,0x4d321f,1,.86);
  coat({34,-22},14,24,81,.56);push({51,-57},1,-.09-.72*graze+.041*sin(t*3.1));
  push();
  M({-21,-29});L({29,-21});L({63,-10});L({65,18});L({25,24});
  Q({25,24},{17,27},{2,21});L({-26,18});close();
  if(rack)cairo_rectangle(g,-112,-94,186,82);
  cairo_clip(g);
  bool face=skull({978,1013},.728,900,rack?884:970,217,rack?160:74,1,23);
  pop();
  if(!face){
   dot({21,-5},27,14,burnt,1,.19);dot({2,-21},5,12,burnt,1,-.51);eye({24,-11},2.3);
   for(int j=0;j<3;j++)bow({14,-17},{-11,-27},{-17.+j*12,-50.+j*4},walnut,1.64);
  }
  pop();pop();pop();leg(2);leg(3);
  for(int j=0;j<2;j++){
   push({j?45.:-51.,(j?-92.:-97.)+heave},1,.09+.15*cos(ph+j*1.52));
   double r=j?12.:17.;
   M({-r,17});C({-r-2,-4},{-r,-24},{-1,-26});C({r,-27},{r+4,-5},{r,16});Q({r,16},{0,19},{-r,17});close();
   grad({-13,-15},{16,11},hi,fur,burnt,.95,0);
   coat({0,-4},r*.79,18,60,.4,.4);pop();
  }
 }
 void floodplain(double t){
  for(int j=0;j<3;j++){
   double start=196.6-j*.34,d=advance(t,{{j==2?73.:150.,189,194.2},{j==2?427.:748.,start,205.3}});
   double s=j==2?.74:.49-j*.12;
   double x=(j==2?1282:1213-j*78)-s*d;
   double y=j==2?369:344-j*9;
   double graze=W(191.6+j*.41,193.5+j*.32,195.6-j*.31,196.6-j*.35,t);
   push({x,y},s,0,-1);stag(t+.61*j,d,graze,j!=0,S(195,198,t));pop();
   if(t>195){
    for(int k=0;k<19;k++){
     double u=fract(t*1.98+hash(45+k)),f=W(195,198,204,205,t);
     double v=-4*u*(1-u)*hash(k+1)*21;
     dot({x+87*u+59*hash(32+k)-32,y+v+2},.9,1.38,chalk,f*.92,-.48);
    }
   }
  }
 }
 // The first breath is visible before the first rain. Keep the water in
 // front of the animal and let the flukes leave the surface last.
 void sounding(double t){
  double u=t-14.7, rise=W(-2.04,-.15,.34,2.46,u), dive=W(.91,2.33,2.5,4.3,u);
  double water=366+1.3*sin(2.1*t),x=1176-29*u;
  push({x,water},1,0,-1);
  const Col slate=0x424f4b,deep=0x263536,sheen=0xb6b49b;
  shade(0,4,156,16,.54*(rise+dive),slate);
  push();
  M({-270,-148});L({240,-148});
  for(int i=60;i>=-66;i--) L({i*4.,1.5*sin(i*.54-5.2*t)+.84*cos(1.3*i+4*t)});
  close();cairo_clip(g);
  push({0,35-40*rise},1,.38*S(.21,2.2,u)-.06*rise);
  M({-114,12});C({-87,1},{-86,-12},{-88,-18});
  Q({-88,-18},{-80,-20},{-71,-14});C({-44,-24},{9,-28},{45,-23});
  C({64,-18},{95,-19},{110,-9});Q({110,-9},{119,3},{86,11});
  C({14,32},{-78,27},{-114,12});close();
  grad({0,-24},{0,11},sheen,slate,deep,1,1.1);
  M({-70,-13.2});C({-45,-22},{-2,-27},{42,-21});stroke(chalk,1,.57);
  coat({-4,-12},66,9,104,.18,.29);
  for(int i=1;i<63;i++){
   double x=137*hash(211+i)-59,y=-22+.00145*x*x+21*hash(74+i);
   bow({x,y},{x+2,y-1},{x+4,y+1},i%3?deep:chalk,.43+.53*hash(i),.36);
  }
  for(int i=0;i<11;i++){
   V p={52+i*5.,-16+.62*i+2.2*sin(i*3.8)};
   dot(p,1.75,1.3,deep);dot(p+V{0,-.8},1.62,.71,sheen);
  }
  bow({49,-1},{76,-10},{109,-5},deep,1.51);
  eye({42,-2},1.64);
  dot({30,-23},6.6,1.6,deep);
  pop();
  // Peduncle and two tapering flukes, projected as the back pitches in.
  push({-69-8*dive,45-94*dive},1,.24*sin(1.25*u));
  skin({{{38,86},12},{{22,54},11},{{8,35},8},{{0,5},6}},slate,sheen,deep,.72,.32);
  for(int side:{-1,1}){
   push({},1,0,side);cairo_scale(g,side<0?.81:1.,1.);
   M({0,-1});C({16,-16},{43,-7},{64,-21});C({59,-8},{43,6},{25,8});
   Q({25,8},{12,8},{5,19});L({-2,7});close();
   grad({0,-12},{1,15},sheen,slate,deep,1,.82);
   bow({0,1},{26,-8},{44,-9},chalk,.79,.72);
   for(int i=0;i<20;i++){
    double v=hash(i)*44;line({v,-1-.13*v},{v+4,4-.18*v},i%3?deep:sheen,.97,.67);
   }
   pop();
  }
  pop();pop();
  // Ballistic droplets, then a plume of condensate blown downwind.
  for(int j=0;j<227;j++){
   double delay=.64*hash(j+221),v=u+.055-delay;if(v<0||v>2.35)continue;
   double dx=(hash(j+122)-.5)*46, speed=90+78*hash(j+261);
   double y=-29-speed*v+(j%4?115:60)*v*v;
   if(y>0)continue;
   double x=29+dx*v-27*v*v+13*delay;
   if(j%4==0) shade(x,y,6+18*v,9+13*v,.29*W(0,.25,.82,1.95,v),chalk);
   else line({x,y},{x+(dx-54*v)*.025,y+(-speed+230*v)*.025},0xfffcec,
              .51+1.23*hash(j+41),W(0,.11,.59,1.4,v));
  }
  for(int i=0;i<108;i++){
   double f=hash(3*i+905),p=hash(69+i)*2-1,spread=rise+.74*dive;
   double h=2+15*f*f+2*sin(4*t+i),x=125*p-64*dive;
   line({x,h},{x+8+6*cos(2*t+i),h},i%3?chalk:slate,.52+hash(i)*1.23,spread*(1-f)*.88);
  }
  for(int side:{-1,1})ripple(-74*dive+48*side,1.5,67+29*dive,t+side*.37,.88*(rise+dive));
  pop();
 }

 // A Devonian predator enters at the first sustained 'oh'. The posterior
 // segments lag the head. The bank of smaller fish divides around its snout.
 void armoured(double t){
  double u=t-69.86,phase=u*4.7,twist=sin(phase);
  V centre={1544-102*u,184+22*cos(.98*u)};
  push(centre,.79,-.215*sin(.98*u),-1);
  V root={-14,0},stem={-52,2*cos(phase-.66)},tail={-88+7*twist,7*cos(phase-1.43)};
  push(tail,1,.14*sin(phase-1.12));
  M({4,-6});C({-12,-6},{-16,-34},{-42,-38});
  C({-26,-8},{-21,11},{-36,31});C({-18,23},{-15,8},{6,6});close();
  grad({0,-33},{0,32},straw,burnt,blue);
  for(int j=-6;j<=6;j++)line({},V{-20.-std::abs(j),j*4.1},gold,.71,.92);
  pop();
  M({-25,-21});Q({-25,-21},{-31,-40},{-61,-42});Q({-61,-42},{-45,-22},{-55,-15});close();
  grad({-25,-41},{-46,-12},straw,blue,burnt);
  skin({{tail,6},{stem,18},{root,28},{{21,1},26}},0x816b4c,straw,walnut,.71,.71);
  for(int j=0;j<12;j++){
   double v=j/12.;V p=lerp(root,stem,v);
   bow(p+V{0,-23+8*v},p+V{-11,0},p+V{1,24-8*v},j%2?walnut:gold,1.15,.47);
  }
  // Only the shell of the skull is rigid. The pectoral fin rotates
  // below it, opening the individual rays during the steering stroke.
  M({-10,6});C({28,7},{44,2},{55,11});
  L({40,23});L({13,22});close();fill(walnut);
  if(!skull({568,170},.43,418,96,174,146,1,10)){
   M({-4,-29});C({26,-31},{64,-23},{64,4});L({45,4});L({61,21});
   Q({61,21},{36,34},{-7,23});close();grad({0,-22},{0,24},straw,burnt,walnut);eye({42,-5},3.);
  }
  M({-10,11});C({-2,22},{25,33},{45,25});C({32,31},{29,31},{-6,26});close();
  grad({0,15},{0,30},burnt,0x8e7353,straw);
  push({7,16},1,-.21+.26*sin(phase-.51));
  M({6,0});C({-1,21},{-18,30},{-43,30});Q({-43,30},{-30,9},{-6,-4});close();
  grad({0,0},{-31,28},straw,burnt,blue);
  for(int j=0;j<10;j++)line({0,0},{-12-j*3.,19+1.12*j},gold,.72);
  pop();pop();
 }

 // A second dinosaur body plan appears on the far bank. The crest and
 // beak turn with the skull, while a counterbalancing tail follows the hips.
 void hadrosaur(double t){
  double d=advance(t,{{242,117.7,122.4},{48,124.3,127.3},{274,128.2,134.5}});
  double ph=tau*d/111,high=W(122.9,124.3,126.9,128.3,t);
  push({1493-.605*d,341},.605,0,-1);
  shade(2,0,129,7,.49);
  V hip={-24,-83+3.8*drive*cos(2*ph)+.98*sin(3*t)};
  V shoulder=hip+V{83,-16-21*high+2.7*sin(ph)};
  auto limb=[&](int i){
   bool front=i%2,near=i>=2;
   V p=front?shoulder:hip;Step f=step(d,111,(near?.5:0)+(front?.31:0),front?11:23,.61);
   V pad={p.x+(front?9:-8)+f.x,-4+f.y-(near?0:4)};
   if(front)pad=lerp(pad,p+V{13+8*sin(ph),61+4*cos(2*t)},high);
   V wrist=pad+V{-6-9*f.lift,front?-15.:-23.};
   V elbow=knee(p,wrist,front?49:48,front?45:44,front?1:-1);
   double r=front?.43:1.;
   skin({{p,21*r},{lerp(p,elbow,.33),21*r},{elbow,11*r},{lerp(elbow,wrist,.47),9*r},
         {wrist,6*r},{pad,5*r},{pad+V{14*r,2},3.2*r}},near?0x995c3c:burnt,near?straw:gold,walnut,.81,.67);
   for(int k=1;k<=3;k++)line(pad+V{7*r,0},pad+V{(14+k)*r,1.7*k-2},burnt,2*r);
   shade(pad.x,0,19*r,2.9,.51*(1-f.lift)*(front?1-high:1));
  };
  limb(0);limb(1);
  double wave=7*sin(1.73*t)-3*cos(ph);
  push(hip);
  skin({{{0,-11},27},{{-47,-13},21},{{-90,-11+.2*wave},12},{{-143,-6+.51*wave},6},
        {{-184,-12+wave},.37}},0xa77143,straw,walnut,.91,.78);
  for(int i=0;i<16;i++){
   double x=-47.-8*i,y=-33+1.47*i+wave*i*.043;
   bow({x,y},{x+6,y+8},{x+2,y+18.-i},walnut,4.3-.18*i,.81);
  }
  pop();
  V elbow=shoulder+V{14,-36},head=elbow+V{24+7*sin(1.44*t),-15+11*cos(t*1.17)-18*high};
  skin({{shoulder+V{-15,14},27},{shoulder,21},{elbow,13},{head,12}},0xb17b48,straw,burnt,1,.73);
  push(hip,1,-.045-.235*high);
  M({-48,-25});C({-22,-54},{43,-54},{83,-28});C({102,-11},{88,21},{51,24});
  C({24,29},{-34,24},{-49,-1});close();
  grad({0,-44},{0,24},0x65452f,0xb67845,0xd4ac73);coat({23,-9},58,29,178,.37,.7);
  for(int j=0;j<12;j++){
   double x=-37.+10*j,y=-44+.004*(x-14)*(x-14);
   bow({x,y},{x+4,y+9},{x+9,y+18+7*hash(j)},walnut,5.1,.69);
   dot({x-1,y+24},2,2,straw,.9);
  }
  pop();
  limb(2);limb(3);
  push(head,1,-.15+.17*sin(t*1.31)-.21*high);
  if(!skull({488,366},.64,430,318,148,82,1,10)){
   dot({6,-2},21,16,burnt);dot({22,5},17,6,gold);
   bow({9,-12},{-24,-37},{-53,-13},gold,7);eye({11,-4},2);
  }
  pop();pop();
 }

 // A river turtle dives as the light crosses the sky. Its head breaks the
 // surface again just before the seed opens. The waterline also clips the
 // far limbs, so it cannot appear to walk through the missing bank.
 void refuge(double t){
  double dive=W(140.8,142.74,146.65,148.81,t);
  double x=1372-16.8*(t-137.1),y=408+1.32*sin(2.84*t);
  push({x,y},.81,0,-1);
  ripple(0,0,66,t,.81*(1-dive));ripple(54,1,23,t+.22,1-dive);
  if(dive<1){
   push();M({-130,-69});L({140,-69});
   for(int i=34;i>=-32;i--) L({4.*i,1.25*sin(.42*i-4.6*t)+.58*cos(i*1.3+5*t)});
   close();cairo_clip(g);
   push({0,3+36*dive+1.44*cos(3.*t)},1,.29*dive-.046*sin(2*t));
   double bob=4*sin(3*t),stretch=9*W(147,148.8,149.1,151,t);
   V neck={53+stretch-13*dive,-17+bob-stretch*.86+29*dive};
   skin({{{21,-4},9},{{37,-7},7},{neck,6}},0x697053,straw,burnt,.89,.45);
   push(neck,1,-.14+.07*cos(t*2.5));
   M({-5,-4});C({-3,-11},{14,-11},{19,-2});Q({19,-2},{17,7},{-5,5});close();
   grad({0,-9},{0,5},0xb1aa76,0x585b47,straw);eye({8,-5},1.83);
   bow({2,0},{8,3},{18,0},walnut,1.12);
   for(int j=0;j<3;j++)line({-8.,j*1.8-5},{-1.,j*1.8-6},straw,.75);
   pop();
   M({-42,0});C({-22,-39},{18,-35},{37,-2});Q({37,-2},{6,12},{-42,0});close();
   grad({-6,-28},{0,2},straw,0x665539,walnut);
   push();M({-42,0});C({-22,-39},{18,-35},{37,-2});close();cairo_clip(g);
   for(int j=-3;j<=3;j++)for(int k=0;k<3;k++){
    V p={j*13.-4+(k%2)*6,-22.+10*k+.62*j*j};
    for(int i=0;i<6;i++){V q=p+arc((i+.5)*tau/6.,7.);if(!i)M(q);else L(q);}
    close();stroke(straw,1.04,.77);dot(p,3.2,2.1,gold,.41);
   }
   pop();pop();pop();
  }
  for(int i=0;i<44;i++){
   double age=fract(hash(i)*4+t*.66);
   V p={-27.+hash(i+33)*77-63*age,2+3*sin(t*3.5+i)+4*age};
   bow(p,p+V{5,-1},p+V{11,0},i%4?chalk:blue,1.2,(1.-age)*(.78-.64*dive));
  }
  pop();
 }

 // A mare and two yearlings travel at a collected canter. Each hind limb
 // strikes before the leading fore, with a brief suspended phase. Plant
 // distances derive directly from travel, independently for each animal.
 void horse(double d,int index){
  double stride=192,ph=tau*d/stride;
  double dip=3.88*sin(ph-1.24);
  V hip={-44,-78+dip},shoulder={43,-81+3.3*sin(ph-2.88)};
  Col bay=index==1?0x9d5b32:0x674f3d,hi=index==1?0xe7b16b:0xc99764;
  shade(0,1,128,8,.44);
  auto limb=[&](int i){
   bool fore=i%2,near=i>=2;
   V root=fore?shoulder:hip;
   Step f=step(d,stride,(near?.17:0.)+(fore?.07:.43),27,.33);
   V hoof={root.x+f.x+5,f.y-(near?1:5)};
   V joint=hoof+arc(-1.9-.62*f.lift+f.roll,20);
   V bend=knee(root,joint,fore?37:39,fore?35:32,fore?-1:1);
   V elbow=lerp(root,bend,.45)+V{fore?-7.:12.,4};
   Col mid=near?bay:walnut;
   skin({{root,fore?13.:16.},{elbow,fore?9.:12.},{bend,4.6},{lerp(bend,joint,.55),2.6},
         {joint,3.2},{hoof+V{0,-5},3.4}},mid,near?hi:gold,walnut,.82,.37);
   push(hoof,1,.18+f.roll-.58*f.lift);
   M({-5,-6});L({3,-7});L({9,-1});L({-4,0});close();fill(walnut);
   line({-3,-7},{4,-6},straw,1.46);pop();
   shade(hoof.x,0,14,2,.46*(1.-f.lift));
  };
  limb(0);limb(1);
  for(int k=0;k<39;k++){
   double w=hash(11+k),q=sin(ph-1.-2*w),end=-97-59*w;
   M(hip+V{-14,-9});C({-94,-114+dip},{-103,-57+18*q},{end,-60+12*q+13*sin(k)});
   stroke(k%5?walnut:hi,1.68+1.73*w,.86);
  }
  push(hip,1,(shoulder.y-hip.y)/87.);
  M({-24,-2});C({-22,-39},{14,-21},{52,-22});
  C({100,-34},{117,-5},{93,18});C({58,41},{34,3},{-4,27});Q({-4,27},{-20,26},{-24,-2});close();
  grad({1,-24},{1,23},hi,bay,walnut);
  coat({45,-1},57,17,78,.37,.35);pop();
  V neck=shoulder+V{19,-31+5*sin(ph+.5)},head=neck+V{19,-11+6*cos(ph)};
  skin({{shoulder+V{-9,6},23},{shoulder,19},{neck,15},{head,10}},bay,hi,burnt,1,.46);
  for(int i=0;i<31;i++){
   V p=lerp(head,shoulder,i/31.)+V{-8,-10};
   bow(p,p+V{-11,-8+5*sin(ph+.35*i)},p+V{-26.-16*hash(i),7*cos(ph-.24*i)},i%7?walnut:hi,2.18,.93);
  }
  push(head,1,-.22+.13*sin(ph));
  if(!skull({904,654},.66,852,622,85,101,1,19)){
   dot({7,4},22,9,bay,1,.67);eye({11,2},2.1);line({0,-4},{-4,-13},walnut,4);
  }
  pop();limb(2);limb(3);
  dot(hip,17,21,bay,.67);coat(hip,16,19,48,.82,.46);
  bow(hip+V{-19,-4},hip+V{-14,-31},hip+V{8,-19},hi,1.49);
 }
 void herd(double t){
  for(int k:{2,1,0}){
   double u=t-217.2-.81*k,s=k==0?.646:k==1?.411:.34;
   double d=u*(k==0?166.:k==1?218.:231.);
   double x=1496-s*d;if(x<716||x>1577)continue;
   push({x,378.-k*16},s,0,-1);horse(d,k);pop();
   for(int i=0;i<23;i++){
    double age=fract(.78*t+hash(i+13)),blur=age*(1.-age);
    shade(x+(68+175*age+22*hash(i+11))*s,376-16*k-62*blur*hash(i),
          3+16*age,2+8*age,.89*blur,straw);
   }
  }
 }

};
inline void draw(cairo_t*g,double t){
 if((t>5.8&&t<12)||(t>20&&t<52)||(t>243&&t<248)||t>256)return;
 cairo_save(g);
 cairo_set_tolerance(g,.11);
 cairo_set_antialias(g,CAIRO_ANTIALIAS_GOOD);
 cairo_rectangle(g,852,0,588,456);cairo_clip(g);
 cairo_set_line_cap(g,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(g,CAIRO_LINE_JOIN_ROUND);
 Plate p{g};
 auto layer=[&](double op,int idx,auto fn){
  if(op<.0001)return;
  p.texture=idx;cairo_push_group(g);fn();
  cairo_pop_group_to_source(g);
  auto mask=cairo_pattern_create_linear(853,0,914,0);
  cairo_pattern_add_color_stop_rgba(mask,0,1,1,1,0);
  cairo_pattern_add_color_stop_rgba(mask,1,1,1,1,op);
  cairo_mask(g,mask);cairo_pattern_destroy(mask);
 };
 layer(.88*W(-.27,.44,4.3,5.7,t)+W(248,248.5,254.7,256,t),-1,[&]{p.pod(t);});
 layer(W(12.5,13.56,18.65,19.66,t),-1,[&]{p.sounding(t);});
 layer(W(52,54.42,58,61.8,t),-1,[&]{p.plankton(t);});
 layer(W(53.55,56.4,75.86,78.4,t),0,[&]{p.depths(t);});
 layer(W(54.15,56.35,61.3,64.2,t),-1,[&]{p.radiodont(t,1);p.radiodont(t,0);});
 layer(W(69.84,70.77,75.75,77.44,t),0,[&]{p.armoured(t);});
 layer(W(74.6,76.2,98.3,101.9,t),1,[&]{p.shallows(t);});
 layer(W(98.6,100.74,106.46,108.92,t),1,[&]{p.pack(t);});
 layer(W(117.7,119.8,126.75,128.66,t),1,[&]{p.hadrosaur(t);});
 layer(W(105.4,109.1,121,123.7,t),1,[&]{p.grove(t);});
 layer(W(122,124.4,142.9,143.4,t),2,[&]{p.cretaceous(t);});
 layer(W(137.1,138.61,151.6,154.7,t),-1,[&]{p.refuge(t);});
 layer(W(148.5,151.8,157.3,163.2,t),-1,[&]{p.regrowth(t);});
 layer(W(151,153.5,169.3,172,t),3,[&]{p.recovery(t);});
 layer(W(169,172.5,188.2,191.2,t),4,[&]{p.ice(t);});
 layer(W(190,192.2,202.1,205,t),5,[&]{p.floodplain(t);});
 layer(W(216.68,218.9,225.22,227.04,t),3,[&]{p.herd(t);});
 cairo_restore(g);
}
}
