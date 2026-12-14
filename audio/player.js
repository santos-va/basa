"use strict";
const $ = id => document.getElementById(id);
const zones = {arch:"Арка",yard:"Двір",tables:"Столики",dance:"Танцпол",sub:"Сабвуфер"};
const player = new Audio();
const db = n => 10**(n/20);
const clamp = x => Math.max(0, Math.min(1,x));
const clock = t => Math.floor(t/60)+":"+String(Math.floor(t%60)).padStart(2,"0");
let tracks, song, data, ctx, pre, low, air, room, master, echo, current=0, frame;
async function get(path) {
  if (window.bundled) return window.bundled[path];
  const r = await fetch(path);
  if (!r.ok) throw Error(path);
  return r.json();
}
function graph(){
  ctx = new AudioContext();
  pre=ctx.createGain(); low=ctx.createBiquadFilter(); low.type="lowshelf"; low.frequency.value=85;
  air=ctx.createBiquadFilter(); air.type="lowpass"; air.Q.value=-3;
  master=ctx.createGain(); master.gain.value=.46;
  const limit=ctx.createDynamicsCompressor();
  limit.threshold.value=-5; limit.knee.value=3; limit.ratio.value=16; limit.attack.value=.003;
  player.volume=1;
  ctx.createMediaElementSource(player).connect(pre).connect(low).connect(air).connect(master);
  room=ctx.createGain(); echo=ctx.createConvolver();
  air.connect(echo).connect(room).connect(master);
  master.connect(limit).connect(ctx.destination);
  settings();
}
function settings(){
  $("db").textContent=$("sub").value+" дБ";
  if(!ctx)return;
  const [cut,wet,seconds,loss]={dry:[21000,0,.1,0],yard:[16500,.14,.53,-1],
    room:[15500,.32,1.3,-1],door:[720,.22,.85,-8]}[$("space").value];
  pre.gain.setTargetAtTime(db(song.gain_db+loss),ctx.currentTime,.018);
  air.frequency.setTargetAtTime(cut,ctx.currentTime,.018);
  low.gain.setTargetAtTime(Number($("sub").value),ctx.currentTime,.018);
  room.gain.setTargetAtTime(wet,ctx.currentTime,.018);
  if(echo.durationPreset!==seconds){
    const ir=ctx.createBuffer(2,Math.ceil(ctx.sampleRate*seconds),ctx.sampleRate);
    let seed=73;
    for(let c=0;c<2;c++){
      const channel=ir.getChannelData(c);
      for(let i=Math.round(.018*ctx.sampleRate);i<channel.length;i++){
        seed=(Math.imul(1664525,seed)+1013904223)>>>0;
        channel[i]=(seed/2147483648-1)*Math.exp(-6*i/channel.length);
      }
    }
    echo.buffer=ir; echo.durationPreset=seconds;
  }
}
function draw(){
  if(!data)return;
  const t=player.currentTime, c=$("wave"), g=c.getContext("2d");
  g.clearRect(0,0,c.width,c.height);
  for(const [values,color] of [[data.full_dbfs_x10,"#738787"],[data.bass_30_85_dbfs_x10,"#ff986e"]]){
    g.fillStyle=color;
    for(let x=0;x<c.width;x+=5){
      const a=values[Math.floor(values.length*x/c.width)];
      const h=84*clamp((a+500)/500);
      g.fillRect(x,90-h,3,2*h);
    }
  }
  g.fillStyle="#d7ff70"; g.fillRect(t/song.duration_s*c.width,0,4,c.height);
  $("pos").value=t;
  $("time").textContent=clock(t)+" / "+clock(song.cue_out_s);
  const phase=(t-song.pulse_offset_ms/1000)*song.motion_bpm/60;
  const i=Math.floor(t*1000/data.control_interval_ms);
  const bass=(data.bass_30_85_dbfs_x10[i]??-1200)/10;
  const level=bass+song.gain_db+Number($("sub").value);
  const vibration=player.paused ? 0 : clamp((level+22)/16);
  $("meter").style.width=(100*vibration)+"%";
  $("balance").textContent=vibration>.72?"Тримай рівновагу":vibration>.42?"Предмети ковзають":"Стійко";
  $("pulse").style.opacity=player.paused||phase<0 ? .25 : Math.max(.25,1-(phase%1)*3);
  if(t>=song.cue_out_s && !player.paused){player.pause();player.currentTime=0;}
  if(!player.paused)frame=requestAnimationFrame(draw);
}
function refresh(){
  cancelAnimationFrame(frame); draw();
}
async function start(at){
  if(!data)return;
  if(!ctx)graph();
  if(at!==undefined)player.currentTime=at;
  await ctx.resume();
  await player.play();
}
let objectURL;
async function select(item){
  const token=++current;
  for(const id of ["play","demo","peak"])$(id).disabled=true;
  player.pause(); data=null;
  song=item;
  $("artist").textContent=item.artist+" / "+item.genre+" / "+zones[item.zone];
  $("title").textContent="+"+item.id+"  "+item.title;
  $("tags").textContent=item.moods.map(m=>"⁕ "+m).join("   ");
  $("bpm").textContent=item.bpm+" BPM · рух "+item.motion_bpm;
  $("listen").textContent=item.listen;
  $("motion").textContent=item.use+" "+item.motion;
  $("stats").textContent=item.lufs_i+" LUFS · "+item.true_peak_dbtp+" dBTP · бас "+item.bass_rms_dbfs+" dBFS";
  $("pos").max=item.cue_out_s;
  document.querySelectorAll("nav button").forEach(b=>b.setAttribute("aria-pressed",b.dataset.id===item.id));
  const [result,response]=await Promise.all([get(item.analysis),fetch(window.bundled?.[item.file]??item.file)]);
  if(!response.ok)throw Error(item.file);
  const blob=await response.blob();
  if(token!==current)return;
  if(objectURL)URL.revokeObjectURL(objectURL);
  objectURL=URL.createObjectURL(blob);
  player.src=objectURL;
  data=result;
  settings(); refresh();
  for(const id of ["play","demo","peak"])$(id).disabled=false;
}
function filter(){
  const items=tracks.filter(t=>(!$("zone").value||t.zone===$("zone").value)&&
    (!$("mood").value||t.moods.includes($("mood").value)));
  $("list").replaceChildren();
  if(!items.length){
    player.pause(); $("list").textContent="Немає збігів. Зміни один з фільтрів.";
    document.querySelector("section").hidden=true;
    return;
  }
  document.querySelector("section").hidden=false;
  for(const item of items){
    const b=document.createElement("button");
    b.dataset.id=item.id;
    b.innerHTML="<i>+"+item.id+"</i><span>"+item.title+"</span><i>"+item.bpm+"</i>";
    b.onclick=()=>select(item);
    $("list").append(b);
  }
  select(items.find(t=>t.id===song?.id)||items.find(t=>t.id==="381")||items[0]);
}
$("play").onclick=()=>player.paused?start():player.pause();
$("demo").onclick=()=>start(song.preview_s);
$("peak").onclick=()=>start(song.bass_peak_window_s);
$("pos").oninput=()=>{player.currentTime=Number($("pos").value);refresh();};
$("wave").onclick=e=>{player.currentTime=Math.min(song.cue_out_s,song.duration_s*e.offsetX/e.target.clientWidth);refresh();};
$("space").onchange=settings;
$("sub").oninput=settings;
$("mood").onchange=$("zone").onchange=filter;
player.onplay=()=>{$("play").textContent="Пауза";refresh();};
player.onpause=()=>{$("play").textContent="Слухати";refresh();};
player.onerror=()=>{$("stats").textContent="Не вдалося завантажити MP3";};
get("catalog.json").then(items=>{
  tracks=items;
  for(const [k,v] of Object.entries(zones))$("zone").add(new Option(v,k));
  for(const m of [...new Set(items.flatMap(t=>t.moods))].sort((a,b)=>a.localeCompare(b,"uk")))
    $("mood").add(new Option(m,m));
  filter();
}).catch(()=>{$("title").textContent="Запусти локальний сервер або відкрий автономний плеєр.";});
