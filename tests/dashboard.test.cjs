/*
 * Deterministic UI/animation checks. Run with Node.js >= 18:
 *   node tests/dashboard.test.cjs
 * Optional actual Canvas 2D rendering:
 *   DASH_NATIVE_CANVAS=1 node tests/dashboard.test.cjs
 * (requires @napi-rs/canvas; the dashboard itself has no dependencies.)
 */
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const crypto = require('node:crypto');
const root = path.join(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'ui/dashboard.html'), 'utf8');
const header = fs.readFileSync(path.join(root, 'firmware/bench-test/dashboard.h'), 'utf8');
assert.equal(header.split('R"rawliteral(\n')[1].split('\n)rawliteral";')[0], html, 'regenerate dashboard.h');
const source = html.match(/<script>([\s\S]*?)<\/script>/)[1];
// Expose the closure only to this test VM, never to the real dashboard.
const instrumented = source.replace(/\}\)\(\);\s*$/, `
  __snapshot = function(){return {visual:lastVisual,target:target,mode:mode,
    demoTime:demoTime,paused:paused,status:$('sourceText').textContent};};
})();`);
const native = process.env.DASH_NATIVE_CANVAS === '1' ? require('@napi-rs/canvas') : null;
function harness(demo) {
  let time=100000, nextPoll=100100, requests=0, callbacks=[], polls=[], texts=[], geometry=[], els={}, saved={};
  let connected=true, packet={rpm:4512,temp:91.1,oilPress:4.1,voltage:14.3,fuel:41,speed:null,demo:true};
  const image=native ? native.createCanvas(1024,637) : null;
  const raw=image ? image.getContext('2d') : {};
  const names=['fillText','moveTo','lineTo','fillRect','arc','strokeRect','fill','stroke'];
  const ctx=new Proxy(raw,{
    get(obj,key){
      if(names.includes(key))return function(...args){
        if(key==='fillText')texts.push({value:args[0],x:args[1],y:args[2]});
        else {assert(args.slice(0,key==='arc'?5:args.length).every(Number.isFinite),'nonfinite drawing coordinate: '+key);geometry.push([key,...args,key==='fill'||key==='fillRect'?String(obj.fillStyle):key==='stroke'||key==='strokeRect'?String(obj.strokeStyle):'']);}
        if(image)return obj[key](...args);
      };
      if(key==='clearRect')return (...args)=>{texts=[];geometry=[];if(image)obj.clearRect(...args);};
      if(!image&&['createLinearGradient','createRadialGradient'].includes(key))return ()=>({addColorStop(){}});
      if(!image&&key==='createPattern')return ()=>({});
      if(!image)return obj[key]||(()=>{});
      const val=obj[key];return typeof val==='function'?val.bind(obj):val;
    },
    set(obj,key,val){obj[key]=val;return true;}
  });
  const el=id=>els[id]||(els[id]={style:{},className:'',textContent:'',value:'',attrs:{},setAttribute(key,val){this.attrs[key]=val;}});
  const buttons=['edash','jzx','lfa'].map(mode=>({className:'',attrs:{},getAttribute(){return mode;},setAttribute(key,val){this.attrs[key]=val;}}));
  el('tabs').getElementsByTagName=()=>buttons;
  el('display').getContext=()=>ctx;
  class Clock extends Date{static now(){return time;}}
  class Request{
    open(method,url){assert.equal(method,'GET');assert.equal(url,'/data');}
    send(){requests++;this.readyState=4;this.status=connected?200:404;this.responseText=JSON.stringify(packet);this.onreadystatechange();}
  }
  const sandbox={document:{getElementById:el,documentElement:{},createElement(){return native?native.createCanvas(18,18):{getContext:()=>({fillRect(){}})};}},
    location:{protocol:demo?'file:':'http:',search:''},window:{innerWidth:1024,innerHeight:768,devicePixelRatio:1,addEventListener(){}},
    localStorage:{getItem:k=>saved[k],setItem:(k,v)=>{saved[k]=v;}},
    Date:Clock,Math,JSON,isFinite,XMLHttpRequest:Request,requestAnimationFrame:f=>callbacks.push(f),setInterval:(f,ms)=>{assert.equal(ms,100);polls.push(f);},setTimeout(){},__snapshot:null};
  vm.runInNewContext(instrumented,sandbox);
  function advance(ms,step=35){
    const end=time+ms;
    while(time<end){time=Math.min(end,time+step);while(time>=nextPoll){nextPoll+=100;polls.forEach(f=>f());}callbacks.splice(0).forEach(f=>f());}
  }
  return {advance,el,snapshot:()=>sandbox.__snapshot(),texts:()=>texts.map(t=>t.value),geometry:()=>crypto.createHash('sha256').update(JSON.stringify(geometry)).digest('hex'),
    hash:()=>image?crypto.createHash('sha256').update(image.toBuffer('image/png')).digest('hex'):null,
    selectMode(m){buttons[['edash','jzx','lfa'].indexOf(m)].onclick();advance(35);assert.equal(saved['dash2105-style'],m);assert.equal(buttons.filter(b=>b.attrs['aria-pressed']==='true').length,1);},
    scenario(s){el('scenario').value=s;el('scenario').onchange();},
    rpm(r){el('rpmRange').value=String(r);el('rpmRange').oninput();},
    setPacket(p){packet={...packet,...p};},connection(v){connected=v;},requests:()=>requests
  };
}
const close = (a,b,tolerance=15)=>assert(Math.abs(a-b)<tolerance,`${a} not within ${tolerance} of ${b}`);
const h=harness(true);
h.advance(1100);assert(h.snapshot().visual.rpm>7900,'startup sweep peaks');
assert.equal(h.snapshot().status,'ТЕСТ ШКАЛ');assert(!h.texts().includes('ПРЕВЫШЕНИЕ ОБОРОТОВ'));
h.advance(965);const before=h.snapshot().visual.rpm;h.advance(70);
assert.equal(h.snapshot().status,'ДЕМО');assert(Math.abs(h.snapshot().visual.rpm-before)<120,'startup settles smoothly');
for(const mode of ['edash','jzx','lfa']){
  h.selectMode(mode);h.rpm(1500);h.advance(900);
  close(h.snapshot().visual.rpm,1500);const low=h.geometry();const lowHash=h.hash();
  h.rpm(5400);h.advance(140);
  const mid=h.snapshot().visual.rpm;assert(mid>1500&&mid<5400,mode+' eased intermediate rpm');
  assert.notEqual(h.geometry(),low,mode+' changes needle/segments');
  h.advance(900);close(h.snapshot().visual.rpm,5400);assert.notEqual(h.geometry(),low,mode+' high geometry');
  if(native)assert.notEqual(h.hash(),lowHash,mode+' canvas pixels changed');
  h.rpm(1700);h.advance(150);assert(h.snapshot().visual.rpm>1700&&h.snapshot().visual.rpm<5400);
  h.advance(900);close(h.snapshot().visual.rpm,1700);
  h.scenario('hot');h.advance(140);assert(h.texts().includes('ПЕРЕГРЕВ ОЖ'));
  h.scenario('limit');h.advance(140);assert(h.texts().includes('ПРЕВЫШЕНИЕ ОБОРОТОВ'));
  const warning1=h.hash();h.advance(220);if(native)assert.notEqual(h.hash(),warning1,'warning pulse pixels change');
  h.scenario('both');h.advance(140);assert(h.texts().includes('КРИТИЧЕСКИЕ ПОКАЗАНИЯ'));
  h.scenario('missing');h.advance(140);assert.equal(h.snapshot().visual.rpm,null);assert(h.texts().includes('—'));
}
h.rpm(4000);h.advance(900);const steady=h.snapshot().visual.rpm;
h.el('sweep').onclick();h.advance(245);assert(h.snapshot().visual.rpm<100);h.advance(855);assert(h.snapshot().visual.rpm>7900);
h.advance(970);const nearEnd=h.snapshot().visual.rpm;h.advance(70);close(h.snapshot().visual.rpm,steady);assert(Math.abs(nearEnd-steady)<100,'manual sweep returns smoothly');
h.scenario('auto');h.advance(900);h.el('pause').onclick();h.advance(600);let frozen=h.snapshot().demoTime;h.advance(400);assert.equal(h.snapshot().demoTime,frozen);
h.el('pause').onclick();h.advance(150);assert(h.snapshot().demoTime>frozen);
let prior=h.snapshot().target.speed;
for(let i=0;i<115;i++){h.advance(100,100);let speed=h.snapshot().target.speed;assert(Math.abs(speed-prior)<6,'continuous speed over repeated cycle');prior=speed;}
const l=harness(false);
l.advance(160);assert.equal(l.snapshot().status,'ПЛАТА / ДЕМО');assert.equal(l.snapshot().visual.speed,null);assert.equal(l.el('stage').className,'live');
l.setPacket({rpm:6500,temp:105,speed:45});l.advance(1000);assert(!l.texts().includes('ПРЕВЫШЕНИЕ ОБОРОТОВ'));assert(!l.texts().includes('ПЕРЕГРЕВ ОЖ'));close(l.snapshot().visual.speed,45);
l.setPacket({rpm:6501,temp:105.1});l.advance(140);assert(l.texts().includes('КРИТИЧЕСКИЕ ПОКАЗАНИЯ'));
l.connection(false);l.advance(2200);assert.equal(l.snapshot().status,'НЕТ СВЯЗИ');assert.equal(l.snapshot().visual.rpm,null);
l.setPacket({rpm:2000,temp:90,speed:null});l.connection(true);l.advance(1000);assert.equal(l.snapshot().status,'ПЛАТА / ДЕМО');close(l.snapshot().visual.rpm,2000);assert.equal(l.snapshot().visual.speed,null);
assert(l.requests()>20);
console.log('PASS: startup/retest sweep, 3 styles with rising/falling RPM, warnings, missing data, pause/resume, continuous demo speed, exact thresholds, /data disconnect/reconnect, generated header'+(native?', native Canvas pixels':''));
