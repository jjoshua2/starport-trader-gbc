// Rebuild the exact market variants from the checked-in native font.
import {readFileSync,writeFileSync} from "node:fs";
const file=new URL("../src/ui_font_tiles.h",import.meta.url);
const font=Array.from(readFileSync(file,"utf8").match(/ui_font_tiles\[1520u\]\s*=\s*\{([\s\S]*?)\}/)[1].matchAll(/\d+/g),m=>Number(m[0]));
if(font.length!==1520)throw Error("font length");
const names=["Water","Furs","Food","Ore","Games","Blasters","Medicine","Machines","Crystals","Robots"];
const remap=(c,invert)=>{const off=(c.charCodeAt(0)-32)*16,bytes=font.slice(off,off+16);if(bytes.length!==16||bytes.some((b,i)=>i%2===0&&b!==bytes[i+1]))throw Error("font bitplanes");return bytes.map((b,i)=>i%2===0?0:invert?(255-b):b)};
const mild=Array.from("0123456789+-<").flatMap(c=>remap(c,false));
// Keycaps occupy 95..96; the shared medium font begins at 128.
const selectedBase=97;
const selectedChars=[...new Set(names.join(" "))].sort().join("");
if(selectedBase+selectedChars.length>128)throw Error("Selected-name font overlaps medium font");
const selected=Array.from(selectedChars).flatMap(c=>remap(c,true));
const selectedMap=names.map(n=>Array.from(n.padEnd(8),c=>selectedBase+selectedChars.indexOf(c)));
// Each row must render exactly like the former per-item eight-tile upload.
for(let i=0;i<names.length;i++){
 const reconstructed=selectedMap[i].flatMap(t=>selected.slice((t-selectedBase)*16,(t-selectedBase+1)*16));
 const old=Array.from(names[i].padEnd(8)).flatMap(c=>remap(c,true));
 if(reconstructed.join(",")!==old.join(","))throw Error("Selected-name pixels changed "+names[i]);
}
const tab=Array.from(" SELL ").flatMap(c=>remap(c,true));
const buy=Array.from(" BUY ").flatMap(c=>remap(c,true));
const gauge=Array.from({length:9},(_,n)=>[0,0,0,0,255,0,0,((255<<(8-n))&255),0,((255<<(8-n))&255),255,0,0,0,0,0]).flat();
const hex=arr=>Array.from({length:arr.length/16},(_,i)=>"    "+arr.slice(i*16,i*16+16).join(",")+",").join("\n");
const header="/* Generated from the existing console font; no new artwork design.\n * GPL-2.0-or-later. See scripts/generate_market_profit_tiles.mjs. */\n#ifndef ST_MARKET_PROFIT_TILES_H\n#define ST_MARKET_PROFIT_TILES_H\nstatic const uint8_t profit_mild[13u*16u]={\n"+hex(mild)+"\n};\n#define ST_MARKET_SELECTED_BASE "+selectedBase+"u\n#define ST_MARKET_SELECTED_COUNT "+selectedChars.length+"u\nstatic const uint8_t profit_selected_glyphs[ST_MARKET_SELECTED_COUNT*16u]={\n"+hex(selected)+"\n};\nstatic const uint8_t profit_selected_map[10][8]={\n"+selectedMap.map((m,i)=>"    {"+m.join(",")+"}, /* "+names[i]+" */").join("\n")+"\n};\nstatic const uint8_t profit_tab[6u*16u]={\n"+hex(tab)+"\n};\nstatic const uint8_t profit_buy_tab[5u*16u]={\n"+hex(buy)+"\n};\nstatic const uint8_t profit_gauge[9u*16u]={\n"+hex(gauge)+"\n};\n#endif\n";
writeFileSync(new URL("../src/market_profit_tiles.h",import.meta.url),header);
