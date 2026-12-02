// Original native Starport Trader artwork. GPL-2.0-or-later.
import {writeFileSync} from 'node:fs';
import {sceneById,pack} from './quest_scene_layout.mjs';
import {drawExperiment} from './quest_scene_experiment.mjs';
writeFileSync(new URL('../src/experiment_offer_tiles.h',import.meta.url),pack(sceneById('experiment'),drawExperiment()).header);
