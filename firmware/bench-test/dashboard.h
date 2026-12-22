#pragma once
static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>Приборная панель</title>
<style>
  html,body{margin:0;padding:0;width:100%;height:100%;overflow:hidden;background:#000;color:#fff;font-family:Arial,Helvetica,sans-serif;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;-webkit-tap-highlight-color:transparent;}
  #stage{position:absolute;left:0;top:0;width:1024px;height:768px;overflow:hidden;background:#020303;-webkit-transform-origin:top left;transform-origin:top left;}
  .svgGauge{display:block;width:100%;height:100%;}

  #edash{position:absolute;left:0;top:0;width:1024px;height:768px;box-sizing:border-box;padding:10px 20px 10px 20px;}
  .edHead{height:64px;position:relative;}
  .shift{position:absolute;left:0;top:1px;width:100%;height:20px;display:-webkit-box;display:-webkit-flex;display:flex;-webkit-justify-content:space-between;justify-content:space-between;padding:0 2px;box-sizing:border-box;}
  .shift i{display:block;-webkit-box-flex:0;-webkit-flex:0 0 auto;flex:0 0 auto;width:19px;height:19px;border-radius:50%;background:#11191f;border:1px solid #2a3742;box-sizing:border-box;box-shadow:inset 0 0 4px #000;}
  .shift i.on.g{background:#b6ff00;border-color:#b6ff00;box-shadow:0 0 15px #99e600;}
  .shift i.on.y{background:#ffd21f;border-color:#ffd21f;box-shadow:0 0 15px #d8a900;}
  .shift i.on.r{background:#ff342c;border-color:#ff342c;box-shadow:0 0 15px #c91610;}
  .edWarnLamp{position:absolute;top:28px;font-size:10px;letter-spacing:1px;color:#66737f;white-space:nowrap;}
  .edWarnLamp.left{left:2px;}
  .edWarnLamp.right{right:2px;}
  .warnDot{display:inline-block;width:8px;height:8px;border-radius:50%;background:#26323d;margin-right:5px;vertical-align:0px;}
  .edWarnLamp.on{color:#ff5a50;}
  .edWarnLamp.on .warnDot{background:#ff3b30;box-shadow:0 0 10px #ff3b30;}

  .edMain{height:548px;position:relative;white-space:nowrap;}
  .edLeft,.edCenter,.edRight{display:inline-block;vertical-align:top;white-space:normal;box-sizing:border-box;height:548px;}
  .edLeft{width:190px;text-align:center;padding-top:80px;}
  .edCenter{width:584px;position:relative;margin-left:10px;}
  .edRight{width:190px;margin-left:10px;position:relative;}
  .panelTitle{font-size:11px;letter-spacing:2px;color:#7f909e;}
  #eTempGauge{width:190px;height:190px;margin:10px auto 0 auto;}
  .tempReadout{margin-top:4px;font-size:42px;font-weight:bold;color:#eef6fb;}
  .tempReadout .unit{font-size:14px;font-weight:normal;color:#82919e;margin-left:2px;}
  #eRpmGauge{width:540px;height:540px;margin:4px auto 0 auto;position:relative;}
  .edHero{position:absolute;left:50%;top:50%;width:360px;margin-left:-180px;margin-top:-87px;height:174px;text-align:center;}
  .edHero .value{font-size:110px;line-height:1;font-weight:bold;color:#f4fafd;letter-spacing:-4px;}
  .edHero .unit{font-size:17px;color:#82919e;margin-top:4px;letter-spacing:2px;}
  .sideCard{position:absolute;left:0;top:150px;width:190px;height:238px;box-sizing:border-box;background:#0b1117;border:1px solid #1d2a34;border-radius:14px;padding:18px 16px 0 16px;overflow:hidden;}
  .sideLabel{font-size:10px;letter-spacing:2px;color:#738391;}
  .sideValue{font-size:40px;font-weight:bold;color:#eef6fb;margin-top:6px;line-height:1.1;}
  .sideValue .sideUnit{font-size:15px;font-weight:normal;color:#7e8e9b;margin-left:4px;}
  .bar{height:8px;border-radius:4px;background:#121c24;margin-top:16px;overflow:hidden;}
  .barFill{height:8px;width:0%;border-radius:4px;background:#b6ff00;}
  .barFill.volt{background:#29c8ff;}
  .barFill.fuel{background:#ffc21b;}
  .barFill.oil{background:#ff9b2f;}
  .warnVal{color:#ff5a50 !important;}

  .edLine{height:3px;background:#e4e000;margin-top:3px;margin-bottom:3px;border-radius:2px;}
  .edBottom{height:116px;white-space:nowrap;}
  .edCell{display:inline-block;vertical-align:top;white-space:normal;box-sizing:border-box;width:487px;height:116px;margin-right:10px;padding:12px 18px 0 18px;background:#0b1117;border:1px solid #1d2a34;border-radius:14px;position:relative;overflow:hidden;}
  .edCell.last{margin-right:0;}
  .cellLabel{font-size:10px;letter-spacing:2px;color:#738391;}
  .cellValue{font-size:52px;line-height:1.05;font-weight:bold;color:#f1f8fc;margin-top:2px;}
  .cellValue .cellUnit{font-size:14px;font-weight:normal;color:#7f8e9b;margin-left:3px;}
  .edCell .bar{position:absolute;left:18px;right:18px;bottom:14px;margin-top:0;}

  #bigWarning{position:absolute;left:0;top:0;width:100%;height:100%;z-index:60;display:none;background:rgba(0,0,0,0.58);}
  #bigWarning.on{display:block;}
  .bwBox{position:absolute;left:50%;top:50%;width:940px;height:620px;margin-left:-470px;margin-top:-310px;box-sizing:border-box;background:rgba(18,0,0,0.95);border:4px solid #ff3b30;border-radius:26px;padding:20px 50px;text-align:center;box-shadow:0 0 90px rgba(255,0,0,0.75);display:-webkit-box;display:-webkit-flex;display:flex;-webkit-flex-direction:column;flex-direction:column;-webkit-justify-content:center;justify-content:center;-webkit-align-items:center;align-items:center;}
  .bwIcon{width:92px;height:92px;line-height:86px;margin:0 auto;border-radius:50%;background:#ff3b30;color:#fff;font-size:72px;font-weight:bold;box-shadow:0 0 42px rgba(255,0,0,0.85);}
  .bwTitle{font-size:44px;font-weight:bold;letter-spacing:3px;color:#fff;margin-top:10px;}
  .bwRows{margin-top:18px;}
  .bwRow{font-size:24px;color:#ffd0c8;margin:10px 0;letter-spacing:1px;}
  .bwRow span{color:#ffb0a8;}
  .bwRow b{color:#fff;font-size:42px;margin-left:18px;}
  .bwNote{font-size:18px;color:#ff8a80;margin-top:18px;letter-spacing:1px;}
  #redFlash{position:absolute;left:0;top:0;width:100%;height:100%;background:#ff0000;opacity:0;pointer-events:none;z-index:80;}
  #redFlash.on{-webkit-animation:redPulse 0.55s infinite;animation:redPulse 0.55s infinite;}
  @-webkit-keyframes redPulse{0%,100%{opacity:0;}50%{opacity:0.20;}}
  @keyframes redPulse{0%,100%{opacity:0;}50%{opacity:0.20;}}

  #portrait{display:none;position:fixed;left:0;top:0;right:0;bottom:0;z-index:100;background:#000;color:#c9d5df;text-align:center;padding-top:42%;font-size:22px;letter-spacing:1px;}
  @media (orientation:portrait){#portrait{display:block;}}
</style>
</head>
<body>
<div id="stage">
  <div id="edash">
    <div class="edHead">
      <div class="shift" id="shiftLeds"><i></i><i></i><i></i><i></i><i></i><i></i><i></i></div>
      <div class="edWarnLamp left" id="warnTempLamp"><span class="warnDot"></span>ТЕМП</div>
      <div class="edWarnLamp right" id="warnRpmLamp"><span class="warnDot"></span>ОБОРОТЫ</div>
    </div>

    <div class="edMain">
      <div class="edLeft">
        <div class="panelTitle">ТЕМП. ОЖ</div>
        <div id="eTempGauge"></div>
        <div class="tempReadout"><span id="eTempVal">--</span><span class="unit">°C</span></div>
      </div>

      <div class="edCenter">
        <div id="eRpmGauge"></div>
        <div class="edHero">
          <div class="value" id="eRpmVal">----</div>
          <div class="unit">ОБ/МИН</div>
        </div>
      </div>

      <div class="edRight">
        <div class="sideCard">
          <div class="sideLabel">НАПРЯЖЕНИЕ</div>
          <div class="sideValue"><span id="eVoltVal">--</span><span class="sideUnit">В</span></div>
          <div class="bar"><div class="barFill volt" id="eVoltBar"></div></div>
        </div>
      </div>
    </div>

    <div class="edLine"></div>

    <div class="edBottom">
      <div class="edCell">
        <div class="cellLabel">ДАВЛ. МАСЛА</div>
        <div class="cellValue"><span id="eOilPressVal">--</span><span class="cellUnit">бар</span></div>
        <div class="bar"><div class="barFill oil" id="eOilBar"></div></div>
      </div>
      <div class="edCell last">
        <div class="cellLabel">ТОПЛИВО</div>
        <div class="cellValue"><span id="eFuelVal">--</span><span class="cellUnit">%</span></div>
        <div class="bar"><div class="barFill fuel" id="eFuelBar"></div></div>
      </div>
    </div>
  </div>
  <div id="bigWarning">
    <div class="bwBox">
      <div class="bwIcon">!</div>
      <div class="bwTitle" id="bwTitle">ВНИМАНИЕ</div>
      <div class="bwRows">
        <div class="bwRow" id="bwTempRow"><span>ТЕМПЕРАТУРА ОЖ</span> <b id="bwTempVal">--</b></div>
        <div class="bwRow" id="bwRpmRow"><span>ОБОРОТЫ</span> <b id="bwRpmVal">--</b></div>
      </div>
      <div class="bwNote" id="bwNote"></div>
    </div>
  </div>
  <div id="redFlash"></div>
</div>
<div id="portrait">Поверните iPad горизонтально</div>
<script>
(function(){
  'use strict';
  var stage=document.getElementById('stage');
  function fitStage(){
    var w=window.innerWidth||1024,h=window.innerHeight||768,s=Math.min(w/1024,h/768);
    stage.style.webkitTransform='scale('+s+')'; stage.style.transform='scale('+s+')';
    stage.style.left=Math.round((w-1024*s)/2)+'px'; stage.style.top=Math.round((h-768*s)/2)+'px';
  }
  fitStage();
  window.addEventListener('resize',fitStage);
  window.addEventListener('orientationchange',function(){setTimeout(fitStage,120);});

  var NS='http://www.w3.org/2000/svg',gaugeId=0;
  function svgEl(n,a){var e=document.createElementNS(NS,n);if(a){for(var k in a){if(a.hasOwnProperty(k)){e.setAttribute(k,a[k]);}}}return e;}
  function polar(cx,cy,r,deg){var rad=deg*Math.PI/180;return[cx+r*Math.cos(rad),cy+r*Math.sin(rad)];}
  function arcPath(cx,cy,r,start,end){
    if(end<=start+0.01){return '';}
    var p1=polar(cx,cy,r,start),p2=polar(cx,cy,r,end),large=(end-start)>180?1:0;
    return 'M '+p1[0].toFixed(2)+' '+p1[1].toFixed(2)+' A '+r+' '+r+' 0 '+large+' 1 '+p2[0].toFixed(2)+' '+p2[1].toFixed(2);
  }
  function createGauge(container,opts){
    var min=opts.min,max=opts.max,start=opts.start,end=opts.end;
    var major=opts.major,minor=opts.minor;
    var arcR=opts.arcR||132,arcW=opts.arcW||18,tickOuter=opts.tickOuter||124,tickInner=opts.tickInner||112;
    var labelR=opts.labelR||94,needleR=opts.needleR||112,innerR=opts.innerR||78;
    var active=!!opts.activeArc,needle=!!opts.needle;
    var labelFormat=opts.labelFormat||function(v){return String(Math.round(v));};
    var id='g'+(++gaugeId);
    function valueToAngle(v){return start+(v-min)/(max-min)*(end-start);}
    var svg=svgEl('svg',{viewBox:'0 0 320 320','class':'svgGauge'});
    var defs=svgEl('defs'),grad=svgEl('radialGradient',{id:id,cx:'50%',cy:'45%',r:'62%'});
    grad.appendChild(svgEl('stop',{offset:'0%','stop-color':opts.face1||'#0d141a'}));
    grad.appendChild(svgEl('stop',{offset:'100%','stop-color':opts.face2||'#050708'}));
    defs.appendChild(grad);svg.appendChild(defs);
    svg.appendChild(svgEl('circle',{cx:160,cy:160,r:152,fill:'url(#'+id+')'}));
    svg.appendChild(svgEl('circle',{cx:160,cy:160,r:151,fill:'none',stroke:opts.ringColor||'#26333e','stroke-width':2}));
    svg.appendChild(svgEl('circle',{cx:160,cy:160,r:137,fill:'none',stroke:opts.ringColor||'#1b2630','stroke-width':1}));
    if(active){
      svg.appendChild(svgEl('path',{d:arcPath(160,160,arcR,start,end),fill:'none',stroke:opts.trackColor||'#1a232b','stroke-width':arcW,'stroke-linecap':'butt'}));
      if(opts.redZone){
        svg.appendChild(svgEl('path',{d:arcPath(160,160,arcR,valueToAngle(opts.redZone[0]),valueToAngle(opts.redZone[1])),fill:'none',stroke:opts.redZoneColor||'#ff3b30','stroke-width':arcW,'stroke-linecap':'butt',opacity:0.95}));
      }
    }
    if(opts.zones&&opts.zones.length){
      for(var zi=0;zi<opts.zones.length;zi++){
        var z=opts.zones[zi];
        svg.appendChild(svgEl('path',{d:arcPath(160,160,opts.zoneR||arcR,valueToAngle(z.from),valueToAngle(z.to)),fill:'none',stroke:z.color,'stroke-width':opts.zoneW||5,'stroke-linecap':'butt',opacity:z.opacity||0.85}));
      }
    }
    var steps=Math.round((max-min)/minor),majorEvery=Math.round(major/minor);
    for(var i=0;i<=steps;i++){
      var val=min+i*minor,a=valueToAngle(val),isMajor=(i%majorEvery===0);
      var pOut=polar(160,160,tickOuter,a),pIn=polar(160,160,isMajor?tickInner:tickInner+5,a);
      svg.appendChild(svgEl('line',{x1:pIn[0].toFixed(2),y1:pIn[1].toFixed(2),x2:pOut[0].toFixed(2),y2:pOut[1].toFixed(2),stroke:isMajor?(opts.majorTickColor||'#d9e4ec'):(opts.tickColor||'#8796a3'),'stroke-width':isMajor?2.5:1.2,'stroke-linecap':'round',opacity:isMajor?0.95:0.55}));
      if(isMajor&&opts.showLabels!==false){
        var pt=polar(160,160,labelR,a);
        var t=svgEl('text',{x:pt[0].toFixed(2),y:pt[1].toFixed(2),fill:opts.labelColor||'#c7d3dd','font-size':opts.labelSize||16,'font-family':'Arial,Helvetica,sans-serif','font-weight':'bold','text-anchor':'middle','dominant-baseline':'middle'});
        t.textContent=labelFormat(val);svg.appendChild(t);
      }
    }
    if(innerR>0){svg.appendChild(svgEl('circle',{cx:160,cy:160,r:innerR,fill:opts.innerFill||'#050708',opacity:opts.innerOpacity||0.92}));}
    var activePath=null;
    if(active){activePath=svgEl('path',{d:'',fill:'none',stroke:opts.activeColor||'#b6ff00','stroke-width':arcW,'stroke-linecap':'butt'});svg.appendChild(activePath);}
    var needleGroup=null;
    if(needle){
      needleGroup=svgEl('g');
      needleGroup.appendChild(svgEl('line',{x1:160,y1:160,x2:160,y2:160-needleR,stroke:opts.needleColor||'#ff6a00','stroke-width':opts.needleWidth||6,'stroke-linecap':'round'}));
      needleGroup.appendChild(svgEl('circle',{cx:160,cy:160,r:9,fill:opts.capColor||opts.needleColor||'#ff6a00'}));
      needleGroup.appendChild(svgEl('circle',{cx:160,cy:160,r:4,fill:'#0a0a0a'}));
      svg.appendChild(needleGroup);
    }
    container.appendChild(svg);
    return{
      set:function(v){
        if(v===null||v===undefined||isNaN(v)){v=min;} if(v<min){v=min;} if(v>max){v=max;}
        var a=valueToAngle(v);
        if(activePath){activePath.setAttribute('d',arcPath(160,160,arcR,start,a));}
        if(needleGroup){needleGroup.setAttribute('transform','rotate('+(a-270).toFixed(2)+' 160 160)');}
      }
    };
  }

  var eRpmGauge=createGauge(document.getElementById('eRpmGauge'),{
    min:0,max:8000,major:1000,minor:100,start:135,end:405,arcR:132,arcW:20,
    tickOuter:124,tickInner:112,labelR:94,innerR:78,activeArc:true,needle:false,
    labelFormat:function(v){return String(Math.round(v/1000));},redZone:[6000,8000],redZoneColor:'#ff3b30',
    activeColor:'#b6ff00',trackColor:'#1a232b',face1:'#0d151b',face2:'#040607',ringColor:'#26333e',
    labelColor:'#c5d2dd',labelSize:18
  });
  var eTempGauge=createGauge(document.getElementById('eTempGauge'),{
    min:40,max:120,major:20,minor:5,start:135,end:405,arcR:132,arcW:10,tickOuter:124,tickInner:112,labelR:94,
    innerR:0,activeArc:false,needle:true,labelFormat:function(v){return String(Math.round(v));},
    zones:[{from:40,to:60,color:'#3a8dff',opacity:0.35},{from:60,to:105,color:'#3ddc97',opacity:0.35},{from:105,to:120,color:'#ff3b30',opacity:0.55}],
    zoneR:126,zoneW:4,needleColor:'#ffb020',face1:'#0c141a',face2:'#050708',labelColor:'#b9c7d2',labelSize:15
  });

  var state={rpm:{target:0,cur:0},temp:{target:0,cur:0},oilPress:{target:0,cur:0},voltage:{target:0,cur:0},fuel:{target:0,cur:0},online:false,initialized:false};
  function isNum(v){return typeof v==='number'&&isFinite(v);}
  function setNum(k,v){var s=state[k];if(isNum(v)){s.target=v;if(s.cur===null){s.cur=v;}}else{s.target=null;}}
  function parseData(d){
    if(!d){return;}
    var first=!state.initialized;
    setNum('rpm',d.rpm);setNum('temp',d.temp);setNum('oilPress',d.oilPress);setNum('voltage',d.voltage);setNum('fuel',d.fuel);
    if(first){
      var ks=['rpm','temp','oilPress','voltage','fuel'];
      for(var i=0;i<ks.length;i++){if(state[ks[i]].target!==null){state[ks[i]].cur=state[ks[i]].target;}}
      state.initialized=true;
    }
    state.online=true;
  }
  var demoStart=new Date().getTime();
  function demoData(){
    var t=(new Date().getTime()-demoStart)/1000;
    return{rpm:4500+3000*Math.sin(t*0.8),temp:90+20*Math.sin(t*0.11),oilPress:3.2+1.1*Math.sin(t*0.17+2.0),voltage:14.1+0.35*Math.sin(t*0.09+0.5),fuel:40+22*Math.sin(t*0.05),speed:null,oilTemp:null,demo:true};
  }
  var xhr=null,demoSource=(location.protocol==='file:'||location.search.indexOf('demo=1')>=0);
  function requestData(){
    if(demoSource){parseData(demoData());return;}
    if(xhr&&xhr.readyState!==4){return;}
    xhr=new XMLHttpRequest();xhr.open('GET','/data',true);xhr.timeout=1500;
    xhr.onreadystatechange=function(){
      if(xhr.readyState!==4){return;}
      if(xhr.status===200){try{parseData(JSON.parse(xhr.responseText));}catch(e){state.online=false;}}
      else{state.online=false;}
    };
    xhr.ontimeout=function(){state.online=false;};
    xhr.send(null);
  }
  requestData();setInterval(requestData,300);

  function fmtInt(v){return Math.round(v).toString();}
  function fmt1(v){return (Math.round(v*10)/10).toFixed(1);}
  function safeNum(s,f){return (s.cur===null||s.cur===undefined||isNaN(s.cur))?f:s.cur;}
  function setText(id,text){var el=document.getElementById(id);if(el){el.innerHTML=text;}}
  function setClass(id,cls){var el=document.getElementById(id);if(el){el.className=cls;}}

  function updateTexts(){
    var rpm=safeNum(state.rpm,0),temp=safeNum(state.temp,0),oil=safeNum(state.oilPress,0),volt=safeNum(state.voltage,0),fuel=safeNum(state.fuel,0);
    var hasTemp=state.temp.target!==null,hasOil=state.oilPress.target!==null,hasVolt=state.voltage.target!==null,hasFuel=state.fuel.target!==null;
    setText('eRpmVal',fmtInt(rpm));setText('eTempVal',hasTemp?fmtInt(temp):'--');
    setText('eOilPressVal',hasOil?fmt1(oil):'--');setText('eVoltVal',hasVolt?fmt1(volt):'--');setText('eFuelVal',hasFuel?fmtInt(fuel):'--');

    var tempWarn=hasTemp&&temp>105,rpmWarn=rpm>6500;
    var rpmEl=document.getElementById('eRpmVal');if(rpmEl){rpmEl.className=rpmWarn?'value warnVal':'value';}
    var tempEl=document.getElementById('eTempVal');if(tempEl){tempEl.className=tempWarn?'warnVal':'';}
    setClass('warnTempLamp',(tempWarn?'edWarnLamp left on':'edWarnLamp left'));
    setClass('warnRpmLamp',(rpmWarn?'edWarnLamp right on':'edWarnLamp right'));
    setClass('redFlash',rpmWarn?'on':'');
    var big=document.getElementById('bigWarning');
    var anyWarn=tempWarn||rpmWarn;
    if(big){big.className=anyWarn?'on':'';}
    if(anyWarn){
      var bwt=document.getElementById('bwTitle'), bwtRow=document.getElementById('bwTempRow'), bwrRow=document.getElementById('bwRpmRow');
      var bwvT=document.getElementById('bwTempVal'), bwvR=document.getElementById('bwRpmVal'), bwn=document.getElementById('bwNote');
      if(bwt){bwt.innerHTML=(tempWarn&&rpmWarn)?'ВНИМАНИЕ':(tempWarn?'ПЕРЕГРЕВ ОЖ':'ПРЕВЫШЕНИЕ ОБОРОТОВ');}
      if(bwtRow){bwtRow.style.display=tempWarn?'block':'none';}
      if(bwrRow){bwrRow.style.display=rpmWarn?'block':'none';}
      if(bwvT){bwvT.innerHTML=hasTemp?fmtInt(temp)+' °C':'--';}
      if(bwvR){bwvR.innerHTML=fmtInt(rpm)+' об/мин';}
      if(bwn){
        if(tempWarn&&rpmWarn){bwn.innerHTML='ПРОВЕРЬТЕ ТЕМПЕРАТУРУ ОЖ И СНИЗЬТЕ ОБОРОТЫ';}
        else if(tempWarn){bwn.innerHTML='ПРОВЕРЬТЕ ТЕМПЕРАТУРУ ОЖ';}
        else {bwn.innerHTML='СНИЗЬТЕ ОБОРОТЫ';}
      }
    }

    var voltPct=hasVolt?(volt-10)/6:0;if(voltPct<0)voltPct=0;if(voltPct>1)voltPct=1;
    var fuelPct=hasFuel?fuel/100:0;if(fuelPct<0)fuelPct=0;if(fuelPct>1)fuelPct=1;
    var oilPct=hasOil?oil/8:0;if(oilPct<0)oilPct=0;if(oilPct>1)oilPct=1;
    var ev=document.getElementById('eVoltBar'),ef=document.getElementById('eFuelBar'),eo=document.getElementById('eOilBar');
    if(ev){ev.style.width=(voltPct*100).toFixed(1)+'%';}if(ef){ef.style.width=(fuelPct*100).toFixed(1)+'%';}if(eo){eo.style.width=(oilPct*100).toFixed(1)+'%';}

    var leds=document.getElementById('shiftLeds').getElementsByTagName('i');
    var th=[3000,3500,4000,4500,5000,5500,6000];
    for(var li=0;li<leds.length;li++){
      var on=rpm>=th[li],cls=li<3?'g':(li<5?'y':'r');
      leds[li].className=on?('on '+cls):'';
    }
  }

  var lastText=0;
  function frame(){
    var keys=['rpm','temp','oilPress','voltage','fuel'];
    for(var i=0;i<keys.length;i++){
      var k=keys[i],s=state[k];
      if(s.target===null||s.target===undefined){continue;}
      if(s.cur===null||s.cur===undefined){s.cur=s.target;continue;}
      s.cur+=(s.target-s.cur)*0.18;
      if(Math.abs(s.target-s.cur)<0.01){s.cur=s.target;}
    }
    var rpm=safeNum(state.rpm,0),temp=safeNum(state.temp,0),oil=safeNum(state.oilPress,0),volt=safeNum(state.voltage,0),fuel=safeNum(state.fuel,0);
    eRpmGauge.set(rpm);eTempGauge.set(temp);
    var now=new Date().getTime();
    if(now-lastText>130){lastText=now;updateTexts();}
    requestAnimationFrame(frame);
  }
  updateTexts();requestAnimationFrame(frame);
})();
</script>
</body>
</html>

)rawliteral";
