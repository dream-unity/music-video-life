// True Nature • Two gulls in the upper-right sky of the 2904 × 1080 print.
// Everything runs from recording time, including the lag of the outer feathers.
function createGulls(image) {
  const {sin, cos, PI, min, max} = Math;
  const scaleX = (image.naturalWidth || image.width) / 2904;
  const scaleY = (image.naturalHeight || image.height) / 1080;
  function print(c,x,y,w,h,px,py) {
    c.drawImage(image,x*scaleX,y*scaleY,w*scaleX,h*scaleY,px,py,w,h);
  }
  const paper = '#fff3da', quill = '#79644e', ink = '#5a4837';

  // Only the ink footprints are covered. Sample parallel hatching a little
  // above or below each bird. Soft edges keep the grain of the actual print.
  function repair(x,y,w,h,dx,dy,strokes,r) {
    const canvas = document.createElement('canvas');
    canvas.width = w;
    canvas.height = h;
    const c = canvas.getContext('2d');
    c.lineJoin = c.lineCap = 'round';
    c.beginPath();
    for (const points of strokes) {
      c.moveTo(points[0]-x,points[1]-y);
      for (let i=2; i<points.length; i+=2) c.lineTo(points[i]-x,points[i+1]-y);
    }
    for (let i=5; i>=0; --i) {
      c.lineWidth = 2*(r+i);
      c.globalAlpha = 1/(i+1);
      c.stroke();
    }
    c.globalCompositeOperation = 'source-in';
    print(c,x+dx,y+dy,w,h,0,0);
    return {x,y,canvas};
  }
  const patches = [
    repair(1995,128,160,88,6,42,[
      [2013,198,2042,184,2052,182,2070,182,2080,184,2090,190,2096,187],
      [2079,191,2077,181,2092,166,2114,155,2137,146]
    ],9),
    repair(1894,215,112,76,41,27,[
      [1908,276,1928,265,1939,261,1953,261,1964,264,1969,263],
      [1956,261,1963,249,1973,239,1990,229]
    ],6)
  ];

  function gull(c,x,y,size,heading,bank,phase,power) {
    c.save();
    c.translate(x,y);
    c.scale(size,size);
    c.lineJoin = c.lineCap = 'round';
    function stroke(colour,width) {
      c.strokeStyle = colour;
      c.lineWidth = width;
      c.stroke();
    }
    function wash(colour) {
      c.fillStyle = colour;
      c.fill();
    }

    // Orthographic view of the orbit, with the eye just above the water.
    // Foreshortening and banking come from the same heading as the flight.
    const fx=cos(heading), fz=-sin(heading), fy=-.21*fz;
    const sx=fz*cos(bank), sy=sin(bank)+.21*fx*cos(bank);
    const ux=fz*sin(bank), uy=-cos(bank)+.21*fx*sin(bank);
    const arm=.31*power*sin(phase), hand=.49*power*sin(phase-.83);
    const reach=cos(arm), span=cos(hand), lift=sin(arm), tip=sin(hand);
    function wing(side) {
      // Shoulder to wrist and wrist to wingtip rotate independently.
      // The first coordinate measures span, the next camber, the last sweep.
      function p(r,u,f) {
        f*=1-.83*Math.abs(fz);
        const a=min(32,r), b=r-a;
        const s=side*(a*reach+b*span), h=u+a*lift+b*tip;
        return [s*sx+h*ux+f*fx,s*sy+h*uy+f*fy];
      }
      c.beginPath();
      c.moveTo(...p(3,2,4));
      c.bezierCurveTo(...p(19,16,8),...p(31,14,7),...p(42,12,4));
      c.quadraticCurveTo(...p(57,9,1),...p(71,10,-6));
      c.quadraticCurveTo(...p(60,5,-6),...p(51,4,-5));
      c.bezierCurveTo(...p(33,2,-6),...p(19,3,-8),...p(3,-4,-7));
      wash('#c8b499');
      stroke(quill,1.16);
      c.beginPath();
      c.moveTo(...p(4,2,3));
      c.quadraticCurveTo(...p(24,16,7),...p(46,10,3));
      stroke(paper,1.6);
      c.beginPath();
      c.moveTo(...p(5,-1,-5));
      c.quadraticCurveTo(...p(26,8,1),...p(47,7,-4));
      for (let i=0;i<4;i++) {
        c.moveTo(...p(40+i*4,8,-1));
        c.quadraticCurveTo(...p(51+i*2,7.5-i,-4),...p(71-i*4.7,10-i*1.43,-6));
      }
      for (let i=11; i<36; i+=3) {
        c.moveTo(...p(i,6-3.4*(1-i/36)**2,1));
        c.lineTo(...p(i+6,2.3-4*(1-i/36)**2,-6));
      }
      stroke('rgba(91,68,46,.55)',.86);
    }

    const near = fx<0 ? -1 : 1;
    wing(-near);
    const tx=-31*fx, ty=-31*fy;
    c.beginPath();
    c.moveTo(0,-3);
    c.quadraticCurveTo(tx*.73,ty-3,tx+7*sx,ty+7*sy);
    c.quadraticCurveTo(tx-fx*6,ty-fy*6,tx-7*sx,ty-7*sy);
    c.quadraticCurveTo(tx*.5,ty+5,0,4);
    wash('#bba78e');
    stroke(quill,1.28);
    c.beginPath();
    c.ellipse(-4*fx,-4*fy,5.8+10*Math.abs(fx),5,-.43*fx*fz,0,2*PI);
    wash('#dbc6a6');
    stroke(quill,1.15);
    c.beginPath();
    c.moveTo(0,2.5);
    c.quadraticCurveTo(-14*fx,-14*fy+5,tx,ty);
    c.moveTo(-2*fx,0);
    c.lineTo(tx,ty-1);
    stroke('rgba(112,88,63,.6)',.8);
    wing(near);

    // A light crown, a tapered bill and one pen mark for the eye.
    const hx=12*fx, hy=12*fy-2.5;
    c.beginPath();
    c.moveTo(hx+2*fx,hy+1);
    c.lineTo(hx+11*fx,hy+5*fy+1);
    c.lineTo(hx+2*fx,hy-1.4);
    wash(ink);
    c.beginPath();
    c.ellipse(hx,hy,4.4,3.35,0,.35*PI,2.1*PI);
    wash(paper);
    stroke('rgba(101,77,54,.55)',.93);
    c.beginPath();
    c.arc(hx+fx*2.25,hy-.44,.74,0,2*PI);
    wash(ink);
    c.restore();
  }

  function draw(c,t,cue) {
    const length=276.64, ramp=.84;
    const age=max(0,min(t,length-t)), v=min(1,age/ramp);
    const s=max(0,min(length-ramp,t-ramp/2+(t<length/2?1:-1)*ramp*(1-v)**2/2));
    const u=2*PI*s/(length-ramp);
    const mix=min(1,age/.32), wind=(cue?.flight || 0)*v;
    const start=-2.005;
    const angle=start+15*u+.23*sin(4*u)+.12*sin(13*u);
    const sway=16*sin(6*u)+11*sin(19*u);
    const rise=18*(cos(angle)-cos(start))+9*sin(21*u)+6*sin(11*u)
      -12*(1-cos(5*u))-15*wind;
    if (mix>0) {
      for (let n=0; n<2; n++) {
        const a=angle+n*(.12*sin(17*u)-.077*sin(9*u));
        const x=2074-120*n+215*(sin(a)-sin(start))+sway+n*17*sin(12*u);
        const y=182+78*n+rise+n*(10*sin(16*u)+7*sin(27*u)-8*wind-5*(1-cos(14*u)));
        const size=(n ? .664 : 1)*(1-.116*(cos(a)-cos(start))+.033*sin(8*u));
        const bend=min(1,s/4,(length-ramp-s)/4);
        const bank=-.29-.12*n+bend*(2-bend)*(.72+.12*n+.12*sin(31*u+2*n)+.085*wind);
        const burst=max(0,cos(27*u+1.32*n+.53*sin(8*u)))**2;
        const power=v*v*(.058+.68*burst+.32*wind);
        const phase=2*PI*(1.52+.13*n)*s+.86*sin(26*u)+2.1*n;
        gull(c,x,y-1.15*power*sin(phase-.8),size,a,bank,phase,power);
      }
    }
    // Settle onto the exact printed linework when the recording ends.
    if (mix<1) {
      c.save();
      c.globalAlpha*=1-mix;
      for (const {x,y,canvas} of patches)
        print(c,x,y,canvas.width,canvas.height,x,y);
      c.restore();
    }
  }
  return {patches,draw};
}
