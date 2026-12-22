#pragma once
static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>2105 / Digital instruments</title>
<style>
*{box-sizing:border-box}
html,body{margin:0;width:100%;height:100%;background:#030405;color:#edf0f4;overflow:hidden;font-family:Arial,Helvetica,sans-serif;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
#stage{position:absolute;width:1024px;height:768px;overflow:hidden;background:#080b0f;-webkit-transform-origin:top left;transform-origin:top left}
#top{position:absolute;top:0;left:0;right:0;height:65px;background:#0b0e12;border-bottom:1px solid #252b32;padding:12px 26px;z-index:3;white-space:nowrap}
#top .name{display:inline-block;width:240px;font-size:19px;font-weight:bold;letter-spacing:2px;vertical-align:middle}
#top .name small{display:block;color:#89949d;font-size:10px;font-weight:normal;letter-spacing:2px;margin-top:3px}
#tabs{display:inline-block;vertical-align:middle}
button,select{font-family:Arial,Helvetica,sans-serif;color:#9daab4;background:#141a20;border:1px solid #343e47;border-radius:4px;font-size:13px;font-weight:bold;padding:11px 15px;cursor:pointer;white-space:nowrap;-webkit-appearance:none;appearance:none}
button:focus,select:focus{outline:2px solid #9de8d7;outline-offset:1px}
button.active{background:#e5e8e8;color:#101419;border-color:#e5e8e8}
#tabs button{margin:0 3px;padding:11px 20px;letter-spacing:1px}
#source{position:absolute;right:26px;top:23px;font-size:12px;letter-spacing:1px;color:#aab8bf}
#sourceDot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:7px;background:#eeb93a}
#source.live #sourceDot{background:#64d99e;box-shadow:0 0 8px #64d99e}
#source.lost #sourceDot{background:#ff564f}
#display{position:absolute;left:0;top:65px;width:1024px;height:637px}
#controls{position:absolute;bottom:0;left:0;right:0;height:66px;background:#0b0e12;border-top:1px solid #252b32;padding:11px 22px;z-index:5;white-space:nowrap}
#controls label{font-size:11px;letter-spacing:1px;color:#a3b0bb;margin-right:8px}
#controls select{width:218px;background:#141a20;padding-right:24px}
#controls input[type=range]{width:170px;vertical-align:middle;margin:0 9px;-webkit-appearance:none;background:#38414d;height:5px;border-radius:4px}
#controls input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:20px;height:20px;border-radius:50%;background:#dcebed;border:2px solid #151b21}
#sliderValue{display:inline-block;width:62px;color:#e5e9ec;font-size:13px;font-weight:bold;vertical-align:middle}
#demoButtons{display:inline-block;vertical-align:middle}
#demoButtons button{margin-right:4px}
#full{float:right;padding:10px 12px}
#liveFooter{display:none;color:#89959c;font-size:12px;padding:12px 0;letter-spacing:1px}
#stage.live #demoButtons{display:none}#stage.live #liveFooter{display:inline-block}
#portraitHint{display:none;position:absolute;left:0;right:0;top:0;text-align:center;padding:9px;color:#b5c3cc;background:#0a1014;font-size:13px}
@media (orientation:portrait){#portraitHint{display:block}}
</style>
</head>
<body>
<div id="stage">
  <header id="top">
    <div class="name">2105 <small>ПРИБОРНАЯ ПАНЕЛЬ</small></div>
    <div id="tabs" role="group" aria-label="Стиль панели"><button type="button" data-mode="edash">eDASH</button><button type="button" data-mode="jzx">JZX100</button><button type="button" data-mode="lfa">LFA</button></div>
    <div id="source"><span id="sourceDot"></span><span id="sourceText">ПОДКЛЮЧЕНИЕ</span></div>
  </header>
  <canvas id="display" width="1024" height="637" aria-label="Тахометр, скорость при наличии датчика, температура охлаждающей жидкости, напряжение, давление масла и уровень топлива"></canvas>
  <footer id="controls">
    <div id="demoButtons">
      <label for="scenario">СЦЕНАРИЙ</label><select id="scenario">
        <option value="auto">Автоматический заезд</option><option value="manual">Ручные обороты</option><option value="idle">Холостой ход</option><option value="hot">Перегрев ОЖ</option><option value="limit">Превышение оборотов</option><option value="both">Обе тревоги</option><option value="missing">Нет данных датчиков</option>
      </select>
      <input id="rpmRange" type="range" min="0" max="8000" step="50" value="3800" aria-label="Ручная установка оборотов"><span id="sliderValue">3800</span>
      <button id="sweep" type="button">Тест шкал</button><button id="pause" type="button">Пауза</button>
    </div>
    <div id="liveFooter">ESP32-S3 &nbsp; / &nbsp; ТЕЛЕМЕТРИЯ</div>
    <button id="full" type="button">⛶ &nbsp;Экран</button>
  </footer>
</div>
<div id="portraitHint">Для iPad поверните экран горизонтально</div>
<script>
(function(){
'use strict';
var W=1024,H=637,canvas=document.getElementById('display'),ctx=canvas.getContext('2d'),stage=document.getElementById('stage');
var $=function(id){return document.getElementById(id);};
var PI=Math.PI,TAU=PI*2,keys=['rpm','temp','oilPress','voltage','fuel','speed'],mode='lfa',theme;
var themes={
  edash:{accent:'#adf32c',dim:'#587b25',bg:'#090d0d',panel:'#101915',edge:'#26372a',txt:'#f3f8ed',sub:'#8ba393',red:'#ff5149'},
  jzx:{accent:'#7ee2bd',dim:'#356b58',bg:'#080c0f',panel:'#101b1b',edge:'#344948',txt:'#e5f4ec',sub:'#8faeaa',red:'#ff6a42'},
  lfa:{accent:'#d9eff5',dim:'#657d90',bg:'#0a0c11',panel:'#111720',edge:'#303d4b',txt:'#f3f6f7',sub:'#8798aa',red:'#ff4d49'}
};
var demo=location.protocol==='file:'||/(?:\?|&)demo=1(?:&|$)/.test(location.search), scenario='auto',paused=false,manual=3800,boot=Date.now(),sweepStart=demo?boot:0,demoTime=0,lastDemo=boot;
var target={},current={},lastVisual={},sweepInitial={},lastPacket=0,boardDemo=false,started=false,xhr=null,now=boot,lastFrame=0;
var sweepMin={rpm:0,temp:40,voltage:10,oilPress:0,fuel:0,speed:0},sweepMax={rpm:8000,temp:120,voltage:16,oilPress:8,fuel:100,speed:180};
keys.forEach(function(k){target[k]=null;current[k]=null;});
function clamp(x,a,b){return Math.max(a,Math.min(b,x));}
function ease(t){t=clamp(t,0,1);return t*t*(3-2*t);}
function mix(a,b,t){return a+(b-a)*t;}
function num(v){return typeof v==='number'&&isFinite(v);}
function fmt(k,v){if(!num(v))return '—';return k==='voltage'||k==='oilPress'?v.toFixed(1):String(Math.round(v));}
function setMode(m){if(!themes[m])return;mode=m;theme=themes[m];var buttons=$('tabs').getElementsByTagName('button');for(var i=0;i<buttons.length;i++){var active=buttons[i].getAttribute('data-mode')===m;buttons[i].className=active?'active':'';buttons[i].setAttribute('aria-pressed',active?'true':'false');}try{localStorage.setItem('dash2105-style',m);}catch(e){}}
try{var stored=localStorage.getItem('dash2105-style');if(themes[stored])mode=stored;}catch(e){}
setMode(mode);
var buttons=$('tabs').getElementsByTagName('button');for(var b=0;b<buttons.length;b++){buttons[b].onclick=function(){setMode(this.getAttribute('data-mode'));};}
function fit(){var s=Math.min(window.innerWidth/1024,window.innerHeight/768);stage.style.webkitTransform='scale('+s+')';stage.style.transform='scale('+s+')';stage.style.left=Math.round((window.innerWidth-1024*s)/2)+'px';stage.style.top=Math.round((window.innerHeight-768*s)/2)+'px';}
fit();window.addEventListener('resize',fit);window.addEventListener('orientationchange',function(){setTimeout(fit,150);});
var dpr=Math.min(window.devicePixelRatio||1,1.5);canvas.width=Math.round(W*dpr);canvas.height=Math.round(H*dpr);
stage.className=demo?'':'live';$('scenario').onchange=function(){scenario=this.value;sweepStart=0;paused=false;$('pause').textContent='Пауза';};
$('rpmRange').oninput=$('rpmRange').onchange=function(){manual=Number(this.value);$('sliderValue').textContent=String(manual);scenario='manual';$('scenario').value='manual';sweepStart=0;paused=false;$('pause').textContent='Пауза';};
$('pause').onclick=function(){paused=!paused;this.textContent=paused?'Продолжить':'Пауза';};
$('sweep').onclick=function(){keys.forEach(function(k){sweepInitial[k]=num(lastVisual[k])?lastVisual[k]:sweepMin[k];});sweepStart=Date.now();};
$('full').onclick=function(){var el=document.documentElement;var enter=el.requestFullscreen||el.webkitRequestFullscreen||el.webkitRequestFullScreen;var exit=document.exitFullscreen||document.webkitExitFullscreen||document.webkitCancelFullScreen;if(document.fullscreenElement||document.webkitFullscreenElement){if(exit)exit.call(document);}else if(enter){enter.call(el);}else{this.textContent='Safari: на экран Домой';}};
function parse(d){if(!d||typeof d!=='object'||!('rpm' in d))return;keys.forEach(function(k){target[k]=num(d[k])?d[k]:null;if(!started||current[k]===null||target[k]===null)current[k]=target[k];});started=true;lastPacket=Date.now();boardDemo=d.demo===true;}
function simulated(){var dt=(Date.now()-lastDemo)/1000;lastDemo=Date.now();if(!paused)demoTime+=Math.min(dt,.25);var t=demoTime;var phase=t%11;var rpm=phase<7?mix(1100,6000,ease(phase/7)):mix(6000,1100,ease((phase-7)/4));rpm+=70*Math.sin(t*7);var temp=91+2.6*Math.sin(t*.17);var voltage=14.1+.15*Math.sin(t);var fuel=43+Math.sin(t*.08)*3;
 if(scenario==='manual')rpm=manual;else if(scenario==='idle')rpm=850+35*Math.sin(t*6);else if(scenario==='hot'){rpm=2800;temp=112;}else if(scenario==='limit'){rpm=7200;}else if(scenario==='both'){rpm=7200;temp=112;}else if(scenario==='missing'){rpm=null;temp=null;voltage=null;fuel=null;}
 var oil=num(rpm)?1.6+3.1*clamp(rpm/6500,0,1):null;
 // Continuous acceleration and braking: the cycle no longer resets the speed abruptly.
 var autoSpeed=phase<7?mix(0,115,ease(phase/7)):mix(115,0,ease((phase-7)/4));
 var speed=scenario==='missing'?null:scenario==='idle'?0:scenario==='manual'?clamp((manual-850)*.021,0,180):autoSpeed;
 return {rpm:rpm,temp:temp,oilPress:oil,voltage:voltage,fuel:fuel,demo:true,speed:speed,oilTemp:null};
}
function request(){if(demo){parse(simulated());return;}if(xhr&&xhr.readyState!==4)return;xhr=new XMLHttpRequest();xhr.open('GET','/data',true);xhr.timeout=1500;xhr.onreadystatechange=function(){if(xhr.readyState===4&&xhr.status===200){try{parse(JSON.parse(xhr.responseText));}catch(e){}}};xhr.send(null);}
request();setInterval(request,100);
function text(t,x,y,size,color,align,weight,font){ctx.fillStyle=color;ctx.font=(weight||'normal')+' '+size+'px '+(font||'Arial, Helvetica, sans-serif');ctx.textAlign=align||'left';ctx.textBaseline='middle';ctx.fillText(String(t),x,y);}
function line(x1,y1,x2,y2,c,w){ctx.beginPath();ctx.moveTo(x1,y1);ctx.lineTo(x2,y2);ctx.strokeStyle=c;ctx.lineWidth=w||1;ctx.stroke();}
function rect(x,y,w,h,fill,stroke){if(fill){ctx.fillStyle=fill;ctx.fillRect(x,y,w,h);}if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=1;ctx.strokeRect(x+.5,y+.5,w-1,h-1);}}
function circle(x,y,r,fill,stroke,w){ctx.beginPath();ctx.arc(x,y,r,0,TAU);if(fill){ctx.fillStyle=fill;ctx.fill();}if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=w||1;ctx.stroke();}}
function arc(cx,cy,r,a,b,c,w){if(b<=a)return;ctx.beginPath();ctx.arc(cx,cy,r,a*PI/180,b*PI/180);ctx.strokeStyle=c;ctx.lineWidth=w;ctx.lineCap='butt';ctx.stroke();}
function polar(cx,cy,r,a){a*=PI/180;return [cx+Math.cos(a)*r,cy+Math.sin(a)*r];}
function tick(cx,cy,r1,r2,a,c,w){var p=polar(cx,cy,r1,a),q=polar(cx,cy,r2,a);line(p[0],p[1],q[0],q[1],c,w);}
function polygon(pts,fill,edge){ctx.beginPath();ctx.moveTo(pts[0][0],pts[0][1]);for(var i=1;i<pts.length;i++)ctx.lineTo(pts[i][0],pts[i][1]);ctx.closePath();if(fill){ctx.fillStyle=fill;ctx.fill();}if(edge){ctx.strokeStyle=edge;ctx.lineWidth=1;ctx.stroke();}}
function grad(x1,y1,x2,y2,stops){var g=ctx.createLinearGradient(x1,y1,x2,y2);for(var i=0;i<stops.length;i++)g.addColorStop(stops[i][0],stops[i][1]);return g;}
function radial(cx,cy,r,inner,outer){var g=ctx.createRadialGradient(cx,cy,20,cx,cy,r);g.addColorStop(0,inner);g.addColorStop(1,outer);return g;}
function back(){rect(0,0,W,H,theme.bg);var g=ctx.createRadialGradient(512,250,10,512,250,610);g.addColorStop(0,mode==='jzx'?'#172626':mode==='lfa'?'#1c2633':'#18251d');g.addColorStop(1,theme.bg);rect(0,0,W,H,g);for(var y=2;y<H;y+=5)line(0,y,W,y,'rgba(255,255,255,.012)',1);}
function shift(rpm){var thresholds=[3000,3500,4000,4500,5000,5500,6000],w=mode==='edash'?96:70,gap=12,x=(W-7*w-6*gap)/2;for(var i=0;i<7;i++){var c=i<3?(mode==='lfa'?'#c5f6df':theme.accent):i<5?'#ffcd57':'#ff5349';var on=num(rpm)&&rpm>=thresholds[i];var yy=19;var r=mode==='jzx'?4:0;
 if(mode==='jzx'){circle(x+i*(w+gap)+w/2,yy+7,7,on?c:'#283333',on?c:'#46504f',1);}else{if(on){ctx.shadowBlur=15;ctx.shadowColor=c;}polygon([[x+i*(w+gap)+6,yy],[x+i*(w+gap)+w,yy],[x+i*(w+gap)+w-6,yy+12],[x+i*(w+gap),yy+12]],on?c:'#222b32',on?c:'#42505a');ctx.shadowBlur=0;}}
}
function icon(kind,x,y,c){ctx.save();ctx.translate(x,y);ctx.strokeStyle=c;ctx.lineWidth=1.7;ctx.lineCap='round';ctx.lineJoin='round';ctx.beginPath();
 if(kind==='temp'){ctx.rect(-3,-10,6,14);ctx.moveTo(-3,4);ctx.arc(0,7,5,PI*.95,PI*2.05,true);ctx.moveTo(0,-6);ctx.lineTo(0,7);}
 else if(kind==='voltage'){ctx.rect(-12,-7,24,14);ctx.moveTo(-8,-10);ctx.lineTo(-8,-7);ctx.moveTo(8,-10);ctx.lineTo(8,-7);ctx.moveTo(-8,0);ctx.lineTo(-2,0);ctx.moveTo(3,0);ctx.lineTo(9,0);ctx.moveTo(6,-3);ctx.lineTo(6,3);}
 else if(kind==='oilPress'){ctx.moveTo(-13,-3);ctx.lineTo(-8,-3);ctx.lineTo(-5,-8);ctx.lineTo(4,-8);ctx.lineTo(8,-3);ctx.lineTo(14,-7);ctx.lineTo(10,5);ctx.lineTo(-9,5);ctx.closePath();ctx.moveTo(-2,-8);ctx.lineTo(-2,-12);ctx.lineTo(4,-12);}
 else{ctx.rect(-10,-10,13,20);ctx.rect(-7,-7,7,6);ctx.moveTo(3,5);ctx.lineTo(7,5);ctx.quadraticCurveTo(10,5,10,0);ctx.lineTo(10,-6);ctx.lineTo(7,-9);}
 ctx.stroke();ctx.restore();}
var info={temp:{name:'ТЕМП. ОЖ',unit:'°C',min:40,max:120},voltage:{name:'НАПРЯЖЕНИЕ',unit:'В',min:10,max:16},oilPress:{name:'ДАВЛЕНИЕ МАСЛА',unit:'бар',min:0,max:8},fuel:{name:'ТОПЛИВО',unit:'%',min:0,max:100}};
function metricColor(k,v){if(k==='temp'&&num(v)&&v>105)return theme.red;return theme.accent;}
function meter(k,x,y,w,h,v,style){var m=info[k],c=metricColor(k,v),p=num(v)?clamp((v-m.min)/(m.max-m.min),0,1):0;var corner=style==='edash'?12:0;
 polygon([[x+corner,y],[x+w,y],[x+w,y+h-corner],[x+w-corner,y+h],[x,y+h],[x,y+corner]],theme.panel,theme.edge);
 line(x+1,y+1,x+w-1,y+1,style==='jzx'?'#54736a':theme.edge,1);
 icon(k,x+25,y+27,theme.sub);text(m.name,x+47,y+27,12,theme.sub,'left','bold');
 text(fmt(k,v),x+18,y+(h>120?69:60),h>120?48:36,c===theme.red?c:theme.txt,'left','bold');
 text(m.unit,x+w-18,y+(h>120?73:62),16,theme.sub,'right');
 var bx=x+18,by=y+h-30,bw=w-36;var n=20,sw=(bw-(n-1)*3)/n;
 for(var j=0;j<n;j++){var cc=k==='temp'&&m.min+(m.max-m.min)*j/n>=105?theme.red:c;rect(bx+j*(sw+3),by,sw,9,j<p*n?cc:'#28343b');}
 text(String(m.min),bx,by+18,11,theme.sub);text(String(m.max),bx+bw,by+18,11,theme.sub,'right');
}
function vertical(k,x,y,w,h,v){var m=info[k],c=metricColor(k,v),p=num(v)?clamp((v-m.min)/(m.max-m.min),0,1):0;
 icon(k,x+w/2,y+5,theme.sub);text(m.name,x+w/2,y+27,12,theme.sub,'center','bold');
 text(fmt(k,v),x+w/2,y+70,45,c===theme.red?c:theme.txt,'center','bold');text(m.unit,x+w/2,y+100,15,theme.sub,'center');
 var barX=x+w/2-12,barY=y+125,barH=h-135;
 for(var i=0;i<15;i++){var yy=barY+barH-(i+1)*barH/15;var color=k==='temp'&&m.min+(m.max-m.min)*i/15>=105?theme.red:theme.accent;rect(barX,yy,24,barH/15-4,i<p*15?color:'#273341');}
 text(String(m.max),barX+34,barY+4,11,theme.sub);text(String(m.min),barX+34,barY+barH-8,11,theme.sub);
}
function bottom(v){meter('oilPress',24,503,480,116,v.oilPress,mode);meter('fuel',520,503,480,116,v.fuel,mode);}
function digitalRPM(rpm,x,y,size){text(fmt('rpm',rpm),x,y,size,num(rpm)&&rpm>6500?theme.red:theme.txt,'center','bold');text('ОБ/МИН',x,y+size*.59,14,theme.sub,'center','bold');}
function edash(v){var rpm=v.rpm,p=num(rpm)?clamp(rpm/8000,0,1):0;
 var x=43,y=95,w=938,n=40,gap=4,sw=(w-(n-1)*gap)/n;
 text('ОБОРОТЫ ДВИГАТЕЛЯ',x,65,13,theme.sub,'left','bold');text('×1000 ОБ/МИН',981,65,13,theme.sub,'right','bold');
 polygon([[x-12,y-12],[991,y-12],[991,y+114],[x-12,y+114]],'#0c1310','#344b34');
 for(var i=0;i<n;i++){var h=49+i*1.1,xx=x+i*(sw+gap),yy=y+90-h;var c=i>=30?theme.red:i>=25?'#ffc34a':theme.accent;var on=i<p*n;if(on){ctx.shadowBlur=5;ctx.shadowColor=c;}polygon([[xx,yy+8],[xx+sw,yy],[xx+sw,y+90],[xx,y+90]],on?c:i>=30?'#512626':'#273b2c');ctx.shadowBlur=0;}
 for(i=0;i<=8;i++){var lx=x+w*i/8;text(i,lx,y+110,18,i>=6?'#ff7770':theme.txt,'center','bold');}
 polygon([[306,238],[718,238],[748,268],[748,452],[718,478],[306,478],[276,452],[276,268]],'#101911','#344b34');
 line(307,239,717,239,theme.accent,2);line(307,477,717,477,'#344b34',2);
 digitalRPM(rpm,512,339,110);
 meter('temp',24,257,238,183,v.temp,mode);meter('voltage',762,257,238,183,v.voltage,mode);bottom(v);
}
/* Reference-inspired original instrument layouts. Both use optional GPS speed. */
function roundBox(x,y,w,h,r,fill,stroke){
 ctx.beginPath();ctx.moveTo(x+r,y);ctx.lineTo(x+w-r,y);ctx.quadraticCurveTo(x+w,y,x+w,y+r);ctx.lineTo(x+w,y+h-r);ctx.quadraticCurveTo(x+w,y+h,x+w-r,y+h);ctx.lineTo(x+r,y+h);ctx.quadraticCurveTo(x,y+h,x,y+h-r);ctx.lineTo(x,y+r);ctx.quadraticCurveTo(x,y,x+r,y);ctx.closePath();
 if(fill){ctx.fillStyle=fill;ctx.fill();}if(stroke){ctx.strokeStyle=stroke;ctx.lineWidth=1;ctx.stroke();}
}
function pointer(cx,cy,r,angle,col,glow,width,tail){
 var q=polar(cx,cy,r,angle),q1=polar(cx,cy,width,angle+90),q2=polar(cx,cy,width,angle-90),q3=polar(cx,cy,tail,angle+180);
 ctx.shadowColor=glow||col;ctx.shadowBlur=6;polygon([q,q1,q3,q2],col);ctx.shadowBlur=0;
}
function warmDial(cx,cy,r,value,max,major,minor,unit,isRpm){
 var a=132,b=408,p=num(value)?clamp(value/max,0,1):0,ang=a+(b-a)*p;
 circle(cx,cy,r+5,'#0a0907','#211e17',2);circle(cx,cy,r,radial(cx,cy,r,'#18160e','#080805'),'#463b24',1);
 arc(cx,cy,r-11,a,b,'#9b7950',1);
 if(isRpm){arc(cx,cy,r-12,a+(b-a)*.75,b,'#6a2921',8);}
 var n=max/minor;for(var j=0;j<=n;j++){
 var angle=a+(b-a)*j/n,m=j%(major/minor)===0,mid=j%2===0,red=isRpm&&j*minor>=6000;
 tick(cx,cy,r-(m?28:mid?21:17),r-11,angle,red?'#f06b4d':m?'#ffe6a5':'#c6af78',m?3:mid?1.8:1);
 if(m){var pt=polar(cx,cy,r-49,angle);text(isRpm?String(j*minor/1000):String(j*minor),pt[0],pt[1],isRpm?24:19,red?'#ff8b67':'#ffedb9','center','bold');}}
 text(unit,cx,cy+54,13,'#c7af78','center','bold');
 if(num(value)){pointer(cx,cy,r-28,ang,'#ffe7ab','#e5a84c',3.5,23);circle(cx,cy,12,'#201b11','#b49a56',1);circle(cx,cy,4,'#0d0c07');}
 roundBox(cx-63,cy+88,126,37,2,'#b3a268','#d9c67b');
 text(num(value)?Math.round(value):'—',cx,cy+106,25,'#272318','center','bold','Courier New, monospace');
}
function warmSmall(cx,cy,r,k,v){
 var m=info[k],a=125,b=415,p=num(v)?clamp((v-m.min)/(m.max-m.min),0,1):0;
 circle(cx,cy,r,'#0c0b07','#3a3324',1);
 for(var i=0;i<=10;i++)tick(cx,cy,r-(i%5===0?17:11),r-6,a+(b-a)*i/10,i===10&&k==='temp'?'#ff7056':'#bfa879',i%5===0?2:1);
 if(k==='temp')arc(cx,cy,r-6,a+(b-a)*.8125,b,'#f16a4e',3);
 var q=polar(cx,cy,r-27,a),qf=polar(cx,cy,r-27,b);
 text(k==='fuel'?'E':'C',q[0],q[1],13,'#f6dda0','center','bold');text(k==='fuel'?'F':'H',qf[0],qf[1],13,'#f6dda0','center','bold');
 icon(k,cx,cy-15,'#b9a16c');if(num(v)){pointer(cx,cy,r-13,a+(b-a)*p,'#ffe5a0','#d3ac60',2,9);circle(cx,cy,5,'#b49a63');}
 text(m.name,cx,cy+r+18,11,'#aa966d','center','bold');text(fmt(k,v)+' '+m.unit,cx,cy+r+40,19,k==='temp'&&num(v)&&v>105?'#ff7056':'#ffe6ab','center','bold');
}
function warmLCD(k,x,y,w,v){
 var m=info[k],p=num(v)?clamp((v-m.min)/(m.max-m.min),0,1):0;
 roundBox(x,y,w,91,5,grad(x,y,x,y+91,[[0,'#1c1a10'],[1,'#0b0b07']]),'#4f482f');
 icon(k,x+25,y+24,'#c3ab73');text(m.name,x+45,y+25,12,'#c3ab73','left','bold');
 text(fmt(k,v),x+20,y+59,34,'#f8e0a1','left','bold','Courier New, monospace');text(m.unit,x+114,y+59,14,'#bba36f');
 var bx=x+169,ww=w-190;for(var j=0;j<12;j++)rect(bx+j*ww/12,y+52,ww/12-3,12,j<p*12?'#e4c988':'#393321');
}
function jzx(v){
 rect(0,0,W,H,'#080806');
 rect(0,0,W,H,radial(512,280,610,'#18150e','#030303'));
 // Dark instrument binnacle, not a row of web cards.
 ctx.beginPath();ctx.moveTo(20,471);ctx.quadraticCurveTo(8,411,21,278);ctx.quadraticCurveTo(28,114,139,84);ctx.quadraticCurveTo(197,63,314,63);ctx.lineTo(710,63);ctx.quadraticCurveTo(873,65,944,125);ctx.quadraticCurveTo(1008,177,1008,330);ctx.lineTo(1000,470);ctx.quadraticCurveTo(990,487,970,487);ctx.lineTo(45,487);ctx.quadraticCurveTo(26,487,20,471);ctx.closePath();
 ctx.fillStyle=grad(0,63,0,487,[[0,'#221e15'],[.11,'#10100c'],[.72,'#090905'],[1,'#17140e']]);ctx.fill();ctx.lineWidth=2;ctx.strokeStyle='#373026';ctx.stroke();
 // Recessed shift indicators spaced along the upper edge.
 var thresholds=[3000,3500,4000,4500,5000,5500,6000];for(var s=0;s<7;s++){var on=num(v.rpm)&&v.rpm>=thresholds[s],color=s>=5?'#ed694a':s>=3?'#ffc061':'#d7bd77';if(on){ctx.shadowColor=color;ctx.shadowBlur=9;}circle(368+s*48,30,6,on?color:'#242016','#50432b',1);ctx.shadowBlur=0;}
 warmDial(334,280,166,v.speed,180,20,5,'км/ч',false);warmDial(690,280,166,v.rpm,8000,1000,200,'×1000 об/мин',true);
 warmSmall(91,300,62,'fuel',v.fuel);warmSmall(933,300,62,'temp',v.temp);
 // Small center divider and live-status marking, without fabricated gear selection.
 line(512,122,512,447,'#443a26',1);text('2105',512,466,13,'#ac9867','center','bold');
 warmLCD('oilPress',30,518,472,v.oilPress);warmLCD('voltage',522,518,472,v.voltage);
}
function iceMetric(k,x,y,w,v){
 var m=info[k],p=num(v)?clamp((v-m.min)/(m.max-m.min),0,1):0,c=k==='temp'&&num(v)&&v>105?'#ff5b50':'#a9eaff';
 icon(k,x+12,y+15,'#91d5f7');text(m.name,x+33,y+15,12,'#c3deeb','left','bold');
 text(fmt(k,v),x+1,y+45,31,c,'left','bold');text(m.unit,x+w-2,y+49,13,'#99bac9','right');
 var bx=x+1,bw=w-2,yy=y+68;
 rect(bx,yy,bw,7,'#142d40','#44748a');
 if(p>0){ctx.shadowColor=c;ctx.shadowBlur=8;rect(bx+1,yy+1,(bw-2)*p,5,grad(bx,yy,bx+bw,yy,[[0,'#3979ba'],[1,c]]));ctx.shadowBlur=0;}
 if(k==='temp')rect(bx+bw*.8125,yy,3,7,'#ff746d');
 for(var f=1;f<4;f++)line(bx+bw*f/4,yy-2,bx+bw*f/4,yy+9,'#94bfce',1);
 text(String(m.min),bx,yy+16,10,'#7f98a7');text(String(m.max),bx+bw,yy+16,10,'#7f98a7','right');
 line(x,y+94,x+w,y+94,'#263746',1);
}
function iceSpeed(cx,cy,r,speed){
 var a=132,b=408,p=num(speed)?clamp(speed/180,0,1):0;
 circle(cx,cy,r+6,'#090e13',grad(cx,cy-r,cx,cy+r,[[0,'#75838c'],[.35,'#232a30'],[1,'#778996']]),6);
 circle(cx,cy,r-2,radial(cx,cy,r,'#101920','#020406'),'#181f25',2);
 for(var j=0;j<=36;j++){
 var ang=a+(b-a)*j/36,m=j%4===0;tick(cx,cy,r-(m?24:15),r-7,ang,m?'#eff4f5':'#98bdcf',m?5:1.5);
 if(m){var pt=polar(cx,cy,r-39,ang);text(j*5,pt[0],pt[1],15,'#f1f7fc','center','bold');}}
 if(num(speed)){pointer(cx,cy,r-28,a+(b-a)*p,'#edfaff','#a3e4ff',3,14);circle(cx,cy,9,'#a4bfce','#334652',1);}
 text('км/ч',cx,cy+29,13,'#c6dce7','center','bold');text(fmt('speed',speed),cx,cy+59,32,'#ecf8ff','center','bold');
}
var weave=null;
function lfa(v){
 rect(0,0,W,H,'#05080b');rect(0,0,W,H,radial(555,292,633,'#16202a','#030506'));
 // Subtle woven instrument surround, drawn in canvas; no external assets.
 if(!weave&&document.createElement){var tile=document.createElement('canvas');tile.width=18;tile.height=18;var tc=tile.getContext('2d');tc.fillStyle='rgba(140,167,183,.045)';tc.fillRect(0,0,7,5);tc.fillRect(9,9,7,5);tc.fillStyle='rgba(0,0,0,.19)';tc.fillRect(9,0,7,5);tc.fillRect(0,9,7,5);weave=ctx.createPattern(tile,'repeat');}
 if(weave)rect(240,52,784,568,weave);
 var cx=518,cy=315,r=240,a=101,b=347,p=num(v.rpm)?clamp(v.rpm/8000,0,1):0,angle=a+(b-a)*p,red=a+(b-a)*.75;
 // Sculpted dark/chrome ring and fixed ice-blue illumination, with a red upper sector.
 circle(cx,cy,r+6,'#081019','#161e27',2);
 circle(cx,cy,r,radial(cx,cy,r,'#111923','#030507'),grad(cx,cy-r,cx,cy+r,[[0,'#647786'],[.19,'#263039'],[.42,'#a3b3bd'],[.64,'#262d35'],[.86,'#51616a'],[1,'#1a232a']]),13);
 arc(cx,cy,r-17,a,b,'#122734',40);
 ctx.shadowColor='#9ce6ff';ctx.shadowBlur=12;arc(cx,cy,r-21,a,red,'#d7f6ff',30);ctx.shadowBlur=0;
 arc(cx,cy,r-21,a,red,'#b1e6f4',17);arc(cx,cy,r-43,a,red,'#6589a0',9);
 ctx.shadowColor='#fc4545';ctx.shadowBlur=10;arc(cx,cy,r-21,red,b,'#ff3e42',30);ctx.shadowBlur=0;arc(cx,cy,r-43,red,b,'#a33040',9);
 // Continuing bezel, without additional fake scale values.
 arc(cx,cy,r-21,b,461,'#344e5d',17);arc(cx,cy,r-21,b,461,'#86a7b3',3);
 circle(cx,cy,r-52,null,'#2b4d65',1);
 for(var j=0;j<=80;j++){
 var d=a+(b-a)*j/80,m=j%10===0,med=j%5===0;
 tick(cx,cy,r-(m?48:med?36:31),r-7,d,j>=60?'#592126':'#234555',m?5:med?2.2:1);
 if(m){var pt=polar(cx,cy,r-78,d);ctx.shadowColor='#000';ctx.shadowBlur=4;text(j/10,pt[0],pt[1],31,'#ffdc62','center','bold');ctx.shadowBlur=0;}
 }
 // Blue illuminated needle, its inner end stays outside the central numerical readout.
 if(num(v.rpm)){var tip=polar(cx,cy,r-11,angle),p1=polar(cx,cy,95,angle-3),p2=polar(cx,cy,95,angle+3),tail=polar(cx,cy,72,angle);
 ctx.shadowColor='#2f81fc';ctx.shadowBlur=14;polygon([tip,p1,tail,p2],'#80cfff','#c8f3ff');ctx.shadowBlur=0;
 }

 ctx.shadowColor='#4eaefa';ctx.shadowBlur=9;text(fmt('rpm',v.rpm),cx,cy-13,82,v.rpm>6500?'#ff7b76':'#e6f9ff','center','bold');ctx.shadowBlur=0;
 line(cx-91,cy+43,cx+91,cy+43,grad(cx-91,cy,cx+91,cy,[[0,'#16222c'],[.5,'#91dcff'],[1,'#16222c']]),2);
 text('ОБ/МИН',cx,cy+66,15,'#b7d6e5','center','bold');
 text('×1000',cx+141,cy+147,13,'#c2a44f','center','bold');
 // Four channels, arranged as a compact, illuminated telemetry strip.
 var left=23,lw=225;line(left,100,left+lw,100,'#83c8eb',2);
 iceMetric('temp',left,115,lw,v.temp);iceMetric('oilPress',left,224,lw,v.oilPress);iceMetric('voltage',left,333,lw,v.voltage);iceMetric('fuel',left,442,lw,v.fuel);
 // Separate smaller road speed instrument.
 iceSpeed(884,398,117,v.speed);text('СКОРОСТЬ',884,545,12,'#95b8cc','center','bold');
 // Seven small shift LEDs above the instrument group.
 var thresholds=[3000,3500,4000,4500,5000,5500,6000];for(var k=0;k<7;k++){var on=num(v.rpm)&&v.rpm>=thresholds[k],col=k<3?'#b8f8ff':k<5?'#ffca65':'#ff565b';if(on){ctx.shadowColor=col;ctx.shadowBlur=10;}roundBox(354+k*48,25,32,8,2,on?col:'#1c2a34','#3c5260');ctx.shadowBlur=0;}
}

function warning(v,stale,sweeping){if(sweeping)return;var temp=num(target.temp)&&target.temp>105,rev=num(target.rpm)&&target.rpm>6500;if(stale){rect(20,40,984,42,'#341d17','#e7a14b');text('НЕТ СВЯЗИ С ESP32  •  ПОКАЗАНИЯ НЕДОСТУПНЫ',512,61,17,'#ffd191','center','bold');return;}
 if(!temp&&!rev)return;
 if(rev){var alpha=.045+.035*(1+Math.sin(now/220));rect(0,0,W,H,'rgba(255,15,10,'+alpha+')');}
 rect(0,40,W,446,'rgba(4,4,5,.82)');
 var title=temp&&rev?'КРИТИЧЕСКИЕ ПОКАЗАНИЯ':temp?'ПЕРЕГРЕВ ОЖ':'ПРЕВЫШЕНИЕ ОБОРОТОВ';
 polygon([[123,120],[901,120],[925,144],[925,405],[901,429],[123,429],[99,405],[99,144]],'#2a1014','#fb5148');ctx.strokeStyle='#ff534a';ctx.lineWidth=3;ctx.stroke();
 polygon([[512,141],[534,179],[490,179]],'#ff534a');text('!',512,168,24,'#27090b','center','bold');
 text(title,512,210,30,'#fff','center','bold');
 if(temp&&rev){text(fmt('temp',target.temp)+' °C     /     '+fmt('rpm',target.rpm)+' ОБ/МИН',512,278,44,'#ff786e','center','bold');text('ПРОВЕРЬТЕ ТЕМПЕРАТУРУ И СНИЗЬТЕ ОБОРОТЫ',512,360,15,'#f1b3ac','center','bold');}
 else{text(temp?fmt('temp',target.temp)+' °C':fmt('rpm',target.rpm),512,281,72,'#ff786e','center','bold');text(temp?'ПРОВЕРЬТЕ ТЕМПЕРАТУРУ ОЖ':'СНИЗЬТЕ ОБОРОТЫ',512,360,18,'#f1b3ac','center','bold');}
}
function frame(){requestAnimationFrame(frame);now=Date.now();if(now-lastFrame<28)return;var dt=Math.min(.12,(now-(lastFrame||now))/1000);lastFrame=now;var stale=!demo&&(!lastPacket||now-lastPacket>1800);var sweeping=demo&&sweepStart&&now-sweepStart<2100;
 var v={};keys.forEach(function(k){if(target[k]===null){current[k]=null;}else if(current[k]===null){current[k]=target[k];}else{current[k]+=(target[k]-current[k])*(1-Math.exp(-dt*12));}v[k]=stale?null:current[k];});
 if(sweeping){
  var elapsed=now-sweepStart;
  keys.forEach(function(k){
   var initial=num(sweepInitial[k])?sweepInitial[k]:sweepMin[k];
   if(elapsed<260)v[k]=mix(initial,sweepMin[k],ease(elapsed/260));
   else if(elapsed<1100)v[k]=mix(sweepMin[k],sweepMax[k],ease((elapsed-260)/840));
   else v[k]=mix(sweepMax[k],num(v[k])?v[k]:sweepMin[k],ease((elapsed-1100)/1000));
  });
 }
 lastVisual=v;
 var status=demo?'ДЕМО':stale?'НЕТ СВЯЗИ':boardDemo?'ПЛАТА / ДЕМО':'ПЛАТА';if(sweeping)status='ТЕСТ ШКАЛ';if($('sourceText').textContent!==status)$('sourceText').textContent=status;var sourceClass=stale?'lost':demo||boardDemo?'':'live';if($('source').className!==sourceClass)$('source').className=sourceClass;
 ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,W,H);if(mode==='edash'){back();shift(v.rpm);edash(v);}else if(mode==='jzx')jzx(v);else lfa(v);warning(v,stale,sweeping);
}
requestAnimationFrame(frame);
})();
</script>
</body>
</html>

)rawliteral";
