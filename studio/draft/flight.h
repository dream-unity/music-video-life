#pragma once
#include <cairo.h>
#include <cmath>
#include <algorithm>
#include <array>
#include <initializer_list>

// The Living Shore — birds of the headland. Local axes are rostral,
// dorsal, starboard. Wing and tail bones are measured in metres.
namespace flight {
constexpr double TAU=6.28318530717958648;
inline double sq(double a){return a*a;}
inline double pulse(double x,double c,double w){return std::exp(-sq((x-c)/w));}
inline double ramp(double a,double b,double x){
    double f=std::clamp((x-a)/(b-a),0.,1.);
    return f*f*(3.-2.*f);
}
inline double window(double a,double b,double c,double d,double t){return ramp(a,b,t)*(1-ramp(c,d,t));}
struct V {
    double x=0,y=0,z=0;
    V operator*(double s)const{return {x*s,y*s,z*s};}
    V operator+(V p)const{return {x+p.x,y+p.y,z+p.z};}
    V operator-(V p)const{return {x-p.x,y-p.y,z-p.z};}
    double len()const{return std::sqrt(x*x+y*y+z*z);}
    V norm()const{return *this*(1/std::max(1.e-8,len()));}
    V plane()const{return {x,y,0};}
    V perp()const{return {-y,x,0};}
};
inline V mix(V a,V b,double t){return a+(b-a)*t;}
inline V direction(double radius,double theta){return {radius*cos(theta),radius*sin(theta),0};}
inline double cross(V a,V b){return a.x*b.y-a.y*b.x;}
struct Ink {
    cairo_t* c;
    double alpha=1.;
    void M(V p)const{cairo_move_to(c,p.x,p.y);}
    void L(V p)const{cairo_line_to(c,p.x,p.y);}
    void B(V a,V b,V d)const{cairo_curve_to(c,a.x,a.y,b.x,b.y,d.x,d.y);}
    void Q(V a,V b,V d)const{B(mix(a,b,.66667),mix(d,b,.66667),d);}
    void tint(double x,double a=1.)const{
        // Ivory paper, burnt umber, iron gall. x is a linear pigment index.
        x=std::clamp(x,.015,1.);
        const double warmth=4*x*(1.-x);
        cairo_set_source_rgba(c,.088+.910*x+.050*warmth,.062+.901*x-.021*warmth,.041+.835*x-.062*warmth,alpha*a);
    }
    void gold(double a=1.)const{cairo_set_source_rgba(c,.87,.635,.272,alpha*a);}
    void line(double color,double width,double a=1.)const{
        tint(color,a);cairo_set_line_width(c,width);cairo_stroke(c);
    }
    void flat(double color,double a=1.)const{tint(color,a);cairo_fill(c);}
    void shape(double color,double edge=0,double stroke=.035)const{
        cairo_close_path(c);
        if(edge>0){tint(color);cairo_fill_preserve(c);line(stroke,edge);}
        else flat(color);
    }
    void dot(V p,double rad,double tone,double a=1.)const{
        cairo_new_sub_path(c);cairo_arc(c,p.x,p.y,rad,0.,TAU);flat(tone,a);
    }
};
struct Track {double t,x,y,size,yaw,bank,pitch;};
template<size_t N> inline Track pose(const Track (&pts)[N],double t) {
    size_t k=1;
    while(k<N-1 && t>pts[k].t) ++k;
    auto a=pts[k>1?k-2:0], b=pts[k-1], d=pts[k], e=pts[k+1<N?k+1:k];
    double dt=d.t-b.t,u=std::clamp((t-b.t)/dt,0.,1.);
    auto h=[&](double v0,double v1,double v2,double v3) {
        double s0=(v2-v0)*dt/(d.t-a.t),s1=(v3-v1)*dt/(e.t-b.t);
        return v1+u*(s0+u*((3-2*u)*(v2-v1)-(2-u)*s0-(1-u)*s1));
    };
    return {t,h(a.x,b.x,d.x,e.x),h(a.y,b.y,d.y,e.y),h(a.size,b.size,d.size,e.size),
        h(a.yaw,b.yaw,d.yaw,e.yaw)*TAU/360.,h(a.bank,b.bank,d.bank,e.bank)*TAU/360.,
        h(a.pitch,b.pitch,d.pitch,e.pitch)*TAU/360.};
}
struct Bird:Ink {
    bool gull=false;
    double s=1, yaw=0, roll=0, pitch=0, phase=0, amp=0, brake=0, fold=0;
    double time=0, light=0, skim=0, ground=0, anchor=0, glance=0, breathe=0, look=0, blink=0, planted=0, elevation=.08;
    V nose{},spine{},span{};
    void basis() {
        double z=sin(yaw),x=cos(yaw),u=cos(elevation),v=sin(elevation);
        // Convert local azimuth and depression to the image plane.
        V f{x,-z*v,z*u},h{0,-u,-v},r{-z,-x*v,x*u};
        nose=f*cos(pitch)+h*sin(pitch);
        V n=h*cos(pitch)-f*sin(pitch);
        spine=n*cos(roll)-r*sin(roll);
        span=r*cos(roll)+n*sin(roll);
    }
    V P(V v)const{return (nose*v.x+spine*v.y+span*v.z)*s;}
    double stroke()const{return .29+.0015*s;}
    // Feather vane. Width follows projected area, so the primaries overlap
    // edge-on and open into distinct fingers when the bird banks.
    void quill(V from,V to,V across,double curve,double tone,double spec,double taper,bool shaft=true)const{
        V d=(to-from).plane();
        double len=d.len(); if(len<.08)return;
        V n=d.perp()*(1/len);
        double w=std::max(.13+.0014*s,std::abs(cross(d,across))/len);
        V h=n*w, b=n*(curve*w), mid=mix(from,to,.54)+b;
        V e=to-d*(.035+.048*taper), end=e+h*(.23+.35*taper);
        M(from-h*.30);
        B(from+d*.21+h*.82+b*.58,mid+h*1.10,end);
        B(to+h*(.19*taper),to-h*(.42*taper),e-h*(.35+.22*taper));
        B(mid-h*(.55+.53*taper),from+d*.22-h*.81+b,from-h*.30);
        shape(tone,s>55?stroke()*.56:0,tone*.58);
        if(!shaft||s<63||len<4.)return;
        V tip=e-h*.08;
        M(mix(from,to,.17)+b*.22);
        Q(mix(from,to,.17)+b*.22,mid-h*.20,tip);
        line(spec,.26+.001*s,.53);
        if(s<116 || len<11 || w<.8)return;
        // Short, swept barbs. The shaft and barbs use a single pigment.
        for(int k=3;k<=8;k++) {
            double u=k*.096;
            V stem=from+d*u+b*(2*u*(1-u));
            double j=std::min(1.,(1-u)*2.4);
            M(stem); L(stem+d*.068+h*(.69*j));
            M(stem); L(stem+d*.082-h*(.58*j));
        }
        line(spec,.33,.30);
    }
    struct Wing{
        const Bird& b;
        double sign,wind,relief,retract;
        V upper,fore,hand,root,elbow,wrist;
        Wing(const Bird& bird,double side):b(bird),sign(side) {
            // Recover the lower wing a little earlier during a bank. Turbulence
            // changes the angle of attack even in a long stationary glide.
            const double pressure=side*sin(b.roll);
            const double buffet=(.021*sin(b.time*8.31+side)+.012*sin(b.time*13.17+side*2))*(1.-b.fold);
            double p=b.phase+.117*pressure, a=b.amp*(1.+.077*pressure);
            wind=a*cos(p-.15)+1.95*buffet;
            retract=.5*a*(1+cos(p-.16));
            double lift=.128+a*.89*sin(p)+.41*b.brake+.042*pressure+buffet;
            lift+=b.planted*.31;
            double adv=.086+a*.91*sin(p-.36)+.43*b.brake+.33*b.planted+1.4*buffet;
            double flex=-.064+a*.92*sin(p-.94)-.44*retract+.38*b.brake+.29*b.planted-.038*pressure+2.74*buffet;
            auto vec=[&](double sweep,double l,double angle) {
                return V{sweep,l*sin(angle),sign*l*cos(angle)};
            };
            root={.083,.035,sign*.050};
            // Hold humerus, radius and manus lengths during the return
            // stroke. The apparent span shortens as the wrist sweeps aft.
            double sweep=-.11-.058*retract;
            upper=vec(sweep,sqrt(.25*.25-sweep*sweep),lift);
            double carpus=.163+.053*retract;
            fore=vec(carpus,sqrt(.302*.302-carpus*carpus),adv);
            double aft=-.018-.165*retract-.031*pressure;
            hand=vec(aft,sqrt(.466*.466-aft*aft),flex);
            elbow=root+upper; wrist=elbow+fore;
            relief=sin(b.roll*side+adv+.23);
        }
        // Arc length local to the humerus, radius and wrist. Outermost
        // primaries articulate with a delayed aerodynamic response.
        V p(double u,double chord=0,double camber=0)const{
            V m;
            if(u<.25) m=root+upper*(u/.25);
            else if(u<.55)m=elbow+fore*((u-.25)/.30);
            else {
                double f=(u-.55)/.45;
                m=wrist+hand*f;
                m.y+=f*f*(.027-.095*wind-.021*sign*sin(b.roll));
            }
            if(b.gull){m.x-=.214*std::max(0.,u-.528);m.y-=.19*std::max(0.,u-.52);}
            double angle=-.08+.4*wind*(.36+.64*u)+.17*b.brake;
            // Slight camber keeps the leading edge from vanishing head on.
            camber+=.026*std::max(0.,1.-sq((chord+.067)*8.))*std::min(1.,(1.15-u)*2.);
            m.x+=chord*cos(angle);m.y+=chord*sin(angle)+camber;
            if(b.fold>0){
                double k=b.fold;
                double x=u<.25?.105-.96*u:u<.55?-.135+.94*(u-.25):.147-.847*(u-.55);
                double up=u<.25?.059+.067*u:u<.55?.075-.18*(u-.25):.021-.128*(u-.55);
                double v=std::min(1.,-chord/.27);
                V rest{x+chord*.662,up-.035*v-.018*u+camber*.53,
                    sign*(.070+.034*sin(4.4*u)+.009*v)};
                m=mix(m,rest,k);
            }
            return b.P(m);
        }
        void paint() const{
            const bool g=b.gull;
            double edge=std::max(.3,b.stroke()),bright=.074*relief+.044*sign*b.span.z+
                .06*b.light+.035*sin(b.time*2.5+sign*.91);
            double prim=g?.18+bright:.146+bright*.57, medium=g?.73+bright:.27+bright;
            // Curved leading edge with the inner core of the airfoil.
            V a=p(0,.012),f=p(.26,.081,.019),w=p(.55,.018),h=p(.68,g?-.022:-.007);
            V d=p(.68,g?-.179:-.216),e=p(.44,g?-.21:-.252),r=p(.21,g?-.078:-.118);
            b.M(a);b.B(p(.13,.073),f,p(.39,.04,.012));b.Q(p(.39,.04,.012),p(.49,.034),w);
            b.Q(w,p(.615,.013),h);b.L(d);b.L(e);b.L(r);b.L(p(0,-.18));
            b.shape(medium,edge*.79,medium*.54);
            // Inner secondaries overlap like shingles, the outer digits are
            // separated. Left and right have independently twisting tips.
            int count=16;
            for(int i=0;i<count;i++) {
                double k=(i+.5)/count,u=.036+k*.462;
                double v=.024+k*.602;
                double chord=-.227+.072*sin(k*TAU)-.030*k;
                if(g)chord*=.73;
                V start=p(u,-.001), tip=p(v,chord-.0055*sin(23*i),-.009);
                double half=.65/count;
                V width=(p(v+half,chord)-p(v-half,chord))*.6;
                b.quill(start,tip,width,.34,medium+.032*sin(i*3.8)-.038,g?.99:.68,.88);
            }
            static constexpr double tips[][2]={
                {.60,-.248},{.653,-.257},{.715,-.258},{.792,-.243},{.885,-.210},
                {.957,-.161},{1.006,-.101},{1.015,-.045},{1.,.006},{.963,.046},{.894,.062}};
            // Project the local arc at each insertion and the free edge. Each
            // vane is just wider than the spacing of adjacent rachises.
            V start[11],tip[11];
            for(int i=0;i<11;i++){
                double k=i*.1;
                double u=g?.61+.488*k:tips[i][0];
                double chord=g?-.204+.192*k-.024*k*k:tips[i][1];
                // The outer primaries splay in slow flight. Each vane flexes
                // under the load transmitted from the adjacent feather.
                double fan=(.014+.019*b.brake)*sin((k-.4)*2.65);
                chord+=(g?.28:1.)*fan*(1.-b.fold);
                chord+=(g?.032:.058)*b.brake*(2*k-1)+b.fold*(.014-.037*k);
                start[i]=p(.442+.171*k,-.069+.068*k);
                tip[i]=p(u,chord,.006*sin(5.7*i+b.phase)*b.amp*k+.005*k+
                    (.012*sin(b.time*12.+i*.58+sign)+.007*cos(b.time*15.56+i))*
                    k*(.56+b.amp)*(1-b.fold));
            }
            b.M(start[0]);
            for(int i=0;i<=10;i++)b.L(mix(start[i],tip[i],g?.89:i<4?.83:.71));
            b.L(start[10]);b.shape(g?medium-.073:prim);
            for(int i=0;i<=10;i++){
                V breadth=(tip[std::min(i+1,10)]-tip[std::max(0,i-1)])*((i==0||i==10)?.73:i<4?.46:.36);
                double tone=(g && i<6?medium-.087:prim)+.031*sin(i*5.7);
                tone+=.026*cos(b.time*3.6+.18*i)*std::abs(relief);
                b.quill(start[i],tip[i],breadth,.16,tone,g?.86:.58,g?.27:.36+.43*(1-i*.1));
                if(g && i>=6)b.dot(mix(start[i],tip[i],.892+.027*sin(i*2)),b.s*.0095,.95,.84);
            }
            // Greater, median and lesser coverts follow the metacarpal arch.
            for(int j=0;j<(b.s>43?3:1);j++){
                int n=19+j*3;
                double scale=1.-j*.291;
                for(int i=0;i<n;i++){
                    double k=(i+.31+.093*sin(13.9*i+j*21.))/n,u=.63*k;
                    double y=.065*sin(std::min(1.,u/.55)*TAU*.5);
                    double ch=(-.153+.066*sin(k*7.6)-.041*k+.015*cos(15.*i+23.*j))*scale*(g?.75:1.);
                    V from=p(u,y*.57,.013);
                    V tip=p(u+.032*(k+.7)*scale,ch,.007);
                    V wide=(p(u+.61/n,0)-p(u-.61/n,0))*.75;
                    b.quill(from,tip,wide,.195,(g?.83:.29)+.056*j+bright+.026*sin(i*11.3+j*3.2),g?1.:.81,.79,b.s>95);
                }
            }
            b.M(a);b.B(p(.13,.073),f,p(.39,.04,.012));b.Q(p(.39,.04,.012),p(.49,.034),w);
            b.Q(w,p(.596,.02),h);b.line(g?.54:.127,.42+edge*.87,.83);
            b.M(a);b.B(p(.13,.074,.009),f,p(.39,.04,.016));b.Q(p(.39,.04,.016),p(.49,.041),w);
            b.line(g?1.:.79,.27+edge*.53,.91);
            if(g && b.s>45.){
                double glint=ramp(.17,.94,relief)*ramp(.15,.68,b.light);
                V start=p(.32,.044,.013);
                b.M(start);b.Q(start,p(.46,.072,.011),w);
                b.line(.985,.59+.013*b.s,.31+.62*glint);
                b.M(w);b.L(p(.77,-.036));
                b.line(.971,.47+.006*b.s,.41+.56*glint);
            }
        }
    };
    void tail()const{
        double fan=.30+.54*brake-.39*fold+.055*amp*sin(phase-.73)+
                .141*std::abs(sin(roll));
        double rudder=-.087*sin(roll)+.032*sin(4.1*time)*(1.-fold);
        for(int i=-5;i<=5;i++){
            double f=i*.20, a=fan*f+rudder;
            V p=P({-.153,-.012,.019*f});
            V tip=P({-.184-(.242-.08*fold)*cos(a),-.011-.021*(1-f*f)-.029*brake+.119*fold+.042*planted+.1*brake*(1.-fold)+.034*amp*sin(phase-.32),.243*sin(a)});
            quill(p,tip,P({-.008*f,.003,.01+.03*fan}),.26,.81+.065*cos(i*.9),1.,.84);
            M(p);L(mix(p,tip,.53+.039*sin(i*4.2)));line(.235,.007*s,.75);
        }
    }
    // Longitudinal contour lofted from elliptical sections. Use the actual
    // projected outline so the thorax stays full during a head-on approach.
    template<int N> void hull(const V (&pts)[N],double color,double strokeColor){
        V a[14*N],b[28*N]; int n=0;
        for(auto v:pts){
            for(int i=0;i<14;i++){
                double a0=i*TAU/14;
                a[n++]=P({v.x,v.y+v.z*sin(a0),.81*v.z*cos(a0)});
            }
        }
        std::sort(a,a+n,[](V a,V b){return a.x<b.x;});
        int k=0;
        for(int i=0;i<n;i++){
            while(k>=2&&cross(b[k-1]-b[k-2],a[i]-b[k-2])<=0)--k;
            b[k++]=a[i];
        }
        for(int i=n-2,r=k+1;i>=0;--i){
            while(k>=r && cross(b[k-1]-b[k-2],a[i]-b[k-2])<=0)--k;
            b[k++]=a[i];
        }
        M(b[0]);for(int i=1;i<k;i++)L(b[i]);cairo_close_path(c);
        tint(color);cairo_fill_preserve(c);tint(strokeColor);cairo_set_line_width(c,stroke());cairo_stroke_preserve(c);cairo_clip(c);
    }
    void body(){
        double fat=(gull?.082:.103)+breathe+.012*fold;
        V pts[]={{-.271,.007,.016},{-.175,.007,.058},{-.076,.002,.086},{.028,-.005,fat},
            {.098,.002,.091},{.157,.015,.063},{.202,.023,.034}};
        cairo_save(c);hull(pts,gull?.815:.253,gull?.37:.07);
        double shade=gull?.66:.113+.027*light;
        M(P({-.26,-.016,.054}));B(P({-.043,-.065,.113}),P({.047,-.077,.09}),P({.23,.04,.025}));
        L(P({.23,-.28,0}));L(P({-.26,-.28,0}));flat(shade,.91);
        M(P({-.23,.047,.036}));B(P({-.068,.041,.076}),P({.05,.064,.072}),P({.25,.038,.039}));
        L(P({.25,.27,0}));L(P({-.23,.27,0}));flat(gull?.977:.424);
        if(s>53)for(int j=0;j<9;j++){
            double r=(j-4)*.020;
            for(int i=0;i<10;i++){
                double x=(-.21+i*.043)+.013*sin(i*53.+j*77.);
                V p=P({x,r+.003*cos(j*17.+i*11.),(.072-.88*x*x)*cos(13*r)*(span.z>=0?1:-1)});
                V q=P({x-.052,r-.011+.025*x,(.072-.88*x*x)*cos(13*r)*(span.z>=0?1:-1)});
                M(p);Q(p,mix(p,q,.53)+V{0,.008*s},q);
            }
            line((gull?.88:.44)+.031*j,.28+.0015*s,.52);
        }
        // Curved, overlapping breast contour feathers in a crosswind.
        if(s>50 && !gull){
            for(int j=0;j<10;j++){
                double y=(j-4.5)*.0185;
                for(int i=0;i<13;i++){
                    double x=-.246+.035*i+.014*sin(31*i+7*j);
                    double rad=.077*(1.-8.2*x*x)*cos(y*12.);
                    double side=span.z>0 ? 1 : -1;
                    V p=P({x,y+.009*sin(32*j+14*i),side*rad});
                    V end=P({x-.023,y-.015+.009*cos(i*12+j),side*rad});
                    V b=mix(p,end,.45)+V{.006*s,.005*s};
                    M(p);Q(p,b,end);
                }
                line(.446+.218*cos(j*.447),.31+.001*s,.72);
            }
        }
        cairo_restore(c);
    }
    void head(){
        // Independent gaze, with vestibular counter-roll when turning.
        const double angle=yaw+look;
        double facing=cos(angle), fr=sin(angle);
        const double orient=.112*pitch+glance-.036;
        V forward{facing,-fr*sin(elevation),fr*cos(elevation)};
        V lateral{-fr,-facing*sin(elevation),facing*cos(elevation)};
        V zenith{0,-cos(elevation),-sin(elevation)};
        V front=forward*cos(orient)+zenith*sin(orient);
        V up=zenith*cos(orient)-forward*sin(orient);
        // Extend the neck to watch the tide. Compensate for heave and
        // banking at the neck base to stabilise the retinal image.
        V h=P({.142,.019,.0})+zenith*(s*(.015*amp*sin(phase-.32)+.032*fold))
            +forward*(s*(.026*fold-.019*glance));
        auto at=[&](double x,double y,double z=0.){return h+(front*x+up*y+lateral*z)*s;};
        const double side=facing>0?1:-1;
        // Loft the whole nape and skull through five elliptical sections.
        // The skull remains solid when the head rotates through dead centre.
        V oldNose=nose,oldSpine=spine,oldSpan=span;
        nose=front;spine=up;span=lateral;
        cairo_save(c);cairo_translate(c,h.x,h.y);
        V skull[]={{-.052,-.008,.052},{.009,.002,.064},{.063,.012,.061},
                   {.098,.011,.047},{.127,.004,.028}};
        hull(skull,.89+.036*light,gull?.5:.186);
        // Narrow, staggered rows of hackles follow the curvature of the
        // cheek. The top catches the sun while the throat stays in shade.
        auto local=[&](double x,double y,double z=0.){return at(x,y,z)-h;};
        auto shade=cairo_pattern_create_linear(0,-.061*s,0,.062*s);
        cairo_pattern_add_color_stop_rgba(shade,0.,1.,.982,.909,.97*alpha);
        cairo_pattern_add_color_stop_rgba(shade,.45,.942,.907,.846,.71*alpha);
        cairo_pattern_add_color_stop_rgba(shade,1.,.397,.309,.23,.85*alpha);
        cairo_set_source(c,shade);cairo_paint(c);cairo_pattern_destroy(shade);
        if(s>59.)for(int i=0;i<16;i++){
            double y=.064-.0078*i;
            double depth=.048*sqrt(std::max(0.,1.-sq((y-.006)/.064)));
            V a=local(.084+.019*sin(i*17.1),y,side*depth);
            V z=local(-.044+.023*cos(i*8.7),y*.89-.009,side*depth);
            M(a);Q(a,local(.005,y+.007,side*depth),z);
            line(i%3?.52:.94,.19+.0012*s,(gull?.27:.57)*std::abs(facing));
        }
        cairo_restore(c);nose=oldNose;spine=oldSpine;span=oldSpan;
        // Feathery outline at the border with the dark mantle.
        if(!gull && s>42)for(int i=0;i<15;i++){
            double y=.052-.0075*i, z=.047*sqrt(std::max(0.,1.-sq(y/.068)))*std::clamp(3.2*facing,-1.,1.);
            V from=at(.022+.018*sin(2.31*i),y,z);
            V to=at(-.072+.025*cos(i*7.),y-.012+.004*sin(time*8.+i),z*.86);
            M(from+up*(.007*s));Q(from,to+up*(.005*s),to);
            L(from-up*(.006*s));flat(.744+2.78*y+.125*cos(i*3.07),.80*std::abs(facing));
        }
        if(fr<-.76)return;
        // Close the gape on the centre line as the visible cheek
        // changes sides. Both corners remain visible on a frontal pass.
        const double cheek=std::clamp(3.2*facing,-1.,1.);
        // The cere, nostril and hooked tip. Project far side cheek first.
        // Narrow the apparent gape towards the tip, even head-on.
        V beak=at(.11,.009,.025*cheek);
        if(fr>.35){
            V l=at(.104,.008,-.024),r=at(.104,.008,.024);
            V tip=at(gull?.218:.175,gull?-.013:-.04);
            M(l);Q(l,at(.157,.006,-.028),tip);Q(tip,at(.157,.006,.028),r);
            Q(r,at(.148,.032),l);
            cairo_close_path(c);gold();cairo_fill_preserve(c);line(.158,.53*stroke());
        }
        M(beak);
        if(gull){
            L(at(.221,-.014));
            L(at(.126,-.021,.022*cheek));L(at(.095,-.011,.036*cheek));
        } else {
            B(at(.14,.022,.009*cheek),at(.212,.014,-.012*cheek),at(.174,-.046));
            B(at(.168,-.019),at(.143,-.029,.016*cheek),at(.085,-.006,.043*cheek));
        }
        cairo_close_path(c);gold();cairo_fill_preserve(c);line(.115,.68*stroke());
        if(!gull && fr>0){
            V upper=at(.144,.011),hook=at(.176,-.039);
            M(at(.112,-.004,.019*cheek));L(upper);L(hook);L(at(.151,-.015));flat(.33,.37);
            M(upper);Q(upper,at(.191,.011),hook);line(.96,.0034*s,.81);
        }
        M(at(.089,-.006,.043*cheek));Q(at(.089,-.006,.043*cheek),at(.125,-.021,.02*cheek),at(.167,-.014));line(.082,.005*s);
        if(s>62){
            M(at(.135,.008,.018*cheek));L(at(.153,.007,.012*cheek));line(.95,.0043*s);
            dot(at(.139,-.001,.018*cheek),.0032*s,.136);
        }
        for(double face:{-side,side}){
            double vis=face*facing+(gull?.29:.56)*fr;
            if(vis<.08)continue;
            V eye=at(.087,.016,.045*face);
            double iris=s*(gull?.0064:.0085)*(.43+.57*ramp(-.08,.50,vis));
            if(!gull){
                M(at(.036,.034,.04*face));
                L(eye+V{0,.009*s});L(at(.12,.018,.038*face));L(at(.095,.03,.045*face));flat(.196,.67);
            }
            dot(eye,iris*1.21,.065);dot(eye,iris*.95,.65);
            if(blink<.66){dot(eye,iris*.69,.018);dot(eye+V{0,-iris*.45},iris*.23,.99);}
            V a0=at(.05,.032,.042*face),b0=at(.117,.013,.038*face);
            M(a0);Q(a0,eye+V{0,-1.4*iris},b0);line(.176,.005*s);
            M(a0+V{0,-.004*s});Q(a0,eye+V{0,-2.1*iris},b0+V{0,-.003*s});line(.987,.005*s);
        }
    }
    void legs(){
        if(gull)return;
        for(int i:{-1,1}){
            double grip=brake+.34*fold;
            double stagger=.022*i*brake*(1.-planted);
            V haunch=P({-.051,-.051,i*.042});
            V ankle=P({-.121,-.052,i*.044})*(1.-grip)+V{(.036+i*.025+.046*planted*sq(1.-fold))*s,(.144-.013*planted)*s}*grip;
            V toe=mix(P({-.183,-.041,i*.037}),V{(-.012+stagger)*s,(.223+stagger)*s}+V{i*.039*s,0},grip);
            if(planted>0){
                toe.y=toe.y*(1.-planted)+planted*ground;
                toe.x=toe.x*(1.-planted)+planted*(anchor+(-.012+i*.039)*s);
            }
            double curl=.42+(.97-.55*planted)*grip;
            M(haunch);L(ankle);L(toe);line(.06,(.026+.009*grip)*s);
            M(haunch);L(ankle);L(toe);gold();cairo_set_line_width(c,(.015+.007*grip)*s);cairo_stroke(c);
            for(int q:{-2,-1,1}){
                V d=toe+V{s*curl*(q<0?.032*q:.039),s*curl*(q<0?.014:.018)};
                M(toe);B(toe+V{.017*s*q*curl,-.011*s*curl},d+V{.007*s*q*curl,-.028*s*curl},d);line(.048,.011*s);
                M(toe);L(mix(toe,d,.7)+V{0,-.009*s});line(.67,.005*s);
            }
            if(grip>0){
                for(int j=1;j<=4;j++){
                    V v=mix(ankle,toe,j/5.);
                    M(v+V{-.011*s,-.005*s});L(v+V{.008*s,.004*s});line(.29,.0034*s,grip);
                }
            }
            M(haunch+V{0,-.031*s});
            B(haunch+V{.043*s,.012*s},ankle+V{.044*s,.015*s},ankle+V{-.003*s,.018*s});
            Q(ankle,ankle+V{-.047*s,0},haunch+V{-.04*s,-.017*s});shape(.232);
        }
    }
    // Reconstruct the reflection from the moving skeleton. A short wave
    // smears each feather into fine discontinuous streaks. The low primary
    // is the first reflection to sharpen when it approaches the surface.
    void reflected(double water) const{
        auto scatter=[&](V a,V b,double tone,int seed){
            double depth=water-a.y;
            if(depth<0.)return;
            double visibility=1.-ramp(3.,132.,depth);
            double amp=1.8+.078*depth;
            double ripple=sin(depth*.21-time*7.16);
            double du=.5+.5*sin(seed*12.41+time*3.);
            double x=a.x+amp*(ripple+.66*cos(seed*13.1+time*3.4));
            double y=water+.55*depth+2.*ripple+(.5-du)*3.;
            double w=1.7+std::abs(a.x-b.x)*.15+amp*.43;
            M({x-w,y});L({x+w,y+.46*ripple});
            line(tone,1.+du,visibility*(.105+.091*du));
        };
        for(int sign:{-1,1}){
            Wing wing{*this,double(sign)};
            for(int j=0;j<62;j++){
                double u=(j+.5)/62.;
                double ch=-.17*(.5+.5*cos(j*12.197+time*2.2));
                double f=std::min(1.,(1.-u)*3.3);
                V a=wing.p(u*(gull?1.08:1.),ch*f);
                V b=wing.p(u,-.21*f);
                scatter(a,b,u>.719?.071:gull?.837:.166,j);
            }
        }
        for(int i=0;i<39;i++){
            V a=P({-.23+.013*i,.083*sin(i*1.76),0});
            scatter(a,V{},i>30||gull?.884:.123,i+62);
        }
    }
    void render(Track p,double power,double angle,bool isGull=false){
        s=p.size;gull=isGull;yaw=p.yaw;roll=p.bank;pitch=p.pitch;
        phase=angle;amp=power;time=p.t;
        light=sin(.612*time+.52*sin(.153*time)+.27*sin(.41*time)-.42);
        if(p.x< -s*1.15 || p.x>1440+1.15*s || p.y< -s*1.15 || p.y>536+1.15*s)return;
        basis();
        cairo_save(c);cairo_translate(c,p.x,p.y+.016*s*amp*sin(phase-.32));
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
        double near=span.z>=0?1.:-1.;
        if(skim>0.){
            double h=skim-p.y-.016*s*amp*sin(phase-.32);
            reflected(h);
            cairo_rectangle(c,-s*1.4,-s*1.5,s*2.8,s*1.5+h);
            cairo_clip(c);
        }
        Wing{*this,-near}.paint();
        if(nose.z<-.78)head();
        tail();legs();body();
        if(nose.z>=-.78 && nose.z<.34)head();
        Wing{*this,near}.paint();
        if(nose.z>=.34)head();
        cairo_restore(c);
    }
};
// Flight paths use key poses projected through the world camera. Roll precedes
// each change in azimuth and the inner wrist recovers later in the turn.
inline void flyby(cairo_t *c,double t){
    if(t<4.66||t>=14.85)return;
    constexpr Track track[]={
        {4.66,1537,54,29,149,.2,-9},{5.76,1305,105,51,146,13,-13},
        {6.59,1094,144,82,143,23,-8},{7.13,976,186,117,122,31,-8},
        {7.65,943,237,159,83,43,-3},{8.28,1068,226,192,44,36,9},
        {8.86,1284,153,189,-8,34,17},{9.32,1410,114,141,-53,45,14},
        {9.89,1422,95,96,-113,25,-3},{10.7,1302,127,67,-143,11,-8},
        {11.75,1129,168,45,-149,6,-9},{12.95,969,180,24,-129,-6,-3},
        {14.85,878,186,5,-114,-4,0}
    };
    Track p=pose(track,t);
    double phase=TAU*(1.31*(t-5.)+.102*sin(2.5*t));
    double power=.043+.67*window(4.67,5.17,5.92,6.62,t)+.13*pulse(t,7.55,.47)
                  +.43*window(8.13,8.52,9.18,9.84,t)+.61*window(10.21,10.67,11.56,12.3,t);
    Bird b{{c}};
    b.alpha=std::clamp(.43+.67*ramp(5.,100.,p.size),0.,1.)*(1-ramp(13.37,14.85,t));
    b.elevation=.195+.08*sin(.9*t);
    b.look=-.23*pulse(t,7.86,.45)+.11*sin(1.62*t);
    b.glance=-.084-.193*pulse(t,7.82,.4)+.076*pulse(t,8.68,.32);
    b.brake=.075*pulse(t,8.22,.76);
    if(t>6.7 && t<9.35)b.skim=346.;
    b.render(p,power,phase);
}
inline void roost(cairo_t *c,double t){
    if(t<244.)return;
    constexpr Track track[]={
        {244.,1546,100,41,156,6,-12},{245.66,1247,146,60,152,24,-13},
        {246.71,1007,191,82,118,42,5},{247.58,973,187,91,55,49,13},
        {248.65,1168,111,71,-33,21,11},{250.38,1407,108,40,-81,31,2},
        {251.9,1338,141,25,-155,13,-11},{253.35,1164,167,29,-199,-30,-7},
        {254.89,1069,152,41,-298,-36,10},{256.2,1210,112,55,-348,6,5},
        {257.38,1384,129,75,-289,41,-21},{258.44,1353,211,97,-221,26,-24},
        {259.22,1217,241,113,-198,15,-11},{259.62,1165,254,119,-194,9,7},{259.87,1143,277,123,-191,7,18},
        {260.13,1136,291,126,-188,3,32},{260.40,1132,296.902,126,-187,1,42},
        {260.64,1132,301.1,126,-187,0,39},{261.1,1132,296.902,126,-187,0,53},
        {261.83,1132,296.902,126,-187,0,51},{276.7,1132,296.902,126,-187,0,51}};
    Track p=pose(track,t);
    double landing=ramp(259.28,260.29,t),stance=ramp(260.25,260.41,t),fold=ramp(260.48,261.25,t);
    // Stall with the wings high, then lower the wrists as the feet
    // take the weight. Never start a second power stroke into the rock.
    double phase=TAU*(1.45*(std::min(260.44,t)-260.4)+.06*sin(2*std::min(t,260.44)))+1.18;
    double power=.055+.52*window(244.1,244.85,245.66,246.57,t)+.42*window(247.4,247.98,249.02,249.53,t)
                   +.54*window(252.7,253.14,254.72,255.33,t)+.76*window(258.05,258.93,259.91,260.44,t);
    Bird b{{c}};
    b.elevation=.114-.165*stance;
    b.fold=fold;b.brake=landing*(1-.34*fold);b.planted=stance;
    b.breathe=.0027*sin(2.6*t)*stance;
    p.y-=b.breathe*p.size;
    p.pitch+=.034*sin(1.7*t)*stance-.07*pulse(t,265.1,.64);
    b.glance=-.16-.19*landing+.391*fold-.21*pulse(t,262.6,.29)+.23*pulse(t,267.68,.74)
        -.11*pulse(t,271.86,.67)+.024*sin(t*2.37);
    b.look=-.22*pulse(t,259.02,1.)-1.02*window(262.8,263.1,264.77,265.15,t)
        -.243*window(267.15,267.54,270.68,271.09,t)
        -.59*window(272.13,272.48,273.17,273.39,t);
    b.glance+=.156*window(273.93,274.41,275.37,276.21,t);
    // Final landing gust lifts a few dry flecks from the granite ledge.
    if(t>260.12 && t<261.77)for(int j=0;j<19;j++){
        double age=t-260.12-.47*sq(sin(j*13.1));
        if(age<=0.)continue;
        double y=325.-age*(17.+19.*sq(sin(j*11.3)))+age*age*34.;
        if(y>326.)continue;
        double x=1128.+12.*cos(j*18.3)+age*(32.*cos(j*3.1)+16.);
        double a=.66*window(0.,.059,.38,.95,age);
        b.dot({x,y},.47+.74*sq(sin(j*13.2)),j%3?.844:.25,a);
    }
    b.blink=pulse(t,264.57,.065)+pulse(t,271.18,.054);
    if(landing>0){
        b.anchor=1132.-p.x;
        b.ground=325.-p.y-.016*p.size*power*(1-fold)*sin(phase-.32);
        for(int i=0;i<6;i++){
            b.M({1115.+i*1.7,325.5});b.L({1146.-i*1.7,325.8});
            b.line(.043,5.5-i,.072*ramp(259.96,260.49,t));
        }
    }
    b.render(p,power*(1-fold),phase);
}

// As the engraving stirs, the pair from the still take off to join the
// others offshore. The close pair wheel above the two stacks on 'stone'.
inline void gulls(cairo_t *c,double t){
    if(t>=0 && t<4.85){
        constexpr Track route[]={
            {0.,1031,91,38,51,-23,3},{.64,1078,85,43,39,-14,8},
            {1.65,1190,63,45,14,8,10},{2.64,1309,62,41,-35,16,-5},
            {3.71,1423,81,33,-39,-4,-8},{4.85,1590,87,25,-23,-8,6}};
        for(int i=1;i>=0;i--){
            // Release from the two engraved positions before the first
            // downstroke. Join the original trajectory at matching speed.
            double launch=t*ramp(0.,.49,t);
            Track p=pose(route,launch);
            p.x-=i*(65+11*sin(launch*2.7));p.y+=i*(28+8*sin(launch*1.79+.56));p.yaw-=.105*i;p.size*=1-.30*i;
            Bird b{{c}};b.alpha=.61-.104*i+.22*ramp(0.,.91,t);
            b.render(p,.07+.55*window(.06+i*.5,.37+i*.5,1.05+i*.76,1.57+i*.76,t)
                +.44*window(2.4+i*.2,2.85+i*.2,3.48+i*.39,4.14+i*.39,t),TAU*(2.39*t-.32*i+.29),true);
        }
    }
    if(t<26.29||t>36.7)return;
    constexpr Track soaring[]={
        {26.19,1587,112,39,148,16,4},{27.38,1291,76,50,153,8,9},
        {28.31,1061,52,65,139,24,4},{29.16,865,40,59,172,-13,3},
        {30.32,584,35,50,193,-18,-3},{31.41,362,75,43,213,-29,-10},
        {32.83,120,136,28,203,-15,-9},{34.42,-115,154,26,191,0,2}};
    constexpr Track skimming[]={
        {26.26,1530,62,46,157,4,-9},{27.39,1280,140,61,139,14,-18},
        {28.28,1084,170,72,151,16,1},{29.25,925,134,92,134,34,11},
        {29.96,896,125,112,72,57,-14},{30.62,973,186,117,33,40,-19},
        {31.17,1060,216,102,-20,17,3},{31.97,1184,180,80,-35,12,22},
        {33.3,1412,88,51,-43,-19,17},{34.18,1554,52,29,-25,4,3}};
    constexpr double lag[]={1.88,1.29,.93,.31,-.13,.75,.0};
    for(int i=0;i<7;i++){
        double u=t-lag[i];
        if(u<26.26 || u>34.41)continue;
        Track p=i<5?pose(soaring,u):pose(skimming,u);
        if(i<5) {
            double h=sin(i*15.+u*1.6);
            p.y+=(9+i*2)*h+(i-2.)*(8+17*ramp(60,155,std::abs(p.x-742.)));
            p.size*=.44+.107*i;
            p.yaw+=.32*h;p.bank+=.27*sin(u*2.+i*4.);p.pitch+=.032*h;
        }else if(i==5){
            p.y-=34.+7*sin(u*2.8);
            p.size*=.702;
            p.bank-=.263;p.yaw+=.088;
        }
        if(i==6){
            // The leading gull breaks away, dips its starboard primary
            // below the stone and climbs out of the lee of the cliff.
            p.y+=69.*window(29.78,30.94,31.03,31.78,u);
            p.pitch-=.147*pulse(u,30.49,.29)-.214*pulse(u,31.41,.35);
        }
        double beat=.037+.62*window(26.19,26.48+i*.066,27.11+i*.076,27.61+i*.065,u)
              +.47*window(28.13,28.53,28.9,29.32,u)+.57*window(31.23,31.64,32.22,32.78,u);
        Bird b{{c}};b.alpha=.58+.42*ramp(13,58,p.size);
        b.elevation=.139+std::sin(i*31.06+u)*.091;
        b.glance=-.25*pulse(u,30.82,.62)-.125*pulse(u,28.75,.71);
        b.look=-.22*pulse(u,29.9,.51)+.083*sin(u*1.2);
        if(i==6 && u>29.97 && u<31.93)b.skim=340.;
        b.render(p,beat,TAU*((u-26.)*(2.72-.063*i)+.082*sin(i*5.+u*2.56)+.2*i),true);
    }
}

// Pteranodon. The long fourth finger supports a single, tensioned lifting
// surface returning to the ankle. The three small fingers are free at
// the wrist. Aileron-like twist follows, rather than drives, the power stroke.
struct Pterosaur:Bird {
    void membrane(double side){
        const double lift=.135+.57*amp*sin(phase)+.025*side;
        const double bent=.065+.70*amp*sin(phase-.34);
        const double flex=-.125+.71*amp*sin(phase-.91);
        const double wind=amp*cos(phase-.13);
        auto bone=[&](double dx,double reach,double a){return V{dx,reach*sin(a),side*reach*cos(a)};};
        V shoulder{.059,.021,.025*side},hip{-.059,-.009,.027*side};
        V ankle=hip+bone(-.152,.087,-.21);
        V elbow=shoulder+bone(-.087,.185,lift);
        V wrist=elbow+bone(.149,.227-.031*wind,bent);
        V m=wrist+bone(-.011-.046*wind,.221,flex+.041);
        V n=m+bone(-.041-.045*wind,.175,flex-.087);
        V tip=n+bone(-.096-.018*wind,.184,flex-.169-.132*wind);
        V a=P(shoulder),e=P(elbow),w=P(wrist),m1=P(m),m2=P(n),h=P(hip),k=P(ankle),z=P(tip);
        double rk=.011*s;
        V innerE=P(elbow+V{-.123,-.016-.037*wind,.021*side});
        V innerW=P(wrist+V{-.214,-.012-.054*wind,-.001*side});
        V innerM=P(m+V{-.121,-.019-.035*wind});
        V innerN=P(n+V{-.052,-.023-.013*wind});
        double top=std::clamp(.5+.53*side*sin(roll)+.48*sin(lift),0.,1.);
        // Retain soft translucency between the supporting fingers.
        double rim=stroke()*.71;
        M(h);L(a);
        Q(a,P(shoulder+bone(.008,.084,lift)),w);
        B(m1+P({.01,0,-.069*side}),m1+P({.014,0,.061*side}),m2);
        Q(m2,mix(m2,z,.62)+P({.011,0,0}),z);
        B(innerN,innerM,innerW);
        Q(innerW,innerE,k);
        L(h);shape(.336+.23*top,rim,.139);
        M(a);L(w);L(e);shape(.249+.16*top);
        // Structural fibres radiate outwards along the long axis.
        if(s>45){
            auto quad=[](V a,V b,V d,double t){return mix(mix(a,b,t),mix(b,d,t),t);};
            for(int i=0;i<22;i++) {
                double u=(i+.4)/22.;
                V start=quad(k,innerE,innerW,u);
                V end=quad(w,m1,m2,u);
                V mid=mix(start,end,.49)+P({-.012,.008*sin(8*u),.024*side});
                M(start);Q(start,mid,end);
                line(i%3==0?.783:.159,i%3==0?.41:.28,.42);
            }
            for(int i=0;i<8;i++){
                double u=(i+.5)/8;
                V a1=quad(quad(innerW,innerM,innerN,u),quad(innerM,innerN,z,u),z,u);
                V b1=quad(m1,m2,z,u);
                M(a1);L(b1);line(.246,.42,.71);
            }
        }
        // Reinforced leading edge, elbow, ankle and webbed trailing foot.
        M(a);L(e);L(w);L(m1);L(m2);L(z);line(.111,.41+rk*.93);
        M(a);L(e);L(w);line(.18,rk*1.95);
        M(h);L(k);line(.092,.33+rk*.83);
        V heel=k+P({-.034,.004,.037*side});
        M(k);L(heel);L(heel+P({-.011,-.014,-.036*side}));shape(.19,.33);
        M(a);L(e);L(w);L(m1);L(m2);line(.84,.36+rk*.21,.79);
        for(int i=0;i<3;++i){
            V f=w+P({.022-.004*i,.012,.016*side*(i-1)});
            M(w);L(f);L(f+P({.004,-.012,.004*side}));line(.096,.25+rk*.24);
        }
    }
    void skull(){
        V tie=P({.072,.021,0});
        V h=P({.193,.102+glance,0});
        V right=P({1,.031+glance*1.4,0}),dorsal=P({0,1,0});
        V eye=h+right*.047, tip=h+right*.355-dorsal*(.051+.56*glance);
        V crest=h-right*.155+dorsal*.145;
        V jaw=h+right*.042-dorsal*.035;
        M(tie-dorsal*.049);
        B(tie+right*.062-dorsal*.043,h-dorsal*.047,jaw);
        Q(jaw,h+right*.155-dorsal*.082,tip);
        Q(tip,h+right*.141-dorsal*.005,h+right*.073+dorsal*.022);
        B(h+right*.032+dorsal*.048,h+right*.002+dorsal*.031,crest);
        Q(crest,h-right*.067+dorsal*.027,h-right*.022+dorsal*.005);
        L(tie+dorsal*.024);shape(.371,.96*stroke(),.09);
        M(tie-dorsal*.042);L(h-dorsal*.026);L(tip);L(jaw);shape(.197);
        M(h); L(crest);L(h+right*.038+dorsal*.014);shape(.548);
        for(int i=1;i<=4;i++){
            V end=crest+right*(.014*i);
            M(h+right*(.007*i));L(mix(h,end,.93-.07*i));
            line(.207,.31,.57);
        }
        M(h+right*.037+dorsal*.031);L(crest);line(.86,stroke()*.62);
        M(h+right*.029-dorsal*.019);Q(h,h+right*.139-dorsal*.03,tip);
        line(.078,.26+stroke()*.38);
        M(h+right*.068+dorsal*.014);L(tip);line(.79,stroke()*.54);
        dot(eye,.013*s,.72);dot(eye,.007*s,.043);
    }
    void glide(Track p,double power,double angle) {
        s=p.size;yaw=p.yaw;roll=p.bank;pitch=p.pitch;
        phase=angle;amp=power;elevation=.156;
        if(p.x < -s*1.2 || p.x>1440+s*1.2)return;
        basis();
        cairo_save(c);cairo_translate(c,p.x,p.y+s*amp*.024*sin(phase-.13));
        double near=span.z>0?1:-1;
        membrane(-near);
        V thorax[]={{-.13,-.016,.014},{-.03,.001,.047},{.048,.011,.058},{.109,.023,.033},{.165,.059,.011}};
        cairo_save(c);hull(thorax,.191,.105);
        M(P({-.115,-.015,.014}));Q(P({-.115,-.015,.014}),P({-.021,.05,.042}),P({.151,.046,.021}));
        line(.74,.011*s,.56);
        cairo_restore(c);
        skull();membrane(near);cairo_restore(c);
    }
};
inline void cretaceous(cairo_t *c,double t) {
    if(t<108.91||t>139.10)return;
    constexpr Track high[]={
        {108.91,1524,77,52,140,13,-4},{110.96,1222,104,69,141,2,-4},
        {112.75,972,81,88,158,12,14},{114.42,735,27,77,183,-9,4},
        {116.07,442,68,70,211,-17,-8},{117.85,179,103,51,223,-13,-11},
        {119.56,-106,146,39,199,-3,3}};
    constexpr Track low[]={
        {122.8,893,183,10,62,-1,9},{124.26,921,169,19,35,6,10},
        {126.35,1096,122,42,17,-8,15},{128.86,1317,60,71,43,-29,7},
        {130.24,1363,71,98,104,-39,-10},{131.57,1252,126,126,148,-26,-16},
        {132.77,1059,180,142,178,-21,3},{133.87,923,124,126,208,-24,22},
        {135.48,765,30,81,215,-6,9},{137.14,543,21,64,193,7,-4},{139.08,266,-112,42,212,-14,29}};
    if(t<121.65){
        for(int i=1;i>=0;i--){
            double u=t-i*1.34;
            if(u<108.91)continue;
            Track p=pose(high,u);
            if(i){p.size*=.582;p.y+=22*sin(1.06*u)-12;p.yaw+=.35;p.bank-=.27;}
            Pterosaur a{{{c}}};a.alpha=.92-.22*i;
            a.glance=.024*sin(1.16*u);
            a.glide(p,.086+.67*window(109.1,109.88,111.81,112.55,u)+.48*window(116.68,117.35,118.22,119.25,u),TAU*(.82*u+.3*i));
        }
    }
    if(t>122.8){
        Track p=pose(low,t);
        Pterosaur a{{{c}}};
        a.alpha=.956*ramp(122.8,124.33,t);
        a.glance=-.031*pulse(t,132,.56)+.014*sin(1.7*t);
        a.glide(p,.077+.62*window(124.49,125.39,127.35,128.03,t)
              +.53*window(132.25,133.21,134.22,135.03,t)+.29*ramp(137.,138.,t),
              TAU*(.72*t+.095*sin(t*1.76)));
    }
}

// At atmospheric distance a bird is a few printer's marks. Keep the same
// articulated skeleton but suggest the outer digits with tapered cuts.
struct FlockBird:Bird {
    bool swallow=false;
    void remiges(double side){
        const double stroke=phase+side*.042;
        const double flap=amp*sin(stroke);
        const double high=.18+.84*flap;
        const double flex=-.22+.919*amp*sin(stroke-.83);
        const double aft=.17*amp*(1+cos(stroke-.13));
        auto bone=[&](double dx,double len,double angle){return V{dx,len*sin(angle),side*len*cos(angle)};};
        V a{.086,.018,.036*side};
        V e=a+bone(-.058,.182,high);
        V w=e+bone(.108,.227,high-.073);
        V h=w+bone((swallow?-.23:-.073)-aft,.51,flex);
        V z=h+bone(swallow?-.052:-.021,.096,flex-.22-.16*flap);
        V root=P(a),elbow=P(e),wrist=P(w),tip=P(z);
        V end=P({-.173,.017,.031*side});
        V trail=P(w+V{swallow?-.163:-.299,-.042-.16*aft});
        V n=P(h+V{-.104,-.036});
        M(root);Q(root,elbow,wrist);Q(wrist,P(mix(w,h,.64)+V{.022,.017}),tip);
        if(swallow){
            Q(tip,P(mix(w,h,.62)+V{-.112,-.034}),trail);
        }else{
            for(int i=0;i<4;i++){
                V p=mix(tip,n,(i+1)*.25);
                L(mix(p,wrist,.18));L(p);
            }
            Q(n,P(mix(h,w,.51)+V{-.255,-.02}),trail);
        }
        Q(trail,elbow+P({-.173,-.055,0}),end);
        shape(swallow?.137:(side*span.z<0?.299:.198),.22+s*.009,.104);
        if(s>9){
            M(root);Q(root,elbow,wrist);
            line(swallow?.462:.702,.24+.006*s,.77);
        }
    }
    void inkbird(Track p,double power,double ang,bool fork){
        s=p.size;
        if(p.x< -1.2*s || p.x>1440+1.2*s || p.y< -1.2*s)return;
        swallow=fork;phase=ang;amp=power;roll=p.bank;pitch=p.pitch;yaw=p.yaw;
        elevation=.21;basis();
        cairo_save(c);cairo_translate(c,p.x,p.y+.037*s*amp*sin(ang));
        double near=span.z>=0?1.:-1.;
        remiges(-near);
        if(swallow){
            double split=.188+.081*std::abs(sin(roll))+.052*amp*cos(phase);
            for(int k:{-1,1}){
                V root=P({-.058,.02,.017*k}),tip=P({-.646,-.079+.084*amp*sin(phase),k*split});
                M(root);Q(root,P({-.312,.06,k*split*.9}),tip);
                L(P({-.288,.015,.019*k}));L(P({-.128,-.036,.016*k}));shape(.099,.27);
            }
        }else{
            M(P({-.071,-.019,0}));L(P({-.376,-.026,.087}));L(P({-.381,-.065,-.074}));shape(.179,.29);
            V neck=P({.341,.038,.0});
            M(P({.064,.015,.0}));Q(P({.064,.015,.0}),P({.292,.006,.0}),neck);
            L(P({.487,.016,0}));line(.122,.045*s+.22);
            dot(neck,.051*s,.194);
        }
        V head=P({.188,.033,0}),tail=P({-.221,.017,0});
        M(head);B(P({.126,.111,.0}),P({-.012,.121,0}),tail);
        B(P({-.015,-.096,.0}),P({.151,-.113,.0}),head);
        shape(.223,.29,.062);
        M(P({-.154,-.014,0}));Q(P({-.154,-.014,0}),P({.055,-.107,.0}),head);
        line(swallow?.86:.673,.043*s);
        if(swallow){
            dot(head,.067*s,.128);
            M(head);L(P({.312,.024,0}));L(P({.199,-.009,0}));shape(.096,.22);
        }
        remiges(near);
        cairo_restore(c);
    }
};
// The feathered branch of the dinosaurs. Vanes along a mobile bony tail
// steer the animal into a shallow dive before the next power stroke.
struct Avialan:Bird {
    void glide(Track p,double t){
        s=p.size;yaw=p.yaw;roll=p.bank;pitch=p.pitch;
        elevation=.18;basis();
        double power=.12+.69*window(115.14,115.65,116.7,117.44,t)
                         +.82*window(118.46,119.32,120.06,120.84,t);
        double phase=TAU*2.71*(t-115.25);
        cairo_save(c);cairo_translate(c,p.x,p.y+power*2*sin(phase));
        auto wing=[&](double k){
            double up=.19+.73*power*sin(phase+.09*k);
            double flex=.48*power*sin(phase-.65)+.39*up-.06;
            V root{.123,.022,k*.075};
            V arm=root+V{-.068,.284*sin(up),k*.284*cos(up)};
            V wrist=arm+V{.131,.316*sin(up-.1),k*.316*cos(up-.1)};
            double fold=.16+.12*power*(1+cos(phase));
            V tip=wrist+V{-fold,.46*sin(flex),k*.46*cos(flex)};
            double l=(k*span.z<0?.13:.22)+.07*sin(roll*k+up);
            M(P(root));Q(P(root),P(arm),P(wrist));L(P(tip));
            B(P(wrist+V{-.328,-.071,.29*k}),P(arm+V{-.385,-.01,.19*k}),P(root+V{-.322,0,.062*k}));
            shape(l+.051,.52);
            for(int i=0;i<19;i++){
                double f=i/18.;
                V a=f<.5?mix(root,arm,2*f):mix(arm,wrist,2*f-1.);
                V b=a+V{-.29-.061*f,-.046-.14*fold,k*.123*f};
                if(i>=10) b=b+V{-.04,-.016,k*std::max(0.,f-.66)*.33};
                quill(P(a),P(b),P({.021,.023,k*.045}),.22,l+.17*f+.032*cos(i*2.1),.74,.4);
            }
            for(int i=0;i<12;i++){
                double u=i/11.;
                V a=mix(wrist,tip,.55*u);
                V b=mix(wrist+V{-.428,-.035,k*.224},tip,u);
                b=b+V{-.101,.071*sin(flex),.13*k*sin(flex+.97)};
                quill(P(a),P(b),P({.047,.016,.048*k}),.27,l+.094*cos(1.56*i),.82,.53);
            }
            // Overlapping rows of short coverts turn with the forearm.
            // The pale tips let a bank read even after chroma subsampling.
            for(int row=0;row<2;row++)for(int j=0;j<15;j++){
                double f=(j+.38*row)/15.;
                V a=f<.5?mix(root,arm,2*f):mix(arm,wrist,2*f-1);
                V b=a+V{-.196+.083*row+.014*cos(11*f),-.032-.035*fold,k*.056*f};
                V across=P({.032,.027,k*.039});
                double tone=l+.14+.076*cos(2.17*j)+.062*row;
                quill(P(a),P(b),across,.09,tone,.73,.3,false);
                M(P(mix(a,b,.71)));L(P(b));line(.69,.47,.63);
            }
            M(P(root));Q(P(root),P(arm),P(wrist));Q(P(wrist),P(mix(wrist,tip,.53)+V{.053,0,0}),P(tip));line(.21,.034*s);
            M(P(root));Q(P(root),P(arm),P(wrist));line(.64,.013*s,.76);
            for(int i=0;i<3;i++){
                V claw=wrist+V{.058+.024*i,.012,.049*k*i};
                M(P(wrist));L(P(claw));L(P(claw+V{-.01,-.042,0}));line(.15,.91);
            }
        };
        double near=span.z<0?-1.:1.;
        wing(-near);
        auto spineAt=[&](double u){
            return V{-.12-u*1.03,.027-.07*u+.124*u*sin(u*3-t*2.4),.17*u*u*cos(t*2.8-2*u)};
        };
        for(int k:{-1,1})for(int j=0;j<18;j++){
            double u=j/18.;
            V a=spineAt(u),b=spineAt(u+.192)+V{0,.027*k,k*(.074+.051*sin(.5*TAU*u))};
            quill(P(a),P(b),P({.066,.012,.018*k}),.06,(j/3)%2?.52:.19,.71,.4,false);
        }
        M(P(spineAt(0)));for(int j=0;j<=18;j++)L(P(spineAt(j/18.)));line(.17,.033*s);
        for(int k:{-1,1}){
            V sole{-.31,-.124,.073*k};
            M(P({-.073,0,.053*k}));L(P({-.014,-.092,.05*k}));L(P(sole));line(.14,.042*s);
            for(int j=-1;j<=1;j++){
                M(P(sole));L(P(sole+V{-.106,-.044,j*.062}));line(.19,.014*s);
            }
        }
        V h{.36,.113+.028*sin(t*3.),0};
        // One silhouette links the throat to the breast and the crown
        // to the mantle, including the downward rotation in the dive.
        M(P({-.27,0,0}));B(P({-.006,.162,0}),P({.14,.068,0}),P(h+V{-.08,.043,0}));
        B(P(h+V{-.018,.098,0}),P(h+V{.056,.07,0}),P(h+V{.085,.011,0}));
        L(P(h+V{.191,-.036,0}));L(P(h+V{.036,-.051,0}));
        B(P({.214,.035,0}),P({.092,-.262,0}),P({-.27,0,0}));shape(.28,.76);
        M(P({-.11,-.061,0}));B(P({.092,-.14,0}),P({.193,.037,0}),P(h+V{.038,-.046,0}));
        B(P({.223,.07,0}),P({.094,-.057,0}),P({-.11,-.061,0}));shape(.66);
        for(int i=0;i<10;i++){
            V q=mix(h,V{.14,.01,0},i*.085);
            M(P(q));L(P(q+V{-.054,-.021-.01*cos(i*2.1),0}));line(i%3?.1:.72,.56,.66);
        }
        V eye=P(h+V{.018,.015,.034*near});
        dot(eye,s*.024,.65);dot(eye,s*.016,.04);dot(eye+V{-.4,-.4,0},s*.0058,.97);
        M(P(h+V{.058,.02,0}));L(P(h+V{.186,-.035,0}));L(P(h+V{.041,-.047,0}));shape(.44,.41);
        M(P(h+V{.038,-.017,0}));L(P(h+V{.175,-.035,0}));line(.11,.66);
        wing(near);cairo_restore(c);
    }
};
inline void feathered(cairo_t*c,double t){
    if(t<114.89||t>122.48)return;
    constexpr Track route[]={
        {114.89,1563,131,42,157,16,-7},{115.96,1294,144,65,131,32,-3},
        {116.78,1128,94,77,155,38,14},{117.76,947,58,66,186,3,4},
        {119.13,675,24,49,195,-17,2},{120.84,263,89,36,211,-16,-9},
        {122.48,-78,77,29,170,6,6}};
    Avialan a{{{c}}};a.glide(pose(route,t),t);
}

// A turning pulse propagates from bird to bird above the harbour. Fix
// each bird in a disc, then project the disc edge-on and open it again.
inline void murmuration(cairo_t*c,double t){
    if(t<226.24||t>244.2)return;
    constexpr Track sky[]={
        {226.24,1480,180,2.3,146,9,7},{229.32,1244,106,4.4,152,16,18},
        {231.84,1048,77,6.1,173,-1,4},{233.99,955,145,7.4,108,-31,-9},
        {236.11,1118,124,7.3,14,-21,9},{239.62,1285,47,6.7,63,18,-2},
        {241.68,1174,29,4.9,154,26,24},{244.2,943,-100,3.3,183,-8,21}};
    for(int i=0;i<93;i++){
        double r=sqrt((i+.5)/93.),ang=i*2.399963+.21*t;
        double u=r*cos(ang),v=r*sin(ang);
        double tick=t-.59*u-.21*v,curve=sin(1.19*tick+.83*u);
        Track p=pose(sky,tick);
        p.x+=u*(88+38*curve)+18*sin(.78*tick+v*1.2);
        p.y+=v*(32+18*curve)+29*sin(1.53*tick-1.91*u)+2*sin(3*t+i);
        p.bank+=.74*curve;p.pitch+=.22*cos(1.46*tick);
        p.size*=1+.31*v;
        FlockBird b{{{c}}};
        b.alpha=(.68+.24*curve)*window(226.24,228.81,241.31,244.2,t)*ramp(850,910,p.x);
        if(b.alpha>.014)b.inkbird(p,.49+.33*sin(2.7*tick),TAU*(4.71+.21*v)*(tick-226.24)+i,true);
    }
}
inline void dart(cairo_t *c,double t){
    if(t<160.1||t>173.6)return;
    // Swallows snap up insects over the newly green banks. Different
    // individuals break away at the top of their second climbing turn.
    constexpr Track course[]={
        {160.1,1500,96,10,156,17,-21},{161.71,1150,218,16,154,6,-11},
        {162.63,952,226,23,138,36,9},{163.15,922,171,27,62,64,24},
        {163.87,1070,129,23,-3,28,-5},{164.92,1310,218,19,-6,-22,-14},
        {165.52,1413,237,19,59,-51,6},{166.15,1373,165,20,118,-39,27},
        {167.28,1152,71,26,167,-13,5},{168.66,873,35,27,187,-8,4},
        {169.86,580,40,18,203,-16,-6},{170.99,328,78,16,195,-12,-10},
        {172.65,-64,99,12,174,16,4}};
    constexpr double offsets[]={1.28,.28,.75,0.};
    for(int i=0;i<4;++i){
        double u=t-offsets[i];
        if(u<160.10||u>172.65)continue;
        Track p=pose(course,u);
        double j=std::sin(2.13*u+i*2.61);
        p.x+=i*10*sin(2.2*u+.41*i);p.y+=j*12*i-14*i*(1-ramp(165.,168.,u));
        p.bank+=.37*j;p.yaw+=.16*sin(2.5*u+i);p.pitch-=.275*cos(2.13*u+i*2.61);
        p.size*=1-.111*i;
        p.y-=(i==1||i==3)?234.*ramp(166.3,168.29,u):0.;
        FlockBird b{{{c}}};b.alpha=.947-.08*i;
        double power=.088+.714*std::pow(.5+.5*cos(4.88*u+i),.64);
        b.inkbird(p,power,TAU*(5.51+.24*i)*u+i,true);
    }
}
inline void passage(cairo_t *c,double t){
    if(t<201.42||t>213.4)return;
    // Passing geese hold station on the upwash at the advancing bird's tip.
    // Stagger the two arms in depth and time and let the V breathe.
    constexpr Track route[]={
        {201.4,-87,137,10,36,-16,8},{203.25,263,63,13,27,8,4},
        {205.47,729,27,14,14,7,0},{207.42,1126,78,16,-18,6,-5},
        {209.87,1571,131,12,-36,9,-2},{212.77,2100,126,6,-56,0,4}};
    for(int i=-6;i<=9;++i){
        int rank=std::abs(i);
        double delay=.208*rank+.033*sin(i*7.4),u=t-delay;
        Track p=pose(route,u);
        double close=1.+i*.016;
        p.x+=rank*(i>0?1:-1)*6+p.size*.183*sin(t*2.5+i*13.23);
        p.size*=close;
        p.y+=i*(5.36+1.6*sin(u*1.2)) + 2.7*cos(i*1.3+t*1.76);
        p.yaw+=.052*sin(i*11.6+u*1.14);p.bank+=.08*cos(i*1.82+t);
        double power=.17+.53*ramp(-.72,.58,sin(u*2.4+i*1.25)+.133*sin(t*8+i));
        FlockBird b{{{c}}};b.alpha=.762+.016*i;
        b.inkbird(p,power,TAU*((2.28+.023*sin(19*i))*(u-201)+.169*i+.058*sin(t*2.63+i*3.77)),false);
    }
}
// A comb of spray and spreading rings left by a low primary. The
// projected contacts are sampled from the two closing wing arcs above.
// Keep each drop analytic in song time so a seek regenerates the wake.
inline void spray(cairo_t*c,double t,bool gull){
    const double start=gull?30.853:7.814,stop=gull?31.025:8.106;
    if(t<start || t>stop+1.39)return;
    Ink a{c};
    double water=gull?340.:346.;
    for(int i=0;i<(gull?33:68);i++){
        double u=i/(gull?32.:67.);
        double age=t-(start+u*(stop-start));
        if(age<0. || age>1.39)continue;
        double x=gull?1011.+6.*u*u:1093.+33.*u+34.*u*u;
        double span=.55+.45*sin(u*TAU*.5);
        double y=water+1.4*sin(i*17.);
        if(i%9==0){
            double r=2.+47.*age;
            double a0=span*window(0.,.06,.44,1.36,age);
            cairo_save(c);
            cairo_translate(c,x+8.*age,y+1.1*sin(3.*age+i));
            cairo_scale(c,1.,.136);
            cairo_arc(c,0.,0.,r,.31*i,.31*i+4.71);cairo_restore(c);
            a.line(.97,1.29,.77*a0);
            a.M({x-r*.67,y+1.5});a.L({x+r*.5,y+1.25});
            a.line(.088,1.,.42*a0);
        }
        double vy=(gull?46.:67.)*span*(.56+.78*sq(sin(i*1.02)));
        double vx=(gull?9.:36.)+59.*sin(21.*i);
        double h=age*(vy-168.*age);
        if(h<0.)continue;
        V drop{x+age*vx,y-h};
        double brightness=.65+.35*cos(i*13.3+age*24.);
        a.M(drop);a.L(drop+V{vx,336.*age-vy}*.015);
        a.line(i%6?.99:.131,.74+.91*brightness,.86);
        a.dot(drop,.35+.73*brightness,1.,brightness);
    }
}
// Integrate moving wing edges over a short shutter interval. Composite in
// premultiplied alpha so a dark wing crossing a pale sky keeps its opacity.
template<class F>
inline void expose(cairo_t*c,double t,F render,double left,double top,double width,double height){
    cairo_save(c);
    cairo_rectangle(c,left,top,width,height);cairo_clip(c);
    cairo_push_group_with_content(c,CAIRO_CONTENT_COLOR_ALPHA);
    for(int i=-1;i<=1;i++){
        cairo_push_group_with_content(c,CAIRO_CONTENT_COLOR_ALPHA);
        cairo_set_operator(c,CAIRO_OPERATOR_OVER);
        render(c,t+i*.0043);
        cairo_pop_group_to_source(c);
        cairo_set_operator(c,CAIRO_OPERATOR_ADD);
        cairo_paint_with_alpha(c,i==0?.62:.19);
    }
    cairo_pop_group_to_source(c);cairo_set_operator(c,CAIRO_OPERATOR_OVER);
    cairo_paint(c);cairo_restore(c);
}
inline void draw(cairo_t *c,double t){
    if(t>14.86 && t<26.28)return;
    cairo_save(c);
    cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
    if(t>5.1 && t<11.45)expose(c,t,flyby,662,0,778,471);
    else flyby(c,t);
    spray(c,t,false);
    if(t>26.34 && t<34.56)expose(c,t,gulls,0,0,1440,422);
    else gulls(c,t);
    spray(c,t,true);
    cretaceous(c,t);
    feathered(c,t);
    dart(c,t);
    murmuration(c,t);
    passage(c,t);
    if(t>244.3 && t<261.36)expose(c,t,roost,790,0,650,452);
    else roost(c,t);
    cairo_restore(c);
}
} // namespace flight
