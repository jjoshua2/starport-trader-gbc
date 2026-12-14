# Market Buy/Sell: use the same circular action footer as Profit and Quantity

**Priority:** P3 · visual / button consistency. **Current source:** `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Observed problem

The shipping Market Buy and Sell lists still show literal `A: Quantity` on row 16 while circular B Back sits alone on row 17. Holding Select on Sell changes to Profit, which has paired circular A Sell / B Back on row 17. The common Quantity panel also uses paired canonical caps. Switching between closely related commerce pages therefore changes button shape, action-row placement and typography for no gameplay reason.

This is a small concrete consistency gap, not a broken trade or a request to replace the entire market layout. Dense `SEL:Dump Hold:Profit` is intentional and can remain.

## Reproduction and evidence

1. Load the current ordinary ROM with `--market-profit-terminal` (the fixture name does not enable the experimental terminal renderer).
2. Open MARKET. Observe literal A Quantity on row 16 and circular B Back on row 17.
3. Right to Sell: the split footer remains.
4. Hold Select for Profit: both actions now use the circular row 17 footer.
5. Return and press A on a tradable good: Quantity also uses the common paired footer.

- Comparison: `finding-03-market-footer.png`.
- Native: `final-states/market/01-buy.png`, `02-sell.png`; `panels/profit/profit-water.png`; `panels/quantity/trade-panel-buy-05.png`.

## Source anchors

- `src/trade_render.c:183–216`: legacy full/partial market footer publishes literal `A: Quantity` in row 16.
- `src/main_render.c:446–458`: shipping legacy market path draws only circular B Back.
- `src/market_profit_ui.c:73–79,140`: Profit owns its paired circular footer.
- `src/main_render.c:269–279`: complete terminal replacement is behind `ST_MARKET_TERMINAL_PREVIEW`; enabling that experimental layout is unnecessary for this fix.
- `docs/SCREEN_COVERAGE.md:116` currently describes paired/action-specific Market controls more broadly than the shipping legacy path; align its wording with the final approved semantics.

## Acceptance

- Show canonical circular A Quantity on the left and B Back on the right of row 17 for an available ordinary Buy/Sell row. Preserve the accurate intermediate action: first A opens quantity editing and must not be relabeled Buy/Sell as though it immediately commits.
- Keep row 16 for actual availability/status text; hide the A action when no legal quantity exists. Preserve ten goods, event/credit-cap cues, prices, stock/owned columns, selected name and dense secondary-key hints.
- Preserve tap/held Select, tab/cursor behavior, quantity cancellation, profit toggle, full game/RNG/SRAM invariance while browsing, and existing incremental-render/cadence guarantees.
- Reuse approved cap shape/spacing/palette only within correct tile ownership. Do not enable the experimental whole-terminal renderer merely to change this footer.
- Verify native ordinary and integrated Buy, Sell, Profit, available/unavailable/event states and Quantity return paths, including cursor/footer-only updates.
