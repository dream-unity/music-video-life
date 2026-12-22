const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const code = fs.readFileSync(path.join(__dirname,'gulls.js'),'utf8');
const noop = () => {};
const document = {
  createElement: () => ({getContext: () => ({
    beginPath:noop, moveTo:noop, lineTo:noop, stroke:noop, drawImage:noop
  })})
};
const createGulls = vm.runInNewContext(code+'\ncreateGulls',{document});
const {draw,patches} = createGulls({naturalWidth:2904,naturalHeight:1080});

// Track projected outlines, including control points and possible stroke bleed.
function frame(t,flight=0) {
  let tx=0, ty=0, size=1;
  const stack=[], points=[], centres=[], prints=[];
  function point(x,y) {
    const u=tx+x*size, v=ty+y*size;
    assert.ok(u>=1762 && u<=2708 && v>=2 && v<=383);
    points.push(u,v);
  }
  function circle(x,y,r) {
    point(x-r,y-r);
    point(x+r,y+r);
  }
  const ctx = {
    globalAlpha:1, beginPath:noop, fill:noop, stroke:noop,
    save(){ stack.push([tx,ty,size,this.globalAlpha]); },
    restore(){ [tx,ty,size,this.globalAlpha]=stack.pop(); },
    translate(x,y){ tx+=x; ty+=y; centres.push(x,y); },
    scale(k){ size*=k; },
    arc:circle,
    ellipse(x,y,r,h){ circle(x,y,Math.max(r,h)); },
    lineTo:point, moveTo:point,
    quadraticCurveTo(x,y,u,v){ point(x,y); point(u,v); },
    bezierCurveTo(x,y,u,v,a,b){ point(x,y); point(u,v); point(a,b); },
    drawImage(image,sx,sy,sw,sh,x,y,w,h){
      point(x,y); point(x+w,y+h);
      prints.push([x,y,w,h,this.globalAlpha]);
    }
  };
  draw(ctx,t,{flight});
  assert.equal(stack.length,0);
  assert.equal(ctx.globalAlpha,1);
  return {centres,points,prints};
}

test('exactly the original print at rest, then a gradual handoff',()=>{
  const original=Array.from(patches,({x,y,canvas})=>[x,y,canvas.width,canvas.height,1]);
  assert.deepEqual(frame(0).prints,original);
  assert.deepEqual(frame(276.64),frame(0));
  assert.ok(frame(.01).prints.every(p=>p[4]>.95));
  assert.equal(frame(.33).prints.length,0);
});

test('the flight cue changes the pose and seeking restores it exactly',()=>{
  const accent=frame(27.06,1);
  assert.notDeepEqual(accent,frame(27.06,0));
  assert.notDeepEqual(accent,frame(27.12,1));
  frame(262);
  assert.deepEqual(accent,frame(27.06,1));
});

test('two gulls stay within the sky and move continuously across the recording',()=>{
  for(const level of [0,1]) {
    let prev;
    for(let i=1;i/30<276.64;i++) {
      const {centres}=frame(i/30,level);
      assert.equal(centres.length,4);
      if(prev) centres.forEach((n,j)=>assert.ok(Math.abs(n-prev[j])<6));
      prev=centres;
    }
  }
});
