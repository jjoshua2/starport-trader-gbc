// Original native Starport Trader artwork. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
import {sceneById,pack} from './quest_scene_layout.mjs';
import {drawJarek} from './quest_scene_jarek.mjs';
writeFileSync(new URL('../src/jarek_offer_tiles.h',import.meta.url),pack(sceneById('jarek'),drawJarek()).header);
