#pragma once
#include "fauna.h"

// Full silhouettes and articulated appendages share the same copper engraving
// and coordinate system as the previous animal plates. No animation state is
// shared between exposures, including across a chapter seek.
namespace menagerie {
using namespace fauna;
struct Animals:Plate {
 // Jointed, three-lobed fossils. A wave of paired legs runs opposite the
 // direction of travel. Thoracic pleurae taper into the short pygidium.
 void trilobite(double t,double s,int seed) {
  const double d=17.6*(t-54)+3.1*sin(t*1.9+seed);
  push({1460+seed*66-s*d,364.-8*seed+2*sin(.042*d)},s,.07*sin(.042*d),-1);
  shade(0,9,63,13,.66,0x16333e);
  for(int side:{-1,1})for(int i=0;i<12;i++){
   double q=d*.58-.93*i+side*.44;
   V joint={18.-i*5,side*6.};
   V claw=joint+V{5*sin(q),side*(9+1.8*cos(q))};
   bow(joint,claw+V{2.,0},claw+V{-3,side*3.},walnut,1.3);
  }
  for(int i=0;i<13;i++){
   double f=i/13.,w=6+10*sin(pi*.55*f),x=-43+4.92*i;
   for(int r:{1,-1}){
    M({x+2,0});Q({x+2,0},{x+3,r*w*.91},{x-10,r*w});
    Q({x-10,r*w},{x+8,r*w*.86},{x+8,0});close();
    grad({x,0},{x,r*w},0xd8b06d,0x926644,walnut,1,.83);
    bow({x+4.,r*5.},{x+1.,r*13.},{x-5.,r*w*.91},straw,.67,.83);
   }
   dot({x+5.,0},4.,w*.37,walnut);
   dot({x+6.,-1},3.2,w*.33,0xb67538);
   dot({x+6.,-2},1.73,w*.14,chalk,.8);
  }
  M({6,-21});C({56,-17},{54,18},{6,21});C({36,10},{36,-10},{6,-21});close();
  grad({17,-20},{17,20},straw,0x835437,0x2c3029);
  for(int side:{-1,1}) {
   eye({31.,side*8.},2.64);
   M({37.,side*5.});C({53.,side*4.},{57.,side*18.},{74.,side*(22+6*sin(t*3.44))});stroke(walnut,1.07);
  }
  pop();
 }
 // Two independently beating wing pairs and an oscillating abdomen.
 // A broadside glide exposes the reticulate wing veins before the insect
 // banks to change its bearing. A second, smaller animal breaks the arc.
 void griffinfly(double t,int i) {
  double a=t-80-.89*i;
  double x=16+98*a+41*sin(a*1.31),y=260-21*a+47*sin(1.34*a+i);
  double tilt=.27*cos(1.34*a+i)-.19;
  push({x,y-52*i},i?.51:1.12,tilt);
  for(int z:{-1,1})for(int pair:{0,1}){
   double angle=tau*(6.2*a+.08*sin(2.6*a))-.71*pair+.21*z;
   double lift=.62+.31*sin(angle);
   double sweep=.22+.3*pair+.19*cos(angle)+.11*sin(a);
   push({14.-pair*9.,0},1,z*sweep);
   cairo_scale(g,1,z*lift);
   M({0,0});C({-7,22},{-16,57},{-3,78});
   C({7,87},{9,48},{4,18});L({0,0});close();grad({-9,27},{7,30},0xc2e2dd,0xfdf3d3,0xb8ad78,.76,1.27);
   bow({0,0},{7,63},{-2,78},blue,1.21,.97);
   for(int n=1;n<=12;n++){
    double b=5.78*n;
    M({-8*sin(b*.036),b});L({2,b-2});L({3.+2*sin(b*.036),b-6});
   }
   stroke(blue,.57,.89);dot({3,68},2.3,4.51,walnut,.89,.19);
   pop();
  }
  for(int j=0;j<3;j++){
   V u={8.+j*4.,2};line(u,u+V{-4.,9},walnut,1.5);
   line(u+V{-4.,9},u+V{2.,11},walnut,1.);
  }
  skin({{{-72,6*sin(a*3)},1.7},{{-58,4*sin(a*3+.41)},2.8},{{-26,0},2.4},{{6,0},4.},{{14,0},6.},{{21,0},3.}},0x46746b,0xd1f9da,walnut);
  for(int n=0;n<9;n++){
   V p={-60+7.5*n,4*sin(a*3+.41)*std::max(0.,(5.-n)*.2)};
   line(p+V{0,-2},p+V{0,1.7},straw,.86);
  }
  dot({21,0},6,5,0x372d1e);dot({23,-2},3.4,3.4,0x8ead6f);
  dot({24,-3},1.21,1.2,chalk);pop();
 }
 // Jurassic browser. Staggered double rows of plates are rooted on a
 // rocking spine. The outer two pairs of tail spikes follow its delayed
 // side sweep. The gait alternates long hind and short forelimb stance.
 void stegosaurus(double t) {
  double d=advance(t,{{209,105.6,112.1},{129,114.3,119.43}});
  double ph=tau*d/59,body=1.66*sin(2*ph)+.49*cos(t*2.4);
  double graze=W(111.3,112.58,114.18,115.9,t);
  push({1498-.65*d,380},.65,0,-1);
  shade(8,0,121,7,.56);
  V hip={-33,-59+body},shoulder={39,-44+1.36*sin(2*ph-1.4)};
  auto legs=[&](bool near){
   pillar(hip,step(d,59,near?.5:0.,11.5),false,near,0x6c714c,0xcba96a,10.);
   pillar(shoulder,step(d,59,near?.69:.19,8.),true,near,0x6d6b4d,0xd9bf85,8.);
  };
  legs(false);
  auto tail=[&](double z){return V{-38.-132*z,hip.y+13*sin(z*3.15)+14*z*(1+sin(.88*t-2*z))};};
  for(int i:{0,1}){
   V p=tail(.77+.13*i);
   for(int j:{-1,1}){
    M(p+V{4.,0});L(p+V{-21.,j*19.});L(p-V{4.,0});close();grad(p,p+V{-19.,j*19.},walnut,gold,chalk);
   }
  }
  skin({{tail(1),1},{tail(.84),3.4},{tail(.55),6.2},{tail(.29),11.5},{tail(0),22}},0x777451,straw,walnut);
  auto back=[&](double z){
    return V{-91.+159*z,body-40-46*sin(pi*z)+14*z};
  };
  for(int i=0;i<19;i++){
   double u=i/18.;
   V root=back(u);
   double h=(14+23*sin(pi*u))*(i%2?.82:1.);
   push(root,1,.93*(u-.59));
   M({-8,8});L({-.33*h,-.61*h});L({-2,-h});L({.30*h,-.67*h});L({7,7});close();
   grad({0,-h},{0,4},i%2?0xdbb264:0xf7d280,i%2?0x8a4734:0xb56737,walnut);
   for(int j=-3;j<4;j++)bow({0,0},{1.*j,-h*.5},{.073*h*j,-h*(.85-.051*std::abs(j))},j%2?walnut:straw,.74,.86);
   pop();
  }
  M({-74,-49+body});C({-55,-108+body},{36,-91+body},{56,-43});
  C({38,-9},{-41,-6},{-74,-49+body});close();
  grad({0,-84},{0,-22},0xe1c684,0x746d48,0x4f3d27);
  for(int j=0;j<12;j++){
   V p=back(.155+.053*j);
   bow(p+V{0,4},p+V{-6,19},p+V{-4.,20+9*hash(j+17)},walnut,2.6,.48);
  }
  coat({-9,-53+body},53,22,81,1.2,.55);
  V jaw=shoulder+V{57.-graze*5,12+19*graze+1.8*sin(1.63*t)};
  skin({{shoulder+V{-4,-2},16},{shoulder+V{18,3},12},{lerp(shoulder,jaw,.72),7},{jaw,5}},0x857a4b,straw,walnut);
  push(jaw,1,.12+.33*graze);
  M({-7,-5});C({-1,-13},{8,-8},{20,1});L({17,6});Q({17,6},{0.,9},{-6,4});close();grad({3,-8},{8,7},straw,0x847150,burnt);
  eye({4,-4},1.81);bow({3,3},{13,5},{20,1},walnut,1.04);
  pop();legs(true);
  dot(hip,13,15,0x857349,.72);coat(hip,13,15,48);
  pop();
 }
 // Venation and paired ocelli follow the folds in the wing. A forewing
 // sweeps ahead of its hindwing as both rotate towards the thorax.
 void wings(V pos,double size,double bank,double flap,double extension,int form,int facing){
  push(pos,size,bank,facing);
  Col flame=form==1?0x458c92:form==2?0xd9b259:0xbf5f2d;
  Col glint=form==1?0xacdcca:form==2?0xf5ecc5:0xffcb62;
  Col ink=0x332c26;
  for(int side:{-1,1}){
   push({},extension,side*(.22+.21*cos(flap)));
   double spread=.055+.95*std::abs(sin(flap+.18*side));
   cairo_scale(g,.81+.19*extension,side*spread);
   M({-2,1});C({-20,4},{-46,11},{-38,29});
   C({-36,38},{-21,41},{-11,37});Q({-11,37},{10,31},{-2,1});close();
   grad({-3,8},{-29,36},glint,flame,ink,1,2.15);
   if(form==2){
    M({-37,27});Q({-37,27},{-41,34},{-56,39});Q({-56,39},{-44,40},{-30,34});close();fill(ink);
   }
   for(int i=0;i<6;i++){
    V q={-19.-17*cos(i*.47),21.+15*sin(i*.47)};
    bow({0,0},q*.65+V{1,6},q,ink,.87);
    dot(q,1.2,1.72,glint);
   }
   dot({-28,26},5.,4.61,ink);dot({-28,26},3.6,3.4,form?0xcc762d:0x87b4b1);dot({-27,25},2.3,2.3,ink);
   dot({-28,24},.96,.96,chalk);
   M({4,0});C({20,9},{30,31},{28,48});
   C({26,56},{4,48},{-6,34});C({-12,25},{-5,14},{-4,6});close();
   grad({8,4},{14,42},glint,flame,ink,1,1.87);
   M({0,40});C({9,40},{18,42},{20,24});L({23,21});C({28,31},{30,51},{25,51});
   Q({25,51},{14,52},{0,40});close();fill(ink);
   for(int i=0;i<6;i++){
    double q=.45*i+.16;
    V p={11.-16*cos(q),31.+13*sin(q)};
    bow({3,3},p*.53+V{-4.,7.},p,ink,1.09);
    dot(p,1.58,1.96,chalk,.95,.43);
    if(i>1)dot(p+V{2.2,4.1},1.08,.99,chalk);
   }
   bow({1,9},{6,26},{18,26},ink,1.09);bow({8,23},{11,18},{16,15},ink,1.04);
   pop();
  }
  dot({-4,0},12.,2.54,ink);dot({5,0},3.,3.1,ink);
  line({-12,-1},{-1,-1},straw,.91);
  for(int k:{-1,1}){
   bow({6,0},{13,0},{19.,k*5.},ink,.74);
   dot({19.,k*5.},1.11,.89,ink);
  }
  pop();
 }
 void emergence(double t){
  // The caterpillar's silk ties the case to the overhanging twig. The
  // pair of valves comes apart as the adult emerges. Leave the empty
  // husk attached while the wings extend, harden and finally lift.
  double p=t-149,lean=.052*sin(2.6*p)+.038*cos(1.28*p);
  V anchor={269,196},root=anchor+arc(pi*.5+lean,25.);
  texture=-1;
  double pupate=S(.92,2.87,p),crack=S(6.15,7.2,p);
  if(p<13.65){
   // A dry extension of the pine supports the silk while the new
   // leaf flush is still opening on the parent branch.
   skin({{{119,233},3.6},{{153,224},3.1},{{179,211},2.4},{{213,213},1.9},
         {{243,201},1.37},{anchor,.87},{{284,189},.38}},burnt,straw,walnut,.65);
   bow({236,204},{248,193},{250,182},walnut,1.47);
   bow({249,188},{253,183},{262,181},burnt,.98);
   bow({207,213},{220,216},{230,216},burnt,1.24);

   bow(anchor,lerp(anchor,root,.51)+V{.86,0},root,walnut,1.22,.76);
   line(anchor+V{.72,0},root+V{.72,0},chalk,.74);
   for(int i=0;i<9;i++)line(anchor,anchor+arc(pi+.33*i,5+hash(i)*6),chalk,.89,.79);
   push(root,1,lean);
   if(pupate<1)for(int i=0;i<12;i++){
    double u=i/11.,curl=1-pupate;
    V q={curl*u*(2.1*sin(u*6+5*t)+17*u),u*(48-11*pupate)-17*curl*u*u*u*u};
    double span=4.7+1.85*sin(u*pi);
    dot(q,span,4.,i%2?walnut:0x917a3c);
    dot(q+V{-2.,-1.},2.5,1.,straw);
    for(int side:{-1,1})line(q+V{side*span*.62,0},q+V{side*(span+3),-1.},walnut,.74);
   }
   for(int side:{-1,1}){
    push({},1,-.32*crack,side);
    M({-.41,0});C({10,8},{15,28},{5,39});L({0,43});L({-1,12});close();
    grad({1,0},{7,38},straw,crack>.99?0x92724c:0x827745,burnt,pupate,1.08);
    for(int i=0;i<6;i++)bow({0.,6.+i*3},{7.,7.+i*3},{7.+i*.52,7.+i*3},walnut,.9,pupate);
    for(int i=0;i<3;i++)bow({0,41},{3.+i*2.,28},{3.+i*2.,18},gold,.73,pupate);
    dot({6.,19.},1.8,1.7,chalk,pupate);pop();
   }
   pop();
  }
  if(crack>.004){
   double open=S(6.64,8.97,p),fly=std::max(0.,p-9.1);
   double bank=pi*.5*(1-S(7.72,9.34,p))-.31+.27*sin(3.88*fly);
   V launch=root+V{7*crack,28+18*crack};
   V pos=launch+V{33*fly+11*sin(2.71*fly),-17*fly-3.89*fly*fly+13*sin(3.37*fly)};
   double ph=.51+.89*open+.19*sin(6*p)*open+10.04*fly;
   wings(pos,.93*crack-.054*fly,bank,ph,.087+open*.91,0,1);
  }
 }
 void pollinators(double t) {
  const bool last=t>255;
  for(int j=0;j<(last?6:13);j++){
   double u=t-(last?258.:226.9)-j*(last?1.42:1.32);
   if(u<0||u>8.3)continue;
   double w=3.28+.76*hash(j);
   double wing=sin(4*u+j*.43);
   V pos={-54.+65*u+29*sin(1.7*u),314.-53*u-67*hash(79+j)+16*sin(w*u)+32*sin(2.09*u+j)};
   double s=.20+.18*hash(j+3)+.09*wing*wing;
   wings(pos,s,-.31+.54*cos(w*u)+.35*sin(u*1.7),u*(9+1.6*hash(j))+.51*wing,1.,j%3,1);
  }
 }
 // A fox in a winter coat stalks, listens, then makes a single hunting
 // leap into the grass. Feet travel with the ground during support; the
 // spring moves the whole centre of mass on an independent ballistic arc.
 void vixen(double t){
  double d=advance(t,{{396,161.7,165.03},{42,165.3,167.02},{119,167.11,167.92},{386,168.7,171.37}});
  double ph=tau*d/91,listen=W(164.56,165.26,166.16,166.81,t);
  double u=sat((t-167.11)/.81),air=4*u*(1-u),sniff=W(167.46,167.98,168.44,169.01,t);
  double loop=2.65*sin(2*ph)*drive;
  double x=1504-.571*d;
  push({x,378},.571,0,-1);shade(0,-.41,111.,7.6,.63-.49*air);
  push({0,-65*air},1,.52*sin((u-.5)*pi)*air);
  Col russet=0xb46032,white=0xf3deae,coal=0x322c27;
  V rump={-33.,-51.+loop},chest={31,-53.-loop+6*sniff};
  auto leg=[&](bool fore,bool near){
   auto f=step(d,91.,(near?.5:0.)+(fore?.48:0.),16.5,.493);
   V root=fore?chest:rump;
   V toe={root.x+f.x+air*(fore?21:-27),f.y-(near?0.:4.)-air*11};
   V joint=toe+V{fore?-3.:-7.,-14};
   V kneePt=knee(root,joint,23,22,fore?-1:1);
   skin({{root,fore?8.5:11.},{kneePt,fore?4.:6.},{joint,3.8},{toe+V{0,-3},2.8}},
        near?russet:burnt,near?gold:burnt,coal,.61,.34);
   line(joint,toe+V{0,-2},coal,5.4);dot(toe+V{2,-1.6},5.5,2.46,coal);
  };
  leg(false,false);leg(true,false);
  V tail=rump+V{-53,15.+11*sin(ph-.87)+19*sniff};
  V end=tail+V{-43,-9.+11*sin(ph-1.42)-31*sniff};
  skin({{end,.3},{lerp(end,tail,.63),12.},{tail,14.},{lerp(tail,rump,.45),12.},{rump,6.}},russet,straw,burnt);
  for(int j=0;j<59;j++){
   double f=hash(j+2);
   V p=lerp(lerp(rump,tail,f),lerp(tail,end,f),f)+V{0.,sin(j*23.)*12*sin(pi*f)};
   line(p,p+V{-14.,-5.*sin(j)},j%3?burnt:white,.92,.61);
  }
  skin({{end,.28},{lerp(end,tail,.33),8},{lerp(end,tail,.49),8.9}},white,chalk,straw);
  skin({{rump+V{-9,0},9},{rump,16},{{1,-51},14},{chest,18}},russet,straw,burnt,.71,.43);
  coat({0,-53},34,11,37,-.61,.43);
  V face=chest+V{19.+6*sniff,-12.-11*listen+42*sniff};
  skin({{chest+V{-8,-2},14},{chest,17},{face,10}},russet,gold,white,.89);
  leg(false,true);leg(true,true);dot(rump,11,13,russet,.86);coat(rump,10,12,28);
  push(face,1,.32-.39*listen+.66*sniff);
  for(int i:{0,1}){
   push({-7.+i*11,-5},1,-.48+.27*i+.19*sin(t*9+i));
   M({-8.,0});L({-3.,-21.});L({6.,-2});close();fill(coal);
   M({-6.,0});L({-3.,-16.});L({5.,-1});close();fill(i?gold:russet);pop();
  }
  M({-11,-5});C({-3,-18},{12,-8},{15,-2});L({29.,.5});L({21,7});L({-8,11});close();
  grad({1,-12},{4,9},straw,russet,white);
  eye({10,-4},1.82);dot({28,.5},2.76,2.38,coal);
  bow({13.,5},{19.,6},{26.,3},coal,.84);
  pop();pop();pop();
 }
 // Anadromous fish re-enter the estuary as water recedes. Each launch
 // follows a ballistic arc. The surface occludes both tails and entry.
 void salmon(double t,int id) {
  double u=t-204.9-1.51*id;
  if(u<-.37||u>2.49)return;
  double s=.51+.42*hash(id+21),level=362.+4.7*id;
  double x=1008.+46*id+169*u;
  double y=level-329*u*(1.05-u);
  texture=-1;
  for(int i=0;i<2;i++){
   double age=u-i*1.05;
   if(age<0||age>1.42)continue;
   double xx=x-169*age;
   ripple(xx,level,72*age+.05,t+i,s*S(1.42,.47,age));
   for(int k=0;k<38;k++){
    double f=age-.081*hash(k);
    if(f<0)continue;
    double alt=f*(158*hash(k+47)-303*f);
    if(alt<=0)continue;
    V drop={xx+f*(62+98*cos(k*1.8)),level-alt};
    dot(drop,.65+hash(k),1.08+hash(k+5),chalk,.91);
   }
  }
  if(y>level+69)return;
  push();cairo_rectangle(g,869,115,592,level-114);cairo_clip(g);
  push({x,y},s,std::atan2(329*(2*u-1.05),169.));
  V tail={-52,7+6*sin(16*u)};
  M(tail);L(tail+V{-14,-13});Q(tail+V{-14,-13},tail+V{-10,2},tail+V{-10,16});close();fill(blue);
  M({-22,-9});L({-5,-24});L({3,-9});close();fill(blue);
  skin({{tail,3.},{{-35,4},6.},{{-4,0},13.},{{21,-1},10.},{{40,1},5.},{{48,2},1.}},0x996348,0x424e48,0xeee1be);
  for(int k=0;k<39;k++)dot({hash(k+11)*48-26,hash(k+38)*6-7},.97,.73,walnut);
  eye({34,0},1.99);bow({24,-6},{20,2},{23,8},walnut,1.);
  M({20,4});L({4.,14+3*cos(u*21)});L({11,3});close();fill(blue);
  pop();pop();
 }
};
inline void draw(cairo_t*c,double t){
 Animals f{{c}};
 cairo_save(c);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
 cairo_set_tolerance(c,.11);cairo_set_antialias(c,CAIRO_ANTIALIAS_GOOD);
 auto layer=[&](double x,double y,double w,double h,double opacity,auto fn){
   if(opacity<.002)return;
   cairo_save(c);cairo_rectangle(c,x,y,w,h);cairo_clip(c);
   if(opacity<.999)cairo_push_group(c);
   fn();
   if(opacity<.999){cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,opacity);}
   cairo_restore(c);
 };
 layer(871,297,569,113,W(55,57,69,72,t),[&]{
   f.texture=-1;
   for(int i=1;i>=0;i--)f.trilobite(t,i?.72:1.07,i);
 });
 if(t>79.36&&t<86.4)for(int i=1;i>=0;i--){
   layer(0,0,573,432,W(79.36,80.58,83.79,84.57,t-.89*i),[&]{
    f.texture=-1;f.griffinfly(t,i);
   });
 }
 // Hold a solid silhouette as the animal crosses the sauropods' legs.
 // The dissolve into the next bank begins after the crossing at 1:58.
 layer(911,218,529,188,W(105.48,106.96,118.,119.24,t),[&]{f.texture=1;f.stegosaurus(t);});
 layer(79,0,475,411,W(148.92,149.92,161.3,162.66,t),[&]{f.emergence(t);});
 layer(0,0,541,415,W(226.89,228.33,244.2,247.7,t)+W(258.,259.13,268.23,272,t),[&]{
   f.texture=-1;f.pollinators(t);
 });
 layer(875,153,565,250,W(161.6,162.7,170.25,171.42,t),[&]{f.texture=-1;f.vixen(t);});
 if(t>=204.53&&t<=213.7)for(int i=0;i<5;i++)f.salmon(t,i);
 cairo_restore(c);
}
}
