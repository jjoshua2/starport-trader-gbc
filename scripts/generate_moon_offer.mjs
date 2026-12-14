// Original Starport Trader art. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
import {sceneById,pack} from './quest_scene_layout.mjs';
import {drawMoon} from './quest_scene_moon.mjs';
import {drawBatch10} from './quest_scene_batch10.mjs';
// Preserve the original gas giant, ridge, habitat and ship. The shared
// Moon landscape supplies a foreground terrace inside the story layout.
const scene=sceneById('moon');
const art=pack(scene,drawBatch10(scene,null,drawMoon));
writeFileSync(new URL('../src/moon_offer_tiles.h',import.meta.url),art.header);
