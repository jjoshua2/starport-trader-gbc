# Starport Trader

[![CI](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml/badge.svg)](https://github.com/jjoshua2/starport-trader-gbc/actions/workflows/ci.yml)

Game Boy Color / ModRetro Chromatic adaptation of Pieter Spronck's Palm OS **Space Trader 1.2.2**.

**Current status.** The original campaign and all three endings are playable and exercised in emulator CI. This is a pre-v1 candidate: the remaining parity/acceptance work and physical Chromatic verification are tracked in [issue #1](https://github.com/jjoshua2/starport-trader-gbc/issues/1). CI verifies original data, builds with GBDK-2020 v4.6.0, checks ROM banks/header, runs GCC and Clang tests and exercises the real cartridge ROM with PyBoy. Download `starport-trader-tested-gbc` from a successful [CI run](https://github.com/jjoshua2/starport-trader-gbc/actions) once this packaging workflow is merged; it contains the ROM, corresponding source and checksums.

**V1 direction:** preserve the 120-system galaxy, original economy, five difficulties, pirates, police, ships, missions, news, combat and endings. Rename only Firearms to Blasters and Narcotics to Alien Crystals; Furs stays. No new goods or market hints until playtesting. Choose Hybrid graphics: Classic markets, Navigator maps, Cinematic spaceports. The Navigator uses an original native 2bpp star chart.

Build locally with GBDK-2020: make GBDK_HOME=/path/to/gbdk. Run host tests: make test. Check data parity: ./fetch-original.sh then make reference-check.

See [v1 scope](docs/SPEC_V1.md), [release checklist](docs/RELEASE_CHECKLIST.md), [status](docs/STATUS.md), and [agent guidance](AGENTS.md).

**License:** GPL-2.0-or-later; original Space Trader copyright (C) 2000-2005 Pieter Spronck. Original in-game illustrations are separately copyrighted by Alexander Lawrence; they are not included. [Original source](https://github.com/videogamepreservation/spacetrader).


## Controls

From the title, START starts a new galaxy. A continues a live career or opens the last result for a finished one. SELECT sets commander skills, DOWN opens rankings, and B toggles sound. UP opens the four-career selector; confirm the desired slot with A, then Continue or New Game. The last explicitly selected slot survives a power cycle. If a checksummed save cannot be loaded, the title reports it as unreadable and still requires confirmation before replacement. RIGHT opens Flight Controls, where you can disable music or reduce motion (saved on the cartridge). Press RIGHT again to open the five-lesson Flight Academy: first voyage, trading/equipment, combat basics, automatic combat and saving/exploration. A advances, LEFT revisits a lesson, and B exits. The empty-career title also advertises the guide. No career or game time is consumed by reading it. The game asks for confirmation before replacing a career. At the spaceport, B saves and returns to the title for switching careers, START saves in place, and SELECT opens the Port Report. LEFT opens the Market directly; RIGHT opens the Navigator directly. Up/down plus A still opens any menu. In the market, LEFT/RIGHT switch buy and sell lists with prices, stock and inventory. In Galaxy Map, UP/DOWN select fuel-range worlds and A opens warp confirmation.

Hold a direction to scroll through lists, allocate commander points, adjust bank amounts or change the cargo reserve. Flight Options explains each highlighted setting. A, B, START and SELECT do not auto-repeat; market LEFT/RIGHT still switches tabs once per press. In a quantity dialog, UP/DOWN changes by one, LEFT/RIGHT by five, and SELECT toggles maximum legal quantity / one. A still confirms and B cancels, including dumping, jettison and plunder.

In Port Report → Flight Options, Leave bays empty reserves 0–99 bays for ordinary market purchases (default zero). LEFT/RIGHT changes the reserve and A clears it; quest cargo, salvage, and selling are unaffected.

The market explains unavailable actions (unquoted, out of stock, none aboard, excessive debt, full/reserved hold, or insufficient spendable credits) using the same eligibility check as quantity selection. The market remembers your selected commodity and Buy/Sell tab during the current career session, including between ports. Orbital cargo dialogs use a separate selection. Reopening the galaxy map remembers a reachable destination at the same port; a changed range or new port is revalidated. Loading or creating a career resets the transient selections.

## Shipyard controls

Open **SHIPYARD** from the spaceport. D-pad UP/DOWN chooses fuel, repairs, ships and equipment. A enters and B backs out. Purchases of ships or equipment require confirmation. The shipyard offers 10 ships from the 15-model catalog. Local technology limits what the shipyard sells. Trade-in pricing includes ordinary installed equipment and cargo cost basis. The ship confirmation screen lists rare gear as KEEP or SELL; LEFT/RIGHT cycles through compatible transfer choices. Gear that cannot fit is sold with the old hull. The Crew menu appears for careers with a contract from the expanded preview. Its wages and skill effects carry forward until dismissal.

**Automatic saving.** Your career is saved on creation, departure into a pending voyage or completed arrival, final arrival after encounters, ship/equipment changes, crew/coverage changes, quest events and career endings. Ordinary trading, bank transactions, refueling, repairs, news and preference changes are saved after about five seconds without button input at a port (or at the next checkpoint). Unresolved voyage encounters (including ordinary manual/automatic combat, orbital trades and boarding) stay in live working RAM. Arrival, arrest/rescue, and final defeat commit before their result appears. In Flight Options highlight Auto combat: A toggles it, Left/Right chooses Fast (~0.25 s), Medium (~0.5 s, default), or Slow (~0.75 s) per visible round. The next automatic turn is privately prepared in spare Color WRAM, not SRAM. Hold D-pad Right to use Fast speed temporarily; release restores your selected speed (not a pause). SELECT in Flight Options opens Combat Options (SELECT again opens its lesson); B returns to the same setting. In the fight, B or any other new button stops automation, without issuing a retreat or another action. Any other new button before the reveal boundary cancels the unseen turn, including during preparation. No revealed round is undone. Powering off during a voyage resumes its last checkpoint, not necessarily the latest visible round; START saves current progress. Each career has one player-visible current save; normal Continue preserves ranking eligibility, and defeat cannot be undone by ordinary restart. START saves the current state; B from the spaceport saves and returns to the title. Switching off before a deferred port save finishes can lose recent port transactions. Redundant CRC copies recover interrupted writes; they are not a selectable undo history.

**Save compatibility.** Before the full v1 release, only the current save schema is supported. Earlier preview SRAM formats are intentionally obsolete; an unsupported save starts at the title with no career or rankings. Each of the four career banks contains two CRC-checked copies of the complete game state, local rankings, and personal legacy profile. The cartridge uses 32 KiB SRAM (four 8 KiB banks), one per player. The current preview schema stores all 120 worlds and 1,200 full 16-bit stock values losslessly, with low bytes plus a bounded high-byte extension. This saves 1,123 bytes per CRC record without regenerating the galaxy; earlier preview formats are incompatible. No save in one career may overwrite another. No migration code is required as features are added; change the single format marker for incompatible layout changes. The full v1 release will establish the first supported compatibility baseline. Each career stores its own permanent profile (completion statistics, moon-victory count, captain history and reserved unlock bytes), with 16 reserved career-state bytes for future content. No New Game Plus gameplay or unlock condition is enabled in v1. The loader defensively clamps excess fuel to installed tank capacity.

From the shipyard, SELECT opens a read-only fitted-equipment overview with all laser, shield and gadget slots, shield strength, current hull and fuel capacity. Buy Equipment remembers its category and item independently of Sell Equipment, and the ship catalog opens at your current hull. Equipment browsing displays the original technology, available-slot, debt and affordability restrictions before confirmation. Blocked items cannot open a purchase confirmation; available purchases still require explicit confirmation.

## Hybrid graphics and sound

The **Galaxy Map** now displays all 120 generated planets as native Game Boy Color background tiles inside the 160×144 screen, with different shapes for distant worlds, reachable worlds, the current ship and the destination cursor. D-pad UP/DOWN cycles destinations within your **actual remaining fuel range** or along a directional wormhole; A confirms a warp and B cancels. The star-chart tiles are original GPL-licensed pixel art, not reused Palm illustrations. Projection and fuel reachability have host tests; CI includes a PyBoy screenshot and target-movement check.

The title, warp and encounter scenes use original Game Boy Color tiles, sprites and palettes. Ordinary contacts use their actual catalog hull silhouettes with faction colors; special contacts retain unique art. Attack animates a moving laser pulse, and retreat turns the ship away with engine thrust. Motion depicts the revealed action, not a guaranteed hit or unseen outcome. The ship catalog has 10 original hull portraits, the shipyard displays cargo, fuel and hull gauges, and the market uses native commodity icons. The Navigator provides a symbol key, route marks and remaining fuel or wormhole fees. Original dock and encounter music plays on the Game Boy sound hardware alongside the menu and battle cues.


## Live orbital encounters

After traveling, pirates, police or traders may appear. UP/DOWN select context actions and A confirms. B passes or attempts to flee when that action is offered, and SELECT attacks. A neutral patrol can inspect the ship, and some governments permit bribes. Cargo surrender can end a pirate fight. Neutral traders can offer one direction of trade per contact. Each contact offers one randomly selected eligible commodity at a stable quote. A opens quantity selection; confirm or decline to continue the voyage. When the opponent explicitly surrenders, you can board and plunder its cargo; eligible wrecks can be salvaged. Dangerous attacks, unnecessary inspection flight and bribe payments require confirmation. START saves the encounter. Flight Options includes **Auto combat** (off by default), restoring Palm's optional Continuous attack/flee mode. After explicitly choosing attack or retreat, the same ordinary action repeats at a readable pace. Hold Right for Fast speed; any other new button press interrupts without issuing another action. With Auto combat enabled, SELECT attacks repeatedly and B repeats retreat when offered; A executes just one selected action. Combat Options offers Cautious (50% hull, Slow), Balanced (35%, Medium), and Aggressive (15%, Fast), plus independent 15/25/35/50% thresholds and shield-depletion/heavy-hit stops. Cautious and Balanced pause after shields drop to zero or a revealed round costs at least 25% of maximum hull. No hidden damage forecast. Repetition also stops on a fleeing or surrendering opponent, victory, escape, a new contact, or any required warning. Native hull/shield bars and actual shield/damage values show the last revealed state. The running mode is never saved or resumed automatically.

Engineer repairs occur during flight and at arrival, with surplus in-flight repair points restoring shields; the police record can improve over time. Fitted navigation, cloak, targeting and auto-repair gadgets raise their respective combat skills. An unarmed commander cannot attack; the rejected action does not advance combat.

## Career and rankings

Open **CAREER** in the spaceport to see net worth, reputation and police record. Press A to review retirement. Retirement, defeat and moon victory each show a final score and can enter the top three. The displayed top three combine all four slots' local rankings without duplicating entries. Replacing one career preserves that slot's local rankings and permanent profile; the other slots remain untouched.


## Galactic Bank

Open **BANK** to borrow up to 500 credits per press of A or repay up to 500 per press of SELECT. For any exact amount, UP opens the loan editor and DOWN the repayment editor. UP/DOWN changes the proposed amount by the displayed step; LEFT/RIGHT changes the step from 1 to 10,000,000 credits; SELECT toggles maximum/zero. A commits once, B cancels. The original maximum-loan, cash, debt and credit-cap rules still apply. B returns to the spaceport and START saves. Loan limits depend on ship worth and police record. Each completed warp charges 10% interest, with a minimum of 1 credit. If cash runs short, the difference is added to debt. Debt over 100,000 credits blocks travel.

Press RIGHT in the Bank to install an escape pod or set up hull coverage. A pod is single-use. Insurance pays the depreciated ship/equipment value without cargo. A pod rescue advances three days and replaces the destroyed ship with a bare Flea for 500 credits (unpaid costs become debt). The warp screen shows crew and coverage charges before departure. [Chromatic cartridge verification checklist](docs/CHROMATIC_TEST.md).

## Campaign events

Open the Port Report with SELECT at the spaceport. A opens a local special event when available; RIGHT opens the quest log (also available via SELECT on Career). The original moon-for-sale offers appear at four generated worlds once net worth reaches 400,000 credits. Buy the moon for 500,000 credits and claim it at Utopia to win. Paid skill improvements, sealed cargo, police-record erasure, Japori medicine delivery and alien artifact delivery are playable. Original campaign chains, artifact-specific encounters, six very rare contact types, regional newspaper stories, government-specific mastheads and scripted news are implemented.

From Port Report, LEFT opens the personnel roster. Hire one of 29 named mercenaries at their home system if your ship has a spare berth. Skills use the best commander/crew value in each category, and wages are charged per voyage. A dismisses an aboard mercenary after confirmation. Transport Jonathan Wild to Kravat with an appropriate ship and beam-or-better laser to unlock Zeethibal, who specializes in your two weakest commander skills.

The Merchant Prince offer introduces tribbles: they multiply on arrival, eat food or Alien Crystals, reduce hull trade-in value, and can be sold to collector events. Morgan's reactor is offered to sufficiently notorious, experienced commanders; deliver the unstable cargo to Nix before its meltdown to earn Morgan's laser. The quest log shows remaining safe warps. Patrols can confiscate the reactor. Mantis contacts, quest bosses, named captains and the Marie Celeste use their original gameplay rules and original-to-this-port art.

## Original bug fixes

V1 is a faithful corrected edition of Space Trader 1.2.2. Fix reproducible logic errors, not subjective balance quirks. Original economy formulas, equipment, rewards and difficulty remain the reference. See [original bug audit and deliberate corrections](docs/ORIGINAL_BUG_FIXES.md).

To dispose of cargo at a port, select a good on the market's SELL tab and press SELECT; choose the amount and confirm with A. Disposal costs 5 × (difficulty + 1) credits per unit, even when no local sale quote exists. B cancels without discarding.

After defeating an enemy with recoverable cargo, choose JETTISON CARGO, select a commodity with LEFT/RIGHT, and confirm the amount. This is free but carries the original chance of being caught littering. It lets you make space before salvaging the wreck.

The original Space Monster mission at Acamar and Dragonfly investigation through Baratas, Melina, Regulas and Zalkon are playable. Defeat the monster for 15,000 credits; defeat the Dragonfly and claim its Lightning Shield with a free shield slot. Dedicated original-to-this-port encounter sprites distinguish both bosses.

The Scarab mission appears for experienced commanders, and its stolen ship attacks when emerging from a reserved wormhole. Only Pulse and Morgan's lasers can damage it. Destroy it and claim a +50 hull-strength upgrade for your current ship; selling or losing the hull removes the upgrade.

Dr. Fehler's experiment offers a one-use Portable Singularity if stopped at Daled before the deadline. In the Galaxy Map, SELECT toggles singularity mode when available; UP/DOWN select any other world, LEFT/RIGHT skip ten eligible destinations, A opens the explicit free-jump confirmation and B cancels. Failure causes temporary space-time disruptions.

All six original very rare encounter types are available after day ten. Captains can exchange specific equipment for skills; mysterious tonic bottles affect skills; the Marie Celeste may be looted at the risk of customs. These encounters happen at most once per career and survive power cycling.

Surrendering to pirates with an empty hold incurs a ransom of 5% of net worth (500–25,000 credits); an unpaid balance becomes debt. Otherwise pirates steal cargo only up to their available hold capacity.

On the warp confirmation screen, SELECT opens destination standard-price estimates; A toggles estimated differences versus current buy prices and B returns. These are the original average prices, not guaranteed future sale quotes. Unvisited planets' special resources are hidden.

See also the [source parity and acceptance evidence](docs/V1_PARITY_AUDIT.md).

The quest log shows six missions per page, preserving their details, deadlines and pending rewards. UP/DOWN change pages, B returns to the previous menu, and reopening starts at page one.
