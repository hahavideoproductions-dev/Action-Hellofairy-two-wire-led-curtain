#pragma once
static const char WEB_PAGE[] PROGMEM = R"HFHTML(<!doctype html>
<html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Hello Fairy · Gordijn</title>
<style>
:root{color-scheme:dark;font-family:system-ui,sans-serif;background:#10141f;color:#eef2ff}body{max-width:760px;margin:auto;padding:24px 18px 48px}h1{font-size:2rem;margin:0}header p{color:#abb6d1;margin:8px 0 24px}.card{background:#1a2131;border:1px solid #303b53;border-radius:18px;padding:20px;margin:18px 0}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px}button{font:inherit;color:inherit;background:#27334b;border:1px solid #40516e;border-radius:12px;padding:14px 10px;cursor:pointer;min-height:48px}button.active{background:#793f5e;border-color:#ff9bc5}button:focus-visible,input:focus-visible{outline:3px solid #ffd5e7;outline-offset:3px}button:disabled{opacity:.5;cursor:wait}label{display:block;margin:16px 0 8px}input{width:100%;accent-color:#ff9bc5}output{float:right;color:#ffbad7}.muted{color:#abb6d1;font-size:.9rem}.actions{display:flex;gap:10px;margin-top:18px}.actions button{flex:1}#status{min-height:1.5em}#error{color:#ffb0a8;white-space:pre-wrap}footer{color:#abb6d1;font-size:.85rem}h2{font-size:1.15rem;margin-top:0}
</style>
<header><h1>Hello Fairy</h1><p>Jouw gordijn, jouw licht.</p></header>
<p id="status" role="status" aria-live="polite">Verbinding maken…</p><p id="error" role="alert"></p>
<section class="card"><h2>Kies een effect</h2><div id="effects" class="grid"></div></section>
<section class="card"><h2>Maak het passend</h2>
<label for="brightness">Helderheid <output id="brightnessValue">100%</output></label>
<input id="brightness" type="range" min="1" max="31" value="31">
<label for="speed">Rustiger ← Tempo → Sneller <output id="speedValue">Normaal</output></label>
<input id="speed" type="range" min="100" max="1000" step="50" value="900">
<p class="muted">Tempo bepaalt de tijd tussen animatiestappen. Hartslag bij normaal tempo: twee seconden.</p>
<div class="actions"><button id="apply" disabled>Instellingen toepassen</button><button id="pause" disabled>Pauze</button></div>
</section>
<footer>20 × 20 leds · V13 · Werkt lokaal zonder internet.<br>‘Licht uit’ verzendt een zwart beeld. Pauze houdt het huidige animatiebeeld vast.</footer>
<script>
'use strict';
const effects=[[9,'♥ Kloppend hart'],[6,'○ Cirkel'],[10,'☺ Knipogende smiley'],[11,'★ Gouden ster'],[12,'◎ Kleurringen'],[8,'Regenboog'],[13,'Komeet'],[14,'Regen'],[15,'Schaakbord'],[16,'Kleurgolven'],[17,'Scanner'],[18,'Haardvuur'],[19,'Fonkellicht'],[7,'Kleurverloop'],[5,'RGB-strengen'],[20,'Rood'],[22,'Groen'],[23,'Blauw'],[21,'Licht uit']];
const $=id=>document.getElementById(id);
let state=null,busy=false;
for(const [mode,name] of effects){const b=document.createElement('button');b.textContent=name;b.dataset.mode=mode;b.disabled=true;b.onclick=()=>apply(mode);$('effects').append(b);}
function labels(){ $('brightnessValue').textContent=Math.round(Number($('brightness').value)/31*100)+'%';const ms=1100-Number($('speed').value);$('speedValue').textContent=ms===200?'Normaal':ms+' ms / stap'; }
$('brightness').oninput=labels;$('speed').oninput=labels;
function enabled(){document.querySelectorAll('button').forEach(b=>b.disabled=busy||!state||state.fault);}
function show(s,initial=false){state=s;for(const b of $('effects').children){const selected=Number(b.dataset.mode)===s.mode;b.classList.toggle('active',selected);b.setAttribute('aria-pressed',selected);}
 $('status').textContent=s.fault?'Uitgangsfout: controleer de seriële console.':(!s.running?'Uitzending gestopt':s.pending?'Nieuw beeld wordt klaargezet…':s.paused?'Animatie gepauzeerd':'Verbonden · effect actief');
 $('pause').textContent=s.paused?'Verder spelen':'Pauze';
 if(initial){$('brightness').value=s.brightness;$('speed').value=1100-s.speed;labels();}enabled();}
async function request(path,options){const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),7000);try{const r=await fetch(path,{...options,signal:controller.signal,cache:'no-store'});if(!r.ok)throw Error(await r.text());return await r.json();}finally{clearTimeout(timer);}}
async function refresh(){if(busy)return;try{show(await request('/api/state'),state===null);$('error').textContent='';}catch(e){$('status').textContent='Geen verbinding met het gordijn';$('error').textContent='Verbind met wifi HelloFairy-Gordijn en probeer opnieuw.';}}
async function apply(mode=state?.mode,paused=state?.paused){if(busy||!state)return;busy=true;enabled();$('error').textContent='';try{const body=new URLSearchParams({mode:String(mode),brightness:$('brightness').value,speed:String(1100-Number($('speed').value)),paused:paused?'1':'0'});show(await request('/api/set',{method:'POST',body}));}catch(e){$('error').textContent='Wijzigen mislukt: '+e.message;}finally{busy=false;enabled();}}
$('apply').onclick=()=>apply();$('pause').onclick=()=>apply(state.mode,!state.paused);
labels();refresh();setInterval(refresh,2500);
</script></html>)HFHTML";
