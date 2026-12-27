async function runChecks(mode) {
 const wait=ms=>new Promise(r=>setTimeout(r,ms));
 const check=(b,s)=>{if(!b)throw Error(s)};
 if(mode==='bench'){
    const a=[],dot=document.createElement('div');
    dot.style.cssText='position:fixed;left:0;top:0;width:9px;height:9px;z-index:12';
    document.body.append(dot);
    const gl=document.createElement('canvas').getContext('webgl');
    const ext=gl?.getExtension('WEBGL_debug_renderer_info');
    const gpu=ext?gl.getParameter(ext.UNMASKED_RENDERER_WEBGL):'unknown';
    let previous=0,n=0,dragging=false,t0=performance.now();
    function step(t){
      const dt=t-t0,u=dt*.002,hold=dt%4000>2000;
      input(innerWidth*.5+Math.sin(u)*innerWidth*.17,innerHeight*.51+Math.sin(u*2)*innerHeight*.13,
        'black',.78,hold===dragging?'':hold?'drag':'drop',0,0);
      dragging=hold;dot.style.backgroundColor='rgb('+(80+(n++*11)%80)+',120,143)';
      if(previous&&dt>=1000&&dt<7000)a.push(t-previous);
      previous=t;
      if(dt<7000) requestAnimationFrame(step);
      else {
        a.sort((x,y)=>x-y);
        post('ok '+JSON.stringify({fps:+(1000*a.length/a.reduce((x,y)=>x+y,0)).toFixed(1),
          p95ms:+a[Math.floor(a.length*.95)].toFixed(2),maxMs:+a.at(-1).toFixed(2),gpu,dpr:devicePixelRatio}));
      }
    }
    requestAnimationFrame(step);return;
 }
 let x=innerWidth*.5,y=innerHeight*.5;
 const play=(a='',c='black',s=.55)=>input(x,y,c,s,a,0,120);
 for(const c of ['black','orange','calico','ragdoll','tabby','siamese','abyssinian','blue'])for(const s of [.55,.78,1.16]){
    play('',c,s);await wait(120);check(CatRig.coat===c,'coat');check(!ctx.isContextLost(),'context lost');
 }
 for(const a of ['left','right','both','scroll','drag','','drop']){
    x+=9;play(a);await wait(140);if(a==='drag')check(held&&yarn,'drag');
 }
 check(!held&&yarn,'drop');await wait(1000);check(!yarn,'fade');
 check(ctx.getImageData(0,0,canvas.width,canvas.height).data.some(v=>v),'blank');
 input(x,y,'tabby',.78,'',0,0,true,30,1,true);
 let draws=0,stamp=last;
 const start=performance.now();
 while(performance.now()-start<1000){
    await new Promise(requestAnimationFrame);
    if(stamp!==last){draws++;stamp=last;}
 }
 check(draws>0&&draws<=Math.ceil((performance.now()-start)*.03)+2,'30 fps cap '+draws);
 check(lastMood&&yarnColor===1,'widget and yarn settings');
 stopCat();check(!cat&&!napTimer,'pause');play();
 await wait(16200);check(frozen&&cat.state==='sleep','sleep '+cat.state);
 const prev=last;x+=150;play();await wait(200);
 check(!frozen&&last>prev,'wake');
 post('ok 8 coats 3 sizes clicks roll drag drop fade visible 30fps-cap mood pause sleep freeze wake');
}
