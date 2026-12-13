# Native screen coverage

The shipping configuration has 53 screen families in this visual audit.
A family counts once when it has a dedicated composition, illustration or
visual control treatment. This is a design inventory. It does not measure
player satisfaction or count every screenshot as a separate design.

The starting point is main after #435, with 43 families covered (81.1%).
The final pass covers the other ten. The controller defines 39 pages in
`src/main_screen.h` and the moon finale in `src/main.c`. Thirteen other
layouts appear inside those pages or between them.

| Area | Controller pages | Additional layouts | Total |
| --- | --- | --- | ---: |
| Opening | Title, commander setup, captain picker, slot selection, replacement prompt | Career menu, custom name, galaxy creation | 8 |
| Port | Hub, port report, news, special event, quest log | Arrival | 6 |
| Navigation | Galactic map, warp confirmation, price comparison, destination tracking | Local chart | 5 |
| Commerce | Market, trade quantity, bank, loan amount, coverage | Market profit | 6 |
| Shipyard | Shipyard menu, showroom, ship confirmation, equipment overview, equipment purchase list, purchase confirmation, sale list, sale confirmation, service, service tip | Ship comparison | 11 |
| Personnel | Crew contracts, personnel roster | — | 2 |
| Encounters | Manual encounter | Automatic combat | 2 |
| Career | Career overview, stats, retirement confirmation, rankings, retirement and results, moon finale | Defeat | 7 |
| Settings and training | Flight controls, flight options | Combat options, academy guide, practice, credits | 6 |
| **Total** | **40** | **13** | **53** |

The eight ports, different quest stories, equipment portraits, ship models,
government crests, repeated drill stages and selection states are variants.
Market buy and sell use the same layout. Inspection, negotiation and
surrender share the manual encounter composition. The retirement and defeat
illustrations lead to a common result layout. Brief transitions and ambient
effects belong to the scene they accompany.

## Last ten

| Screen family | Representative emulator capture | What to check |
| --- | --- | --- |
| Galaxy creation | 02-generating.png | Spiral, observatory and complete loading caption |
| Career menu | release-career-menu.png | Slot, save state, button caps and launch skyline |
| Tracking | release-tracking.png | Objectives stay above the observatory even for nine targets |
| Loan amount | release-bank-borrow.png | Vault stays visible while the amount changes |
| Coverage | coverage-color.png | Capsule above the policy and recovery terms |
| Flight controls | flight-controls.png | Five pictograms, music and motion values |
| Flight options | flight-options.png | Distinct ON and OFF badges, separate cargo reserve |
| Combat options | combat-options.png | Five percentage points per bar segment |
| Flight practice | academy-03-route.png | Full-width illustration and intact route controls |
| Credits | release-credits.png | Skyline, attribution, license and return controls |

Captures are 160 by 144 pixels. Use the shipping preview for this inventory.
Some diagnostic builds intentionally retain an older title layout.
