#pragma once
#include "coastline.hpp"
namespace tide {
inline void understory(cairo_t*c,double t){
 double root=B(t,33.28,35.55,39.96,45.2),moss=B(t,120.36,123.86,127.6,132.02);
 if(root>.001||moss>.001){
   double age=t<80?t-32:t-119.7;
   double amp=max(root,moss);
   double base=t<80?430:516;
   for(int j=0;j<(t<80?3:21);j++){
     double stem=E(.6,4.3,age-rn(j)*1.93);
     double x=base+R(j+55)*(t<80?18:64),y=420+R(j*3+78)*6;
     double h=(t<80?91:49)*stem*(1-.46*rn(j*6+45)),dx=R(j*6+76)*26+5*sin(t*1.74+j);
     if(j==0){
       // The first shoot of a living bank catches dawn light.
       x=base;y=419;dx=sin(t*.89)*1.71;
       h=t<80?71*E(33.7,36.05,t)+32*E(37.54,39.66,t):42*E(121.27,124.25,t);
       spark(c,x+dx,y-h,t<80?5.:3.5,amp*(.76+.22*sin(t*3.63)));
     }
     cairo_move_to(c,x,y);cairo_curve_to(c,x-8,y-h*.31,x+dx*1.4,y-h*.62,x+dx,y-h);
     ink(c,0x674326,amp);cairo_set_line_width(c,1.62);cairo_stroke(c);
     for(int l=0;l<7;l++){
       double p=(l+1)/8.,o=(l%2?1:-1),g=amp*E(.2,.79,stem);
       double u=x+dx*p,v=y-h*p;
       cairo_move_to(c,u,v);cairo_curve_to(c,u+9*o,v-1,u+12*o,v-7,u+16*o,v-8);
       cairo_curve_to(c,u+8*o,v-12,u+4*o,v-8,u,v);ink(c,l%2?0xb59853:0x776234,g);cairo_fill_preserve(c);
       ink(c,0x634423,g);cairo_set_line_width(c,.64);cairo_stroke(c);
       seg(c,u,v,u+14*o,v-7,.84,pearl,g*.76);
     }
     if(t>80)spark(c,x+dx,y-h,3.6,amp*(.6+.38*sin(2.7*t+j)));
   }
 }
}
}
