// Original native Starport Trader art; GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
import {scenes,pack} from './quest_scene_layout.mjs';
import {drawBatch2} from './quest_scene_batch2.mjs';
import {drawBatch3} from './quest_scene_batch3.mjs';
import {drawBatch4} from './quest_scene_batch4.mjs';
import {drawBatch5} from './quest_scene_batch5.mjs';
import {drawBatch6} from './quest_scene_batch6.mjs';
import {drawBatch7} from './quest_scene_batch7.mjs';
import {drawBatch8} from './quest_scene_batch8.mjs';
import {drawBatch9} from './quest_scene_batch9.mjs';
import {drawBatch10} from './quest_scene_batch10.mjs';
import {drawExperiment} from './quest_scene_experiment.mjs';
import {drawMoon} from './quest_scene_moon.mjs';
import {drawJarek} from './quest_scene_jarek.mjs';
import {sceneById} from './quest_scene_layout.mjs';
function drawOriginal(id){
 const W=160,H=96,a=new Uint8Array(W*H);
 const p=(x,y,c)=>{if(x>=0&&y>=0&&x<W&&y<H)a[y*W+x]=c;};
 const rect=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 const line=(x,y,X,Y,c)=>{let dx=Math.abs(X-x),sx=x<X?1:-1,dy=-Math.abs(Y-y),sy=y<Y?1:-1,e=dx+dy;for(;;){p(x,y,c);if(x===X&&y===Y)break;let z=2*e;if(z>=dy){e+=dy;x+=sx;}if(z<=dx){e+=dx;y+=sy;}}};
 const poly=(q,c)=>{for(let y=0;y<H;y++)for(let x=0;x<W;x++){let inside=false;for(let i=0,j=q.length-1;i<q.length;j=i++){const [xi,yi]=q[i],[xj,yj]=q[j];if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)inside=!inside;}if(inside)p(x,y,c);}};
 const stars=()=>{for(let k=0;k<33;k++){let x=(k*73+13)%156+2,y=16+(k*37+11)%70;p(x,y,k%7===0?3:k%3===0?2:1);}};
 const cap=()=>{rect(104,2,56,3,1);for(let x=108;x<156;x+=8)rect(x,3,3,1,3);rect(0,8,160,6,1);line(0,14,159,14,2);};
 if(id==="sealed_cargo"){
  // Three opaque unmarked containers in a freight hangar.
  cap();rect(0,16,160,60,1);
  poly([[16,16],[144,16],[112,36],[48,36]],2);
  rect(48,32,64,39,0);rect(53,36,54,33,1);
  for(let x=56;x<106;x+=8)rect(x,38,4,27,0);
  for(let y=40;y<=64;y+=8)line(53,y,106,y,2);
  poly([[0,16],[16,16],[48,36],[48,71],[24,82],[0,82]],0);
  poly([[160,16],[144,16],[112,36],[112,71],[136,82],[160,82]],0);
  line(16,17,47,36,3);line(144,17,113,36,3);
  for(const x of [8,144]){rect(x,24,8,52,1);rect(x+2,27,4,44,2);for(let y=32;y<68;y+=8)rect(x+2,y,4,2,3);}
  rect(0,74,160,22,1);line(0,74,159,74,2);
  poly([[55,74],[105,74],[145,96],[15,96]],2);poly([[61,74],[99,74],[125,96],[35,96]],1);
  line(55,74,16,95,3);line(105,74,144,95,3);
  const crate=(x,y,w,h,d)=>{
   poly([[x-3,y+h],[x+w+d+4,y+h],[x+w+d+9,y+h+4],[x-7,y+h+4]],0);
   poly([[x,y],[x+d,y-d],[x+w+d,y-d],[x+w,y]],3);
   poly([[x+w,y],[x+w+d,y-d],[x+w+d,y+h-d],[x+w,y+h]],1);
   rect(x,y,w,h,2);rect(x+2,y+2,w-4,h-4,1);
   rect(x+4,y+4,w-8,h-8,2);rect(x+5,y+5,w-10,h-10,1);
   line(x,y,x+w-1,y,3);line(x,y,x,y+h-1,3);
   for(const u of [x+4,x+w-6]){rect(u,y+3,3,h-6,2);rect(u,y+6,3,3,3);}
   rect(x+(w>>1)-3,y+(h>>1)-2,6,4,0);rect(x+(w>>1)-2,y+(h>>1)-1,4,2,3);line(x+w,y+1,x+w,y+h,0);
  };
  crate(28,43,28,29,7);crate(91,43,28,29,7);crate(58,55,33,31,8);
 }else if(id==="invasion"){
  // Illustrative threat briefing, not an outcome or undisclosed route.
  stars();cap();
  for(let y=20;y<96;y++)for(let x=74;x<160;x++){
   let dx=x-124,dy=y-67,rr=dx*dx+dy*dy;
   if(rr>43*43)continue;
   let c=1;if(dx<12){c=(Math.floor((y+dx*dx/170)/7)%3===0)?3:2;if((y+2*x)%17===0)c=1;}
   if(rr>40*40&&dx<5)c=3;p(x,y,c);
  }
  const ship=(x,y,s)=>{
   const q=(u,v)=>[x+u*s,y+v*s];
   poly([q(-9,1),q(-7,-3),q(-3,-4),q(0,-7),q(3,-4),q(7,-3),q(9,1),q(4,4),q(0,2),q(-4,4)],1);
   poly([q(-7,0),q(-3,-3),q(0,-5),q(3,-3),q(7,0),q(0,2)],2);
   line(x-6*s,y,x+6*s,y,3);rect(x-s,y-2*s,2*s+1,s+1,3);p(x,y+2*s,3);
  };
  ship(29,33,1);ship(65,28,1);ship(47,54,2);ship(17,76,1);ship(80,75,1);
  rect(0,89,160,7,1);line(0,89,159,89,2);for(let x=8;x<154;x+=24)rect(x,92,8,2,3);
 }else if(id==="monster"){
  // Organic leviathan with segmented carapace and a small craft for scale.
  stars();cap();
  poly([[0,82],[18,74],[33,68],[48,69],[67,79],[73,96],[0,96]],1);
  line(1,82,18,74,2);line(18,74,33,68,2);
  poly([[50,54],[58,41],[69,36],[77,26],[95,21],[113,25],[132,36],[141,50],[138,63],[126,71],[111,76],[98,72],[87,74],[74,69],[60,67]],1);
  poly([[60,52],[67,42],[80,34],[96,27],[112,30],[126,39],[133,49],[128,60],[113,68],[98,65],[87,68],[73,61]],2);
  poly([[81,35],[96,28],[110,32],[121,39],[113,42],[100,39],[89,43]],3);
  poly([[73,48],[82,41],[92,46],[89,55],[77,57],[65,54]],1);
  poly([[96,45],[106,40],[118,43],[127,50],[120,59],[109,61],[98,55]],1);
  line(101,47,120,49,3);line(120,49,124,53,2);
  for(let k=0;k<5;k++){const x=73+k*11,y=61+(k%2)*3;line(x,y,x-4,y+12,2);line(x-4,y+12,x-10,y+19,2);line(x-10,y+19,x-15,y+22,1);p(x-10,y+19,3);}
  poly([[128,39],[140,34],[151,37],[143,43],[137,45]],1);
  poly([[127,57],[144,61],[154,71],[141,68],[134,63]],2);
  rect(112,45,5,2,0);rect(113,45,2,1,3);
  poly([[14,43],[27,37],[39,42],[42,46],[28,50],[18,49]],2);
  poly([[22,43],[29,39],[35,43],[28,45]],3);line(7,46,16,46,3);line(4,49,16,49,2);
  rect(0,89,160,7,1);line(0,89,159,89,2);
 }else throw Error("unknown scene "+id);
 return a;
}

