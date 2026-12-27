'use strict';
const canvas = document.querySelector('canvas');
const ctx = canvas.getContext('2d');
const ratio = devicePixelRatio;
canvas.width = canvas.height = 300 * ratio;
ctx.scale(ratio, ratio);
let cat, last, lastMove, frame, reported;
let cssX, cssY, lastInput = 0, sleeping = false;
let limit=0, nextDraw=0, yarnColor=0, showWidget=false, lastMood='';
let frameCount = 0, started = 0, worst = 0;
let napTimer=0, frozen=false, economy=true;
function wake(){
    if (!napTimer && !frozen) return;
    clearTimeout(napTimer);
    napTimer=0;
    if (frozen) {
        frozen=false;
        last=performance.now()-16;
        webkit.messageHandlers.status.postMessage('wake');
    }
    frame=requestAnimationFrame(tick);
}
function tick(now) {
    if(limit&&now+.5<nextDraw){frame=requestAnimationFrame(tick);return}
    if(limit){const period=1000/limit;nextDraw=(!nextDraw||now-nextDraw>=period?now:nextDraw)+period;}
    // Reduce idle drawing only while asleep. Any input wakes up the next refresh.
    const rest = !yarn && now-lastInput>1000 && cat.state==='sleep';
    if (rest!==sleeping) {
        sleeping=rest;
        started=frameCount=worst=0;
    }
    if (rest && economy && now-lastInput>15000) {
        frozen=true;
        webkit.messageHandlers.status.postMessage('nap');
        return;
    }
    if (rest && !economy && now-last<30) {
        frame=requestAnimationFrame(tick);
        return;
    }
    if (!started) started = now;
    if (now > started + 500) {
        frameCount++;
        worst = Math.max(worst,now-last);
        if (now > started+3500) {
            webkit.messageHandlers.status.postMessage("fps "+(1000*frameCount/(now-started-500)).toFixed(1)+" worstMs "+worst.toFixed(1));
            started = frameCount = worst = 0;
        }
    }
    const dt = Math.min(rest ? .12 : .05, Math.max(.001, (now-last)/1000));
    last = now;
    const p = cat.update(dt, now);
    if(showWidget){
      const mood=held?'yarn':cat.state==='sleep'?'sleep':['sit','lieDown'].includes(cat.state)?'sit':now-lastInput<220?'play':'idle';
      if(lastMood!==mood){lastMood=mood;webkit.messageHandlers.status.postMessage('mood '+mood)}
    }
    // Keep the original world coordinates for the rig, but repaint only the cat.
    const x = Math.round(p.x)-150, y = Math.round(p.y)-190;
    if (x!==cssX || y!==cssY) {
        canvas.style.transform = 'translate3d('+x+'px,'+y+'px,0)';
        cssX=x; cssY=y;
    }
    ctx.clearRect(0,0,300,300);
    ctx.save();
    ctx.translate(-x,-y);
    CatRig.draw(ctx,p.pose,{x:p.x,y:p.y,scale:p.scale,view:[0,0,innerWidth,innerHeight]});
    ctx.restore();
    drawYarn(p,dt,now);
    if (!reported) {
        reported = true;
        webkit.messageHandlers.status.postMessage('drawn');
    }
    if (rest && economy) {
        napTimer=setTimeout(()=>{napTimer=0;frame=requestAnimationFrame(tick)},78);
    } else frame = requestAnimationFrame(tick);
}
function input(x,y,coat,scale,action,dx,dy,save=true,fps=0,ball=0,widget=false) {
    if (fps!==limit){limit=fps;nextDraw=0;frameCount=started=worst=0}
    if(widget!==showWidget){lastMood='';showWidget=widget}
    yarnColor=ball;
    const now = performance.now();
    economy=save;
    wake();
    lastInput=now;
    if (CatRig.coat!==coat) CatRig.coat = coat;
    if (!cat) {
        cat = CatController.create({x,y,scale});
        cat.setBounds(innerWidth,innerHeight);
        last = now-16;
        frame = requestAnimationFrame(tick);
    }
    cat.setScale(scale);
    if (!lastMove || x!==lastMove.x || y!==lastMove.y) {
        cat.pointerMove(x,y,now);
        lastMove = {x,y};
    }
    if (action==='drag' && !held) beginYarn(x,y,scale);
    if (action==='drop' && held) releaseYarn(now);
    if (action==='drag' || action==='drop') return;
    if (action==='scroll') cat.scroll(dx,dy,now);
    else if (action) cat.press(action,x,y,now);
}
function stopCat() {
    nextDraw=0;lastMood="";cancelAnimationFrame(frame);
    clearTimeout(napTimer);
    napTimer=0;
    frozen=reported=false;
    frameCount=started=worst=0;
    held = false;
    yarn = cat = lastMove = null;
    ballCanvas.hidden = true;
    ctx.clearRect(0,0,300,300);
}
window.onerror = message => webkit.messageHandlers.status.postMessage(String(message));


