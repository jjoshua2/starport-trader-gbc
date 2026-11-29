# Original Space Trader 1.2.2 bug audit

## Policy (owner-approved)
Starport Trader is a faithful corrected edition. Preserve game mechanics,
economic constants, difficulty, quest rewards and progression. Fix
demonstrable defects, crashes, invalid states, impossible quests, exploits
and misleading interface behavior. Avoid arbitrary rebalancing and new
content until playtesting. Document the original behavior, the correction,
and a regression test. Do not add bug-compatibility toggles by default.

## Primary references

- [Palm 1.2.2 source](https://github.com/videogamepreservation/spacetrader/tree/master/Src).
- [Russell Wolf's Android 1.3.5 source and full archived history](https://github.com/inferno986return/Brucelet-Space-Trader-archive/tree/31fa4ad4c44583c1044a848c580e0c9823b161af). This exact commit matches [F-Droid metadata](https://gitlab.com/fdroid/fdroiddata/-/blob/master/metadata/com.brucelet.spacetrader.yml). The archive is GPL-3.0-or-later: compare rules and independently implement fixes from Palm C; do not copy the Java implementation.
- [Space Trader Classic](https://github.com/lunchwine/space-trader-classic) is a subsequent JavaScript port, useful as a secondary reference, not proof of the Android author's original intentions.

## Corrections in this change

| Defect | Correction | Regression |
| --- | --- | --- |
| Palm SystemInfoEvent.c:654 recognizes only record exactly 75. Android GameState.java:7777 explicitly corrects this. | Every record >=75 gets a hero headline; threshold unchanged. | test_news: 74, 75, 110 |
| Palm SystemInfoEvent.c:698–709 accidentally hides quest advertisements in peaceful nearby systems. Android GameState.java:7813 confirms. | Nearby moon/tribble ads independent of status; ordinary disruption news remains probabilistic. | test_news: peaceful moon and collector, RNG isolation |
| Palm Traveler.c stock initializer uses the commodity index as a planet index. Android SolarSystem.java:152 confirms. | Use the producing system's own size. Preserve all quantity formulas and RNG draws; existing stock remains until normal replenishment. | test_advance_worlds: same market/draws, different local size; unrelated sizes do not affect it |
| Palm Traveler.c:890–892 checks villain before psychopath, making the stronger branch unreachable unless Wild is aboard. Android retained this mistake (GameState.java:8716–8719). | Check the more severe threshold first. Keep existing strict boundaries, tiers (1/3/5) and difficulty adjustment. | test_opponent: boundary values and deterministic generation |

## Additional original defects independently confirmed or noted by Wolf

| Finding | State / next action |
| --- | --- |
| No-claim display used equality at 90%, Android GameState.java:1184 | Already capped in bank rules; verify UI display |
| Fuel compactor trade-in used base tank capacity, Android Ship.java:341 | Already uses effective capacity in shipyard; preserve |
| Buying ship with both passenger and mercenary can overfill crew berths, Android GameState.java:1602 | Already checks occupied berths |
| Rare-equipment transfer affordability ignored cumulative price, Android GameState.java:1743 | Port preflights total retained gear cost; verify original transfer charges |
| Trader can offer to buy when its hold is full, Android GameState.java:10016, 5381 | Port checks trader free space; review boarding/plunder capacity paths |
| Newspaper masthead uses selected destination instead of current port, Android GameState.java:7695, 7713 | Port newspaper uses current port |
| Auto-attack fleeing option references wrong boolean, Android GameState.java:5957 | Apply if the corresponding automatic combat option is ported |
| Japori antidote offer removed too early despite retry dialogue, Android GameState.java:7261 | Preserve/re-enable pickup after mission cargo loss where original dialogue promises retry; add test |
| Dragonfly/Scarab announcement can appear while special event is unavailable, Android GameState.java:7553–7555 | Gate scripted news on actual eligibility when porting |
| Scarab wormhole selection uses AND instead of excluding all occupied/reserved endpoints; timed reactor/invasion placement compares wrong variable, Palm Traveler.c:1500–1560 | Reserve fixed destinations and prevent collisions; timed quest selectors already do so; Scarab remains to port |
| Criminal sell-price round-trip is lossy (Palm Skill.c:368–373) | Approved: preserve 90% penalty, derive from retained base quote without rerolling or ratcheting. Requires save-safe state |
| Original Android claim of >15 fixes | Exact original commit and history recovered. Comments above identify multiple concrete issues; not yet an exhaustive list or proof each was included in marketing count |

## Intentionally retained
Moon offer at 400,000 net worth versus 500,000 purchase price; tribble
infestation; timed quest deadlines; police-record recovery; no guaranteed
profit tips. These are intended mechanics, not defects.
