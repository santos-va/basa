"use strict";
const $ = id => document.getElementById(id);
const zones = {arch:"Арка",yard:"Двір",tables:"Столики",dance:"Танцпол",sub:"Сабвуфер"};
const player = new Audio();
const db = n => 10**(n/20);
const clamp = x => Math.max(0, Math.min(1,x));
const clock = t => Math.floor(t/60)+":"+String(Math.floor(t%60)).padStart(2,"0");
let mixer, clips, crowdBus, fxBus, tracks, song, data, ctx, pre, low, air, room, master, echo, current=0, frame;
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
  crowdBus=ctx.createGain(); crowdBus.connect(master);
  fxBus=ctx.createGain(); fxBus.connect(master);
  player.volume=1;
  ctx.createMediaElementSource(player).connect(pre).connect(low).connect(air).connect(master);
  room=ctx.createGain(); echo=ctx.createConvolver();
  air.connect(echo).connect(room).connect(master);
  master.connect(limit).connect(ctx.destination);
  settings();
}
function settings(){
  $("db").textContent=$("sub").value+" дБ";
  for(const id of ["music","walla","foley"]){
    $(id+"Out").textContent=Number($(id).value)===-36?"вимк.":$(id).value+" дБ";
  }
  if(!ctx)return;
  const scale=id=>Number($(id).value)===-36?0:db(Number($(id).value));
  crowdBus.gain.setTargetAtTime(scale("walla"),ctx.currentTime,.018);
  fxBus.gain.setTargetAtTime(scale("foley"),ctx.currentTime,.018);
  const [cut,wet,seconds,loss]={dry:[21000,0,.1,0],yard:[16500,.14,.53,-1],
    room:[15500,.32,1.3,-1],door:[720,.22,.85,-8]}[$("space").value];
  pre.gain.setTargetAtTime(db(song.gain_db+loss)*scale("music"),ctx.currentTime,.018);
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
const voices=new Set();
let fxGeneration=0, crowdVoice, bedRequest=0, lastTake="";
async function loadClip(clip){
  if(!ctx)graph();
  await ctx.resume();
  const response=await fetch(window.bundled?.[clip.file]??clip.file);
  if(!response.ok)throw Error(clip.id);
  const buffer=await ctx.decodeAudioData(await response.arrayBuffer());
  const source=ctx.createBufferSource();
  source.buffer=buffer;
  return source;
}
function stopBed(){
  if(!crowdVoice)return;
  const {source,gain}=crowdVoice;
  const now=ctx.currentTime;
  gain.gain.cancelScheduledValues(now);
  gain.gain.setValueAtTime(gain.gain.value,now);
  gain.gain.linearRampToValueAtTime(0,now+mixer.crowd_crossfade_s);
  source.stop(now+mixer.crowd_crossfade_s);
  crowdVoice=null;
}
async function setBed(){
  const req=++bedRequest;
  const clip=clips.find(c=>c.id===$("bed").value);
  if(!clip){stopBed();$("feedback").textContent="Фон вимкнено";return;}
  const source=await loadClip(clip);
  if(req!==bedRequest)return;
  stopBed();
  const gain=ctx.createGain();
  source.loop=true;
  source.connect(gain).connect(crowdBus);
  gain.gain.setValueAtTime(0,ctx.currentTime);
  gain.gain.linearRampToValueAtTime(1,ctx.currentTime+mixer.crowd_crossfade_s);
  source.onended=()=>{source.disconnect();gain.disconnect();};
  source.start();
  crowdVoice={source,gain};
  $("feedback").textContent="Фон · "+clip.title;
}
function takes(){
  const items=clips.filter(c=>c.group===$("event").value);
  $("take").replaceChildren(new Option("Випадково · "+items.length,""));
  for(const c of items)$("take").add(new Option(c.title,c.id));
}
async function strike(){
  const generation=fxGeneration;
  let items=clips.filter(c=>c.group===$("event").value);
  if(items.length>1)items=items.filter(c=>c.id!==lastTake);
  const clip=clips.find(c=>c.id===$("take").value)||items[Math.floor(Math.random()*items.length)];
  lastTake=clip.id;
  const source=await loadClip(clip);
  if(generation!==fxGeneration)return;
  while(voices.size>=mixer.max_effect_voices){
    const first=voices.values().next().value;
    voices.delete(first);first.stop();
  }
  voices.add(source);
  source.connect(fxBus);
  source.onended=()=>{voices.delete(source);source.disconnect();};
  source.start();
  $("feedback").textContent=clip.title+" · "+clip.id;
}
function warn(){ $("feedback").textContent="Не вдалося завантажити звук. Перевір наявність WAV."; }
$("silence").onclick=()=>{
  player.pause();
  ++fxGeneration;
  for(const source of voices)source.stop();
  voices.clear();
  $("bed").value="";
  setBed().catch(warn);
  $("feedback").textContent="Усі звуки зупинено";
};
$("event").onchange=takes;
$("bed").onchange=()=>setBed().catch(warn);
$("strike").onclick=()=>strike().catch(warn);
for(const id of ["music","walla","foley"])$(id).oninput=settings;
Promise.all([get("catalog.json"),get("mix.json"),get("sfx/manifest.json")]).then(([items,profile,sounds])=>{
  mixer=profile; clips=sounds;
  $("music").value=mixer.music_db;
  $("walla").value=mixer.crowd_db;
  $("foley").value=mixer.effects_db;
  for(const c of clips.filter(c=>c.loop))$("bed").add(new Option(c.title,c.id));
  for(const [id,title] of Object.entries(mixer.events))$("event").add(new Option(title,id));
  takes();settings();
  tracks=items;
  for(const [k,v] of Object.entries(zones))$("zone").add(new Option(v,k));
  for(const m of [...new Set(items.flatMap(t=>t.moods))].sort((a,b)=>a.localeCompare(b,"uk")))
    $("mood").add(new Option(m,m));
  filter();
}).catch(()=>{$("title").textContent="Запусти локальний сервер або відкрий автономний плеєр.";});