// Separate layer lets the released ball travel independently of the cat.
const ballCanvas = canvas.cloneNode();
document.body.append(ballCanvas);
const brush = ballCanvas.getContext('2d');
brush.scale(ratio,ratio);
const sin = Math.sin(CatRig.ELEVATION), cos = Math.cos(CatRig.ELEVATION);
let yarn, held = false, released, gripTime, grabbed;
function beginYarn(x,y,scale) {
    yarn = createYarn();
    yarn.bounds(0,innerWidth,0,innerHeight,scale,true);
    const b = yarn.b;
    b.x = x;
    b.z = (y+b.r*cos)/sin;
    for (const [i,t] of b.tail.entries()) {
        t.x = x+i*b.r*.2;
        t.z = b.z+Math.sin(i*.62)*b.r*.42;
    }
    held = true;
    gripTime = 0;
    grabbed = cat.grab({height:b.r*1.45/scale,dy:b.r*cos});
}
function releaseYarn(now) {
    cat.drop();
    held = false;
    released = now;
    const b = yarn.b;
    const speed = Math.hypot(b.vx,b.vz);
    const factor = speed < 60 ? 0 : Math.min(1,1100/speed);
    b.vx *= factor;
    b.vz *= factor;
}
function drawYarn(p,dt,now) {
    if (!yarn) return;
    const b = yarn.b;
    if (held) {
        if (!grabbed) grabbed = cat.grab({height:b.r*1.45/p.scale,dy:b.r*cos});
        gripTime += dt;
        const g = p.grip?.g || 0, angle = p.pose.root.yaw;
        const x = p.hotspot.x, y = p.hotspot.y+b.r*cos;
        const tx = x+g*((p.grip?.x || 0)+Math.sin(angle)*b.r*.85-x);
        const ty = y+g*((p.grip?.y || 0)+Math.cos(angle)*b.r*.85*sin-y);
        const blend = Math.max(1-Math.exp(-dt/.035),Math.min(1,gripTime/.3));
        yarn.carry(b.x+(tx-b.x)*blend,b.z+(ty/sin-b.z)*blend,dt);
    } else if (now-released>=900) {
        ballCanvas.hidden = true;
        yarn = null;
        return;
    }
    yarn.step(dt,held);
    const x = Math.round(b.x)-150, y = Math.round(b.z*sin)-150;
    ballCanvas.hidden = false;
    ballCanvas.style.opacity = held ? 1 : Math.min(1,(900-now+released)/500);
    ballCanvas.style.transform = 'translate3d('+x+'px,'+y+'px,0)';
    brush.clearRect(0,0,300,300);
    brush.save();
    brush.translate(-x,-y);
    if(yarnColor)brush.filter='hue-rotate('+[0,302,165,95][yarnColor]+'deg)';
    yarn.draw(brush);
    brush.restore();
}

