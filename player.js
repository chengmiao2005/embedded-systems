'use strict';
const $ = id => document.getElementById(id);
const media = $('film'), query = new URLSearchParams(location.search);
const clip = recordings.find(v => v.id === query.get('clip')) || recordings[0];
const full = clip === recordings[0];
let zh = query.get('lang') === 'zh', active = -1;
const select = (en,cn) => zh ? cn : en;
const write = (id,en,cn) => $(id).textContent = select(en,cn);
const number = n => String(n).padStart(2,'0');
const clock = seconds => number(Math.floor(seconds/60))+':'+number(Math.floor(seconds%60));
const translations = {'Firmware replay':'固件回放','Host test':'主机测试','Bench recording':'实机录像','Bench photographs':'装牌照片','Prototype':'样机概览','Original video':'原版录像'};
const jump = Number(query.get('t'));
function showChapter(force=false){
  const at = media.currentTime || 0;
  let pos=0;
  clip.chapters.forEach((a,n) => { if(a.time<=at+0.03) pos=n; });
  if(!force && active===pos)return;
  active=pos;
  const current=clip.chapters[pos], container=$('chapters');
  [...container.children].forEach((b,n)=>b.setAttribute('aria-current',String(n===pos)));
  const btn=container.children[pos];
  if(btn && (btn.offsetTop < container.scrollTop || btn.offsetTop+btn.offsetHeight>container.scrollTop+container.clientHeight)){
    container.scrollTop=Math.max(0,btn.offsetTop-container.clientHeight/3);
  }
  $('nowTime').textContent=clock(current.time);
  write('nowName',current.en,current.cn);
  write('source',current.source,translations[current.source]);
  write('context',current.caption,current.zh);
}
function play(){
 const promise=media.play();
 if(promise)promise.catch(e=>{
  if(e.name==='NotAllowedError')$('start').hidden=false;
 });
}
function goto(t) {
 const seek=()=>{media.currentTime=t;play();showChapter(true)};
 if(media.readyState>=1)seek();
 else{media.addEventListener('loadedmetadata',seek,{once:true});play()}
}
function render(){
 document.documentElement.lang=zh?'zh-CN':'en';
 $('locale').lang=zh?'en':'zh';
 $('locale').textContent=select('中文','English');
 $('home').href=zh?'./?lang=zh':'./';
 document.title=select(clip.en+' · Embedded Systems',clip.cn+' · 嵌入式系统');
 write('brand','Embedded Systems','嵌入式系统');
 write('name',clip.en,clip.cn);
 write('lead',clip.desc,clip.zh);
 write('dl','Download MP4','下载 MP4');
 write('index',full?'Chapters':'In this clip',full?'章节目录':'片段导览');
 write('alt',full?'Bench recordings':'More recordings',full?'实机录像':'其他视频');
 write('evidenceTitle','What the recordings show','怎样理解演示结果');
 $('length').textContent=clip.length;
 media.setAttribute('aria-label',select(clip.en,clip.cn));
 $('start').setAttribute('aria-label',select('Play video','播放视频'));
 $('chapters').setAttribute('aria-label',select('Jump to a chapter','跳转到指定章节'));
 $('chapters').replaceChildren();
 clip.chapters.forEach(item=>{
  const btn=document.createElement('button'), time=document.createElement('time'), name=document.createElement('span');
  btn.type='button';time.textContent=item.time%1&&!full&&clip.chapters.length<4?item.time.toFixed(1)+'s':clock(item.time);
  time.dateTime='PT'+item.time+'S';
  name.textContent=select(item.en,item.cn);btn.append(time,name);
  btn.addEventListener('click',()=>{
   goto(item.time);
   if(window.innerWidth<=990 && $('film').getBoundingClientRect().top<0) $('film').scrollIntoView({block:'start'});
  });$('chapters').append(btn);
 });
 $('clips').replaceChildren();
 recordings.filter(x=>x!==clip).forEach(x=>{
  const a=document.createElement('a'), fig=document.createElement('span'), pic=document.createElement('img'), time=document.createElement('time');
  const qs=new URLSearchParams();
  if(x!==recordings[0])qs.set('clip',x.id);
  if(zh)qs.set('lang','zh');
  a.href='./'+(qs.toString()?'?'+qs.toString():'');
  pic.src=x===recordings[0]?'poster.jpg':x.id+'.jpg';pic.alt='';pic.loading='lazy';
  time.textContent=x.length;time.dateTime='PT'+Number(x.length.slice(0,2))+'M'+Number(x.length.slice(-2))+'S';
  fig.className='cover';fig.append(pic,time);a.append(fig,select(x.label,x.zlabel));$('clips').append(a);
 });
 $('observations').replaceChildren();
 const notes=[
  ['The bench videos show the two motors and the controls with the hopper empty. The display counts feed cycles. With cards loaded, a pulse sometimes released no card or several at once.','实机空仓录像展示了两路电机与按键的工作过程。屏幕统计的是送牌动作次数。装牌试验中仍有漏送和连送现象。'],
  ['The replay uses the V3.9 dealing and display code on a computer with simulated buttons and motor outputs. The V4.0 plot shows PWM commands. Stopping accuracy still needs a physical test.','固件回放在电脑上运行 V3.9 发牌和显示代码，模拟按键与电机输出。V4.0 曲线记录了下盘 PWM 指令，实际停点仍需实机检验。']
 ];
 notes.forEach(([en,cn])=>{const p=document.createElement('p');p.textContent=select(en,cn);$('observations').append(p)});
 if(full)Array.from(media.textTracks).forEach(track=>track.mode=zh&&track.language==='zh'?'showing':'disabled');
 showChapter(true);
}
media.addEventListener('timeupdate',()=>showChapter());
media.addEventListener('seeked',()=>showChapter());
media.addEventListener('playing',()=>{$('start').hidden=true;$('error').hidden=true});
media.addEventListener('error',()=>{
 const msg=$('error'),a=document.createElement('a');
 msg.hidden=false;$('start').hidden=true;
 a.href=clip.id+'.mp4';a.textContent=select('Open the MP4','直接打开 MP4');
 msg.replaceChildren(select('This browser could not play the video. ','浏览器未能播放视频。'),a);
});
$('start').addEventListener('click',play);
$('download').href=clip.id+'.mp4';
$('locale').addEventListener('click',()=>{
 zh=!zh;
 const url=new URL(location.href);
 if(zh)url.searchParams.set('lang','zh');else url.searchParams.delete('lang');
 history.replaceState(null,'',url);render();
});
if(full){
 for (const lang of ['zh','en']){
  const tr=document.createElement('track');tr.src='dealer-'+lang+'.vtt';tr.kind='subtitles';
  tr.srclang=lang;tr.label=lang==='zh'?'中文':'English';media.append(tr);
 }
}else media.removeAttribute('poster');
render();
media.muted=true;
media.addEventListener('loadedmetadata',()=>{
 if(Number.isFinite(jump)&&jump>0&&jump<media.duration) media.currentTime=jump;
 if(full && zh)for (const t of media.textTracks)if(t.language==='zh')t.mode='showing';
},{once:true});
media.src=clip.id+'.mp4';
play();