function catalogHeader(scenes){
 const intro="/* Generated by scripts/generate_quest_offer_tiles.mjs. Do not edit.\n * SPDX-License-Identifier: GPL-2.0-or-later */\n";
 return intro+scenes.map(s=>`#ifdef ${s.flag}\nST_QUEST_SCENE(${s.event},st_draw_${s.id}_offer_art)\n#endif`).join("\n")+"\n";
}
function legacyHeader(scenes){
 return "/* Generated by scripts/generate_quest_offer_tiles.mjs. Do not edit. */\n"+scenes.map(s=>`case ${s.event}:\n    EVENT_TITLE(${JSON.stringify(s.rows[0][1])});${s.rows.slice(1).map(([y,t,slot])=>slot?`quest_dynamic_line(g,${y},ST_QUEST_SLOT_${slot.toUpperCase()});`:`line(${y},${JSON.stringify(t)});`).join("")}break;`).join("\n")+"\n";
}
function dynamicHeader(scenes){
 return "/* Generated by scripts/generate_quest_offer_tiles.mjs. Do not edit. */\n"+scenes.filter(s=>s.rows.some(r=>r[2])).map(s=>`#ifdef ${s.flag}\ncase ${s.event}:\n    ${s.rows.map((r,i)=>r[2]?`quest_dynamic_line(g,${16-s.rows.length+i},ST_QUEST_SLOT_${r[2].toUpperCase()});`:"").join("")}break;\n#endif`).join("\n")+"\n";
}
function bankGroups(scenes){
 const banks=new Map();
 for(const s of scenes){if(!banks.has(s.bank))banks.set(s.bank,[]);banks.get(s.bank).push(s);}
 for(const [bank,group] of banks){
  if(group.some(s=>s.flag!==group[0].flag))throw Error('Mixed review flags in bank '+bank);
  if(group.length>1&&group.some(s=>s.generator!=='generate_quest_offer_tiles.mjs'))throw Error('Grouped bank requires main generator: '+bank);
 }
 return [...banks.values()];
}
function groupedData(group){
 return "/* Generated aligned data-only bank; link before all scene code. */\n#pragma bank "+group[0].bank+"\n#include <stdint.h>\n"+group.map(s=>"#define ST_"+s.id.toUpperCase()+"_OFFER_DEFINE\n#include \""+s.id+"_offer_tiles.h\"\n").join("");
}
function makeSources(scenes){
 const groups=[...new Set(scenes.map(s=>s.flag))];
 return "# Generated by scripts/generate_quest_offer_tiles.mjs; edit scripts/quest_scenes.json.\nQUEST_SCENE_FLAGS := "+groups.join(" ")+"\n"+groups.map(flag=>`QUEST_SOURCES_${flag} := ${bankGroups(scenes).filter(group=>group[0].flag===flag).map(group=>group.length===1?`src/${group[0].id}_offer_data.c src/${group[0].id}_offer_art.c src/${group[0].id}_offer_tiles.h`:`src/quest_bank_${group[0].bank}_data.c `+group.map(s=>`src/${s.id}_offer_art.c src/${s.id}_offer_tiles.h`).join(" ")).join(" ")}`).join("\n")+"\n";
}
function dataWrapper(s){return `/* Aligned scene data; link first in its dedicated ROM bank. */\n#pragma bank ${s.bank}\n#include <stdint.h>\n#define ST_${s.id.toUpperCase()}_OFFER_DEFINE\n#include "${s.id}_offer_tiles.h"\n`;}
function artWrapper(s){const pre=s.id+"_offer",upper="ST_"+pre.toUpperCase();return `/* Original native quest art. GPL-2.0-or-later. */\n#pragma bank ${s.bank}\n#include <gb/gb.h>\n#include <gb/cgb.h>\n#include "event_art.h"\n#include "ui_font.h"\n#include "${pre}_tiles.h"\nstatic const palette_color_t scene_palette[8]={${s.palette.map(x=>`RGB(${x.join(",")})`).join(",")}};\n#define ST_SCENE_COUNT ${upper}_COUNT\n#define ST_SCENE_TILES ${pre}_tiles\n#define ST_SCENE_MAP ${pre}_map\n#define ST_SCENE_ATTRS ${pre}_attrs\n#define ST_SCENE_PALETTE scene_palette\n#define ST_SCENE_DRAW st_draw_${pre}_art\n#include "quest_offer_draw.h"\n`;}
const unique=(values,label)=>{if(new Set(values).size!==values.length)throw Error('Duplicate '+label);};
for(const key of ['id','event'])unique(scenes.map(s=>s[key]),key);
const groups=bankGroups(scenes),rawBytes=new Map();
for(const scene of scenes){
 if(!/^[a-z][a-z0-9_]*$/.test(scene.id)||scene.bank<33||scene.bank>63||scene.rows[0][0]!==6||scene.rows.some(([y,t])=>y<6||y>12||t.length>20))throw Error('Invalid catalog entry '+scene.id);
 for(const [y,t,slot] of scene.rows){
  if(slot && (t!=='' || !['wild_leaves','dragonfly_target','tribble_reward'].includes(slot) || y===6))throw Error('Invalid dynamic slot '+scene.id);
 }
 if(scene.generator==='generate_quest_offer_tiles.mjs'){
   const art=pack(scene,scene.flag==='ST_WIDE_QUEST_BATCH10'?drawBatch10(scene,drawExperiment,drawMoon):scene.flag==='ST_WIDE_QUEST_BATCH9'?drawBatch9(scene):scene.flag==='ST_WIDE_QUEST_BATCH8'?drawBatch8(scene,sceneById,drawOriginal,drawBatch3):scene.flag==='ST_WIDE_QUEST_BATCH7'?drawBatch7(scene,sceneById,drawBatch2,drawBatch3):scene.flag==='ST_WIDE_QUEST_BATCH6'?drawBatch6(scene):scene.flag==='ST_WIDE_QUEST_BATCH5'?drawBatch5(scene,sceneById,drawJarek,drawBatch2):scene.flag==='ST_WIDE_QUEST_BATCH4'?drawBatch4(scene):scene.flag==='ST_WIDE_QUEST_BATCH3'?drawBatch3(scene):scene.flag==='ST_WIDE_QUEST_BATCH2'?drawBatch2(scene):drawOriginal(scene.id));
   rawBytes.set(scene.id,art.patterns.length+1152);
   writeFileSync(new URL('../src/'+scene.id+'_offer_tiles.h',import.meta.url),art.header);
 }
 if(groups.find(group=>group[0].bank===scene.bank).length===1)writeFileSync(new URL('../src/'+scene.id+'_offer_data.c',import.meta.url),dataWrapper(scene));
 writeFileSync(new URL('../src/'+scene.id+'_offer_art.c',import.meta.url),artWrapper(scene));
}
for(const group of groups.filter(g=>g.length>1)){
 const raw=group.reduce((n,s)=>n+rawBytes.get(s.id),0);
 if(!Number.isFinite(raw)||raw>12288)throw Error("Grouped quest bank "+group[0].bank+" exceeds 12 KiB raw budget: "+raw);
 writeFileSync(new URL('../src/quest_bank_'+group[0].bank+'_data.c',import.meta.url),groupedData(group));
}
writeFileSync(new URL('../src/quest_scene_routes.h',import.meta.url),catalogHeader(scenes));
writeFileSync(new URL('../src/quest_scene_legacy_text.h',import.meta.url),legacyHeader(scenes));
writeFileSync(new URL('./quest_scene_sources.mk',import.meta.url),makeSources(scenes));
writeFileSync(new URL('../src/quest_scene_dynamic.h',import.meta.url),dynamicHeader(scenes));
