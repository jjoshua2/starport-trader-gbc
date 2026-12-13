#!/usr/bin/env python3
"""Run the same quest-page controller regression on either cartridge build.

Use career-replay-planner for the ordinary ROM and achievement-quest-planner
for the integrated ROM. Each fixture is encoded and decoded by that build's
production save codec; never replace the schema bytes of an ordinary save.
"""
import argparse
from pathlib import Path

from emulator_campaign_test import check_quest_pagination,check_quest_pagination_extra


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom",type=Path)
    parser.add_argument("planner",type=Path)
    parser.add_argument("--output",type=Path,default=Path("build/quest-pagination"))
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    check_quest_pagination(args.rom,args.planner,args.output)
    check_quest_pagination_extra(args.rom,args.planner,args.output)
