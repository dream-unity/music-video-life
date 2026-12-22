// Keep the illustrated pair and solitary eagle in the opening artwork.
// Later, new birds enter from the edge. Draw each wing from the shoulder
// through a moving wrist to the swept tip, with a delayed upstroke.
function migration(c,t,fade) {
  const {sin,cos,PI}=Math;
  for (const from of [27.06,176.38,226.24]) {
    const age=t-from;
    if (age<=0 || age>17) continue;
    const count=from>220?18:5;
    c.fillStyle=from>175?'#3c3b36':'#594a38';
    for (let i=0;i<count;i++) {
      const phase=age-.48*(i%5)-.11*i;
      if (phase<0) continue;
      const a=phase/14;
      const x=2994-3180*a+37*cos(i*23);
      const y=196+87*sin(7*a+i*.08)+56*sin(i*14.7)+19*cos(i+11*a);
      const turn=sin(8*a+i*.4);
      const flap=phase*2*PI*(1.4+.05*cos(i))+i*.7;
      const beat=.12+.74*fade(-.4,.56,sin(2.4*phase+.5*i));
      const span=(from>220?10:21)*(1+sin(i*1.77)*.22)*(.9+.35*sin(PI*a));
      c.save();
      c.translate(x,y);
      c.rotate(turn*.17);
      c.scale(span,span);
      c.globalAlpha=.74*fade(0,.85,phase)*(1-fade(12,14,phase));
      for (const side of [-1,1]) {
        const tip=-.28-beat*cos(flap-.82)+side*turn*.42;
        const wrist=-.24-beat*.56*cos(flap)+side*turn*.15;
        const reach=.69+side*.28+beat*.18*sin(flap);
        c.beginPath();
        c.moveTo(-.18,0);
        c.quadraticCurveTo(.08*side,wrist-.13,.28*side,wrist);
        c.quadraticCurveTo(.54*side,wrist,side*reach,tip);
        c.quadraticCurveTo(.48*side,wrist+.18,.26*side,wrist+.12);
        c.lineTo(.12,.05);
        c.closePath();
        c.fill();
      }
      c.beginPath();
      c.ellipse(-.08,0,.265,.074,0,0,2*PI);
      c.fill();
      c.restore();
    }
  }
  // Swimming shoals. The leading edge of the turn reaches trailing
  // individuals later. Their tails oscillate about the caudal joint.
  if (t<53 || t>80) return;
  for (let i=0;i<22;i++) {
    const age=t-53-.35*i;
    if (age<0) continue;
    const x=2980-age*84+94*cos(i*53+age*.56);
    const y=602+65*sin(i*85)+44*cos(age*.82)+12*sin(3*age+i);
    const tail=4*sin(12*age+i);
    c.save();
    c.translate(x,y);
    c.rotate(.26*sin(age*.82));
    c.globalAlpha=.54*fade(0,2,age)*(1-fade(12,16,age));
    c.fillStyle='#215065';
    c.beginPath();
    c.moveTo(-11,0);
    c.quadraticCurveTo(-5,-6,8,-.6);
    c.lineTo(16,tail-4);
    c.lineTo(15,tail+4);
    c.lineTo(8,.6);
    c.quadraticCurveTo(-5,6,-11,0);
    c.fill();
    c.restore();
  }
}
