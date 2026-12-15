# Frontier • The Broken Relay

## Starting a charter

Use the default game cartridge. Each new player starts in Classic.
Win at Utopia to unlock **New Game+** in that player slot. Press Start on
the result, or open the Career Menu and use Start (New Game) or Select
(Commander). All three paths offer the same choice.

- **Classic** keeps the original rules and 20 points.
- **New Game+** opens on **Frontier** with Pathfinder ready for the first
  expedition. Left or Right toggles Frontier. Select opens the charter list.
  Use Up and Down to compare missions, A to choose, or B to cancel.

Down goes to Pilot and Up goes to Level. Allocate at least 20 points.
A or Start reviews your setup. Confirm any unused points and replacement
of an existing career. Back returns to the previous step without writing
a new save.

The same starting ship, 1,000 credits, earned budget and 25-point ceiling
apply. The five original difficulty levels are supported. Silent Cargo
sets Police State. Other charters use ordinary rules. Hard+, Impossible+
and selectable scenarios turn Frontier off. To re-enable it, set Rule to
Standard, then switch Frontier on. A 20-point Standard run with Frontier
off still qualifies for Classic scoring.

| Charter | Opens after | Required evidence | First clear |
| --- | --- | --- | --- |
| Pathfinder | First moon | Survey Vale, obtain consent, negotiate at Spire | Survey array license |
| Lifeline | First moon | Seal three food at Vale, rescue Ember, land survivors at Haven and deliver food at Cairn | Rescue cradle license |
| Silent Cargo | One distinct charter | Collect a marked crystal and deliver it through the Police State inspection | Salvage rig license |
| Frontier Shield | Two distinct charters | Identify the raider and defeat the named cutter | Shield pennant |

Setup suggests the first available unfinished contract. A repeated clear
can improve the charter's career score or add a second policy outcome.
Only the first clear of each charter counts toward opening new content.
Starting another captain resets standing, stock, relationships and jobs.

## The crossing

A lost crew sends an unknown signal. B returns to the dock, Port Report or
Quest Log, depending on where you opened the signal. Return to
the starting port and press **Select, Down** whenever you are ready.
The race starts when you confirm the trace. Two jumps are safe. The third
loses the claim. Press **A** on the located
signal to see the destination on the galaxy map, an ordinary
reachable neighbor of the starting port. Fly there and use **Select, Down**
from port or **Start** in the Quest Log. Publishing gives Free Captains
standing. Reaching the claim in two jumps and publishing also secures
cooperation on the peaceful routes. Reserving the claim favors the
League. A Pathfinder who reserves it must return to Vale for consent
after restoring the relay. Losing the race gives the Shield rival a
90-point cutter instead of 75.

Finish a running legacy assignment and clear Wild, tribbles or a live
reactor before crossing. Relay ferries cover fuel and operating costs.
Each trip costs a day and a voyage and advances world stock, story timers
and expedition deadlines. A rejected destination or menu input costs
nothing. The same ship, cargo, cost basis, credits and damage travel
with the captain. Only the original 120 systems count for Cartographer.

## Beyond the gate

Left and Right switch between Mission, Map, Market, Jobs, Yard and News.
Up and Down select a row. A acts, B cancels or returns to Mission.
B on a sector mission opens the map except during a duel. On the map, A
flies immediately on an ordinary route. A guaranteed Silent Cargo seizure
requires a second A to proceed. B cancels without consuming a jump.

In Market, hold Up or Down to browse. Select switches between buying and
selling. A trades one unit. Tap Start for quantity, then adjust by one
with Up or Down or by five with Right or Left. Select toggles between
one and the maximum. A trades the displayed amount and B cancels.
Hold Start to save and return to the title.

Sealing food at Vale reserves three units for Lifeline. You can sell
surplus food. Delivering at Cairn consumes the three units. If the
charter fails, they become ordinary cargo again.

On Mission, move Up or Down to check each choice. If A Accept is missing,
the line above the tabs tells you what you need. For example, at Vale
you can survey the ridge without fitting the optional array. B opens
the sector map from Mission.

At Haven, return home freely or commit to cut the connection. Commitment
reveals Vale, Cairn and Ember. The medicine embargo, or ore blockade on
Shield, immediately changes what these ports can export. A League water
shipment reopens Cairn's exports early. Repairing the relay earns Warden
support. Salvaging it earns League support and 300 credits. Both restore
the gate, lift restrictions and reveal Spire. An agreement or victory
there opens Dawn. Its relief depot halves medicine prices, while its
trade hub halves machinery prices. An ally discounts Dawn purchases.

**Ember falls on jump eight.** Reach the settlement by jump seven. The
last ferry to Cairn can carry survivors in four free bays or recover a
450-credit kit. Lifeline requires the rescue. At Haven the crew disembark.
The settlement stays on the chart after closure and loses its market.
On Silent Cargo, pass through Ember before approaching Cairn or fit the
Smuggler's hold. An unprotected direct shipment is seized.

On Shield, take a working laser. Spire offers hull service. The cutter
fires back for 14 damage, or 28 on its announced broadside. Guard halves
your shot, rounded up, and limits the return hit to seven. Shields absorb
damage before hull. A retreat or disabled hull fails the charter. The
rival stays dead after victory.

If the charter fails before reconnection, patch the exit at Cairn and
fly home through Haven. On News, press Down to select withdrawal, A to review and
A again to abandon. B cancels the prompt and clears the selection. A
failed charter can be retried on a new career. At Dawn, either keep
sailing or end the career immediately. Completion is saved when setting
policy. The terminal result is separate from that completion.

## Jobs and fittings

Accept one job at Haven after commitment. Deliver two water to Cairn
for 240 credits, or survey Vale and report at Cairn for 180. File within
five jumps. The fifth landing still counts. Cancel on Jobs to leave
without pay. Finish or cancel active work before returning home. The
survey sponsor alternates between the Wardens and Free Captains every
three voyages. The accepted sponsor stays fixed. Each delivery or report
earns one standing up to three. At level two the League discounts
purchases by 5%, Wardens cover Spire repairs, and Free Captains will
consider an alliance.

Buy licensed equipment at Haven with an empty gadget slot and no debt.
The array costs 800 credits and a deep scan allows an alliance without
Free standing. The 900-credit cradle uses two bays permanently while
installed and needs one more bay for passengers. The 1,200-credit rig
opens a one-time 150-credit relay operation paying 650. A starter Gnat
can carry only one fitting. Sell at a home equipment terminal or choose
which category to retain when trading hulls. Excess items go with the
old hull. Ship loss removes installed fittings. Licenses survive.

## Records and checks

The selected player keeps attempt and clear masks, two policy outcomes
per charter, a sector discovery mask and one best terminal score per
charter. A Frontier run never writes the Classic or scenario leaderboards
or ordinary personal bests. Existing exploration and event badges remain
available. Original victory badges, including The Purist, are excluded.
Only an actual later moon victory advances the starting budget.

Run the following from the repository root with GBDK and PyBoy installed.
The fixture supplies an eligible family slot. The test then uses button
input, checks the other three banks and writes captures to
`build/frontier/`.

```sh
make -j4 build/test_frontier build/test_achievement_sram
build/test_frontier
build/test_achievement_sram
make build/achievement-core-review.gbc
python scripts/emulator_achievement_core.py build/achievement-core-review.gbc build/legacy-fixture.ram
make
python scripts/emulator_frontier.py build/starport-trader-preview.gbc build/legacy-fixture.ram
```
