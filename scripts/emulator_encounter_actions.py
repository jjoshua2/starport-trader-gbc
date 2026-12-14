#!/usr/bin/env python3
"""ROM encounter action matrix: inspect, bribe, surrender, orbital trade.

Default CI uses independent production-SRAM fixtures; the old seeded
long route is available via --route-stress for diagnostics.

The host tests cover these contact actions, but only the ROM proves the
menu wiring: the options offered, the prices shown, and the resulting
credits/cargo changes after real controller input. Encounters are rolled
per warp, so the script voyages until each action has been performed once
(police inspect on a clean ship, pirate surrender with cargo aboard, one
orbital trade, and a police bribe with contraband aboard in a system that
bans it). State is read from screen text.

Two facts about the ROM shape the script. First, a warp can produce
several contacts in a row: after one contact ends, `st_game_encounter_next`
rolls the route's remaining ticks and may open another contact before the
hub appears. So after every action the script settles the whole route
(`settle_route`) instead of assuming the hub is next. Second, each route
is accounted exactly: the expected (credits, hold) is tracked through
every action on the route and asserted against the hub state when the
route settles, so a wrong price, a seized cargo, or a stray fine fails
the run instead of passing silently.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from pyboy import PyBoy
from emulator_interrupted_save import cartridge
from emulator_defeat_test import screen_lines, read_hub_fuel, graphical_footer, encounter_confirmation

SAVE_SETTLE = 520
OUT = Path("build/smoke")

# Encounter screen layout (src/main.c, PAGE_ENCOUNTER draw).
NOTICE_ROW = 12
OPTIONS_START = 13
OPTIONS_END = 17  # exclusive; up to 4 options on rows 13-16


def boot(rom):
    emulator = PyBoy(str(rom), window="null", sound_emulated=False, fast_mode=True)
    emulator.set_emulation_speed(0)
    emulator.tick(420)
    return emulator


def press(emulator, button, settle=80):
    emulator.button_press(button)
    emulator.tick(2)
    emulator.button_release(button)
    emulator.tick(settle)


def shot(emulator, name):
    emulator.screen.image.save(OUT / name)


def open_hub_option(emulator, label):
    for _ in range(6):
        if f"> {label}" in screen_lines(emulator):
            press(emulator, "a", 240)
            return
        press(emulator, "down", 80)
    raise AssertionError(f"Spaceport menu selection {label!r} missing: {screen_lines(emulator)}")


def hub_state(emulator):
    """(credits, hold_used) from the hub screen, or None if not on the hub."""
    rows = screen_lines(emulator)
    credits = hold = None
    for row in rows:
        match = re.search(r"Credits: (\d+)", row)
        if match:
            credits = int(match.group(1))
        match = re.search(r"(\d+)/(\d+) bays", row)
        if match:
            hold = int(match.group(1))
    if credits is None or hold is None:
        return None
    return credits, hold


def wait_hub(emulator, tries=40):
    for _ in range(tries):
        state = hub_state(emulator)
        if state is not None:
            return state
        emulator.tick(500)
    raise AssertionError(f"Hub never rendered: {screen_lines(emulator)}")


def back_to_hub(emulator, presses=3):
    """Press B until the hub is showing. Only from market/trade/bank screens."""
    for _ in range(presses):
        if hub_state(emulator) is not None:
            return wait_hub(emulator)
        press(emulator, "b", 120)
    return wait_hub(emulator)


def wait_encounter_or_hub(emulator, tries=40):
    """After a warp: return ("encounter", kind), ("hub", state) or ("ending", None)."""
    for _ in range(tries):
        rows = screen_lines(emulator)
        if "SPACE ENCOUNTER" in rows:
            if "PIRATE SHIP" in rows:
                return "encounter", "PIRATE"
            if "POLICE PATROL" in rows:
                return "encounter", "POLICE"
            if "TRADING VESSEL" in rows:
                return "encounter", "TRADER"
            raise AssertionError(f"Encounter with unknown kind: {rows}")
        if "SHIP DESTROYED" in rows:
            return "ending", None
        state = hub_state(emulator)
        if state is not None:
            return "hub", state
        emulator.tick(500)
    raise AssertionError(f"Warp never resolved: {screen_lines(emulator)}")


def encounter_options(emulator):
    """[(name, selected)] for the options on rows 13-16 of the encounter screen."""
    rows = screen_lines(emulator)
    options = []
    for row in rows[OPTIONS_START:OPTIONS_END]:
        text = row.strip()
        if not text:
            continue
        if text.startswith("> "):
            options.append((text[2:], True))
        else:
            options.append((text, False))
    return options


def notice_in(rows):
    for row in rows:
        for notice in (
            "Inspection cleared",
            "Cargo confiscated",
            "Patrol let you pass",
            "Cargo surrendered",
            "Cargo transferred",
        ):
            if notice in row:
                return notice
    return None


def press_a_confirm(emulator, notice=None, tries=3):
    """Press A on the encounter screen and confirm it registered.

    If `notice` is given, poll for that text anywhere on screen (it shows on
    the encounter screen's row 12, and on the hub's row 6 once the route
    ends). Otherwise confirm by the encounter screen going away or the rows
    changing. Retries the press if nothing confirms it, so a lost press
    cannot silently skip an action. Returns the rows after a confirmed press.
    """
    before = screen_lines(emulator)
    for _ in range(tries):
        press(emulator, "a", 180)
        for _ in range(10):
            rows = screen_lines(emulator)
            if encounter_confirmation(emulator):
                # The original bribe flow asks before spending credits.
                break
            if notice and any(notice in row for row in rows):
                return rows
            if "SPACE ENCOUNTER" not in rows:
                return rows
            if rows != before:
                return rows
            emulator.tick(60)
    raise AssertionError(f"A press did not register (notice {notice!r}): {before}")


def select_option(emulator, name, notice=None):
    """Move the encounter cursor onto `name` and press A. Returns the rows
    after the press.

    If `notice` is given, the press is confirmed against that notice text
    (retried if it did not register). Without a notice, the press is fired
    once and the caller re-polls: a lost press just means the same encounter
    is handled again, and requiring a screen change here would false-fail
    when the next contact looks identical (e.g. another PASS-only trader).
    """
    for _ in range(5):
        options = encounter_options(emulator)
        names = [option[0] for option in options]
        if name not in names:
            raise AssertionError(f"Option {name!r} not offered (have {names}): {screen_lines(emulator)}")
        selected = [option[1] for option in options].index(True)
        target = names.index(name)
        if selected == target:
            if notice is not None:
                return press_a_confirm(emulator, notice=notice)
            press(emulator, "a", SAVE_SETTLE)
            return screen_lines(emulator)
        press(emulator, "down" if target > selected else "up", 80)
    raise AssertionError(f"Could not select {name!r}: {screen_lines(emulator)}")


def market_credits(rows):
    """Credits from the market screen (row 2: 'BUY  Cr:1000' -- print_credits
    appends the number with no space after 'Cr:')."""
    match = re.search(r"Cr:\s*(\d+)", rows[2])
    assert match, f"Market credits missing: {rows}"
    return int(match.group(1))


def buy_units(emulator, good_name, count):
    """Buy up to `count` units of a good at the market, one at a time.

    Returns (bought, hub_state). Stops early if the good is unquotable or
    out of stock here (the caller retries elsewhere). Asserts the per-unit
    price is charged exactly for every unit actually bought.
    """
    open_hub_option(emulator, "MARKET")
    set_market_tab(emulator, sell=False)
    bought = 0
    for _ in range(count):
        for _ in range(10):
            if screen_lines(emulator)[14] == good_name:
                break
            press(emulator, "down", 80)
        else:
            raise AssertionError(f"Market selection never reached {good_name!r}: {screen_lines(emulator)}")
        rows = screen_lines(emulator)
        if "No local quote" in rows[16]:
            break
        before = market_credits(rows)
        press(emulator, "a", 120)  # Quantity screen.
        rows = screen_lines(emulator)
        if not rows[3].startswith(f"Buy: {good_name}"):
            break  # No stock: A did nothing, still on the market.
        match = re.match(r"^Price: (\d+)", rows[5])
        assert match, f"Buy price missing: {rows}"
        price = int(match.group(1))
        match = re.match(r"^(?:Available|Stock): (\d+)", rows[7])
        assert match, f"Buy availability missing: {rows}"
        assert int(match.group(1)) > 0, f"{good_name} shows Available 0: {rows}"
        press(emulator, "a", 120)  # Confirm one unit.
        bought += 1
        after_rows = screen_lines(emulator)
        assert "BUY" in after_rows[2], f"Not back on the market: {after_rows}"
        after = market_credits(after_rows)
        assert after == before - price, f"Market buy mis-charged: {before} - {price} != {after}"
    return bought, back_to_hub(emulator)


def set_market_tab(emulator, sell):
    """Set the market to the BUY (sell=False) or SELL (sell=True) tab.
    LEFT/RIGHT toggles the tab; the tab persists, so always set it
    explicitly before a buy or a sell."""
    for _ in range(2):
        if screen_lines(emulator)[2].startswith("SELL" if sell else "BUY"):
            return
        press(emulator, "left", 80)
    raise AssertionError(
        f"Could not set market tab to {'SELL' if sell else 'BUY'}: {screen_lines(emulator)}"
    )


def sell_units(emulator, good_name, count):
    """Sell up to `count` units of a good at the market, in one trade.
    Returns (sold, hub_state). Leaves the market on the BUY tab."""
    open_hub_option(emulator, "MARKET")
    set_market_tab(emulator, sell=True)
    for _ in range(10):
        if screen_lines(emulator)[14] == good_name:
            break
        press(emulator, "down", 80)
    else:
        raise AssertionError(f"Market selection never reached {good_name!r}: {screen_lines(emulator)}")
    rows = screen_lines(emulator)
    if "No local quote" in rows[16]:
        set_market_tab(emulator, sell=False)
        return 0, back_to_hub(emulator)
    before = market_credits(rows)
    press(emulator, "a", 120)  # Quantity screen.
    rows = screen_lines(emulator)
    if not rows[3].startswith(f"Sell: {good_name}"):
        set_market_tab(emulator, sell=False)
        return 0, back_to_hub(emulator)
    match = re.match(r"^Price: (\d+)", rows[5])
    assert match, f"Sell price missing: {rows}"
    price = int(match.group(1))
    match = re.match(r"^Owned: (\d+)", rows[6])
    assert match, f"Sell owned missing: {rows}"
    owned = int(match.group(1))
    match = re.match(r"^Quantity: (\d+) / (\d+)", rows[10])
    assert match, f"Sell quantity missing: {rows}"
    maxq = int(match.group(2))
    target = min(count, owned, maxq)
    if target <= 0:
        press(emulator, "b", 120)
        set_market_tab(emulator, sell=False)
        return 0, back_to_hub(emulator)
    for _ in range(target - 1):
        press(emulator, "up", 80)
    rows = screen_lines(emulator)
    match = re.match(r"^Quantity: (\d+) / (\d+)", rows[10])
    assert match and int(match.group(1)) == target, f"Quantity not set to {target}: {rows}"
    press(emulator, "a", SAVE_SETTLE)  # Confirm the sale.
    after_rows = screen_lines(emulator)
    assert "SELL" in after_rows[2], f"Not back on the market: {after_rows}"
    after = market_credits(after_rows)
    assert after == before + target * price, (
        f"Market sell mis-credited: {before} + {target}*{price} != {after}"
    )
    print(f"PASS: sold {target}x {good_name} at {price} cr (credits {before} -> {after})", flush=True)
    set_market_tab(emulator, sell=False)
    return target, back_to_hub(emulator)


def select_shipyard_action(emulator, label):
    """Move the shipyard cursor onto `label` and press A.

    The shipyard cursor (`ship_menu`) persists between visits, so the
    cursor is never assumed to start on FILL FUEL; navigate to the label
    explicitly. Items are listed at rows 8+ as ">ITEM" (no space).
    """
    for _ in range(6):
        for row in screen_lines(emulator)[8:14]:
            if row == f">{label}":
                press(emulator, "a", 120)
                while screen_lines(emulator)[3]=="FLIGHT TIP":
                    press(emulator,"b",120)
                return
        press(emulator, "down", 80)
    raise AssertionError(f"Shipyard action {label} not found: {screen_lines(emulator)}")


def refuel(emulator):
    open_hub_option(emulator, "SHIPYARD")
    select_shipyard_action(emulator, "FILL FUEL")
    select_shipyard_action(emulator, "REPAIR HULL")
    press(emulator, "b", 120)
    state = wait_hub(emulator)
    assert read_hub_fuel(emulator)=="14/14", screen_lines(emulator)
    return state


def warp(emulator, want=None, max_targets=40, skip=0):
    """Confirm one voyage. `want(tech, govt)` picks the destination; None
    takes the first non-wormhole target. `skip` moves that many targets
    forward on the map before choosing (used for random hops that explore
    the galaxy instead of always taking the same nearest system). Returns
    True if a voyage was confirmed, False if no matching target is in range
    (the screen is left on the warp screen; the caller backs out). The
    target list wraps, so scanning covers every reachable system: False
    means genuinely none matches from here, and the caller must hop
    elsewhere first."""
    open_hub_option(emulator, "GALAXY MAP")
    for _ in range(skip):
        press(emulator, "down", 80)
    press(emulator, "a", 240)  # Warp confirmation for the current target.
    for _ in range(max_targets):
        rows = screen_lines(emulator)
        match = re.match(r"Tech (\d+)  Govt (\d+)", rows[6])
        assert match, f"Warp screen did not show tech/govt: {rows}"
        tech = int(match.group(1))
        govt = rows[7].strip()
        wormhole = rows[11].startswith("Wormhole:")
        if (want is None or want(tech, govt)) and not wormhole:
            break
        press(emulator, "b", 80)  # Back to the map.
        press(emulator, "down", 80)  # Next reachable target.
        press(emulator, "a", 240)
    else:
        return False
    press(emulator, "a", 900)  # Confirm the voyage.
    for _ in range(20):
        if not screen_lines(emulator)[3].startswith("Target:"):
            return True  # Left the warp screen: travel started.
        emulator.tick(60)
    raise AssertionError(f"Travel did not start (debt limit / no funds?): {screen_lines(emulator)}")


def warp_to_display(emulator, disp, allow_wormhole=False):
    """Confirm one voyage to the system shown as "World <disp> / 120".

    The ROM's galaxy is deterministic for a fixed input timing (the new-game
    seed is `ticks ^ 0xBEEF1234` and this script's boot is fixed), so a
    display number names one exact world every run. Scans the reachable
    targets on the map until the warp screen shows it, then confirms.
    Returns (True, wormhole_fee) on success, (False, 0) when the world is
    not reachable from here (the screen is left on the warp screen; the
    caller backs out). The wormhole fee is read off the warp screen
    ("Wormhole: N cr") instead of assumed.
    """
    open_hub_option(emulator, "GALAXY MAP")
    visited = set()
    for _ in range(40):
        press(emulator, "a", 240)  # Warp screen for the current target.
        rows = screen_lines(emulator)
        world_match = re.match(r"World (\d+) / 120", rows[5])
        assert world_match, f"Warp screen incomplete: {rows}"
        world = int(world_match.group(1))
        if world in visited:
            press(emulator, "b", 80)  # Back to the map; full cycle done.
            return False, 0
        visited.add(world)
        wormhole = rows[11].startswith("Wormhole:")
        if world == disp and (allow_wormhole or not wormhole):
            fee = 0
            if wormhole:
                fee_match = re.match(r"Wormhole: (\d+) cr", rows[11])
                assert fee_match, f"Wormhole fee missing: {rows}"
                fee = int(fee_match.group(1))
            press(emulator, "a", 900)  # Confirm the voyage.
            for _ in range(20):
                if not screen_lines(emulator)[3].startswith("Target:"):
                    return True, fee  # Left the warp screen: travel started.
                emulator.tick(60)
            raise AssertionError(
                f"Travel did not start (debt limit / no funds?): {screen_lines(emulator)}"
            )
        press(emulator, "b", 80)  # Back to the map.
        press(emulator, "down", 80)  # Next reachable target.
    return False, 0


def voyage_to_display(emulator, disp, handle, exp, ledger, allow_wormhole=False):
    """Refuel, warp to a named world, and settle the route.

    Like `voyage`, but the destination is a display number (see
    `warp_to_display`). Accounts the debt interest and, for a wormhole leg,
    the wormhole fee read off the warp screen.
    """
    state = refuel(emulator)
    exp["credits"] = state[0]
    exp["hold"] = state[1]
    ok, fee = warp_to_display(emulator, disp, allow_wormhole=allow_wormhole)
    if not ok:
        raise AssertionError(f"World {disp} not reachable from here")
    if fee:
        assert exp["credits"] >= fee, (
            f"Cannot pay wormhole fee {fee} with {exp['credits']} credits"
        )
        exp["credits"] -= fee
    debt = ledger["debt"]
    if debt:
        interest = max(debt // 10, 1)
        if exp["credits"] > interest:
            exp["credits"] -= interest
        else:
            ledger["debt"] += interest - exp["credits"]
            exp["credits"] = 0
    state = settle_route(emulator, handle)
    assert state == (exp["credits"], exp["hold"]), (
        f"Route changed state unexpectedly: expected "
        f"({exp['credits']}, {exp['hold']}), got {state}"
    )
    return state


def settle_route(emulator, handle, max_contacts=25):
    """Resolve contacts until the hub appears.

    `handle(kind)` performs one action on the open encounter. A route can
    produce several contacts in a row, so this loops until the hub (or the
    ship is destroyed). Returns the hub state.
    """
    for _ in range(max_contacts):
        kind, outcome = wait_encounter_or_hub(emulator)
        if kind == "hub":
            return outcome
        if kind == "ending":
            raise AssertionError("Ship destroyed during the action matrix")
        handle(outcome)
    raise AssertionError("Route did not settle after many contacts")


def voyage(emulator, want, handle, exp, ledger, skip=0):
    """Refuel, warp (optionally to a matching system), and settle the route.

    `exp` is a dict the handler updates with the expected (credits, hold)
    as actions are performed; it is seeded here from the post-refuel hub
    state and asserted against the hub state when the route settles.
    `ledger` tracks the outstanding debt: every successful warp charges
    debt interest (debt/10, minimum 1 when debt > 0; see st_bank_interest),
    deducted from credits here, with any shortfall added to the debt.
    Returns the hub state.
    """
    state = refuel(emulator)
    exp["credits"] = state[0]
    exp["hold"] = state[1]
    ok = warp(emulator, want, skip=skip)
    if not ok:
        raise AssertionError("No matching warp target found")
    debt = ledger["debt"]
    if debt:
        interest = max(debt // 10, 1)
        if exp["credits"] > interest:
            exp["credits"] -= interest
        else:
            ledger["debt"] += interest - exp["credits"]
            exp["credits"] = 0
    state = settle_route(emulator, handle)
    assert state == (exp["credits"], exp["hold"]), (
        f"Route changed state unexpectedly: expected "
        f"({exp['credits']}, {exp['hold']}), got {state}"
    )
    return state


def end_encounter_flee(emulator):
    """Press B once to attempt a flee. Returns nothing; the caller re-polls
    to see what comes next. A failed flee leaves the same encounter open
    (flee again); a successful flee ends the contact -- and the route may
    immediately open another contact, which the caller dispatches normally
    instead of this function waiting for the hub."""
    press(emulator, "b", SAVE_SETTLE)


def safe_handle(emulator, kind):
    """Resolve any encounter without changing credits/cargo. Only valid on a
    clean ship with no contraband aboard (police inspect clears it)."""
    if kind == "POLICE":
        select_option(emulator, "ALLOW INSPECTION", notice="Inspection cleared")
    elif kind == "PIRATE":
        end_encounter_flee(emulator)
    else:
        select_option(emulator, "PASS")


def do_inspect(emulator):
    """Police inspect on a clean ship: the notice confirms it cleared."""
    rows = select_option(emulator, "ALLOW INSPECTION")
    assert "Inspection cleared" in rows, rows
    shot(emulator, "enc-inspect.png")
    print("PASS: police inspection cleared", flush=True)


def do_surrender(emulator):
    """Pirate surrender: the notice confirms the cargo was surrendered."""
    rows = select_option(emulator, "SURRENDER CARGO", notice="Cargo surrendered")
    assert notice_in(rows) == "Cargo surrendered", rows
    shot(emulator, "enc-surrender.png")
    print("PASS: pirate surrender (cargo surrendered)", flush=True)


def open_orbital_quantity(emulator, quantity=1):
    """Open the actual quoted buy/sell dialog, without accepting it."""
    options = encounter_options(emulator)
    names = [option[0] for option in options]
    trade = next((name for name in ("BUY CARGO", "SELL CARGO") if name in names), None)
    assert trade is not None, f"No orbital trade offered: {names}"
    # Navigate onto the trade option without confirming, to read the offer.
    for _ in range(5):
        options = encounter_options(emulator)
        names = [option[0] for option in options]
        selected = [option[1] for option in options].index(True)
        if names[selected] == trade:
            break
        press(emulator, "down", 80)
    else:
        raise AssertionError(f"Could not select {trade}: {screen_lines(emulator)}")
    rows = screen_lines(emulator)
    match = re.match(r"(\d+) cr / unit", rows[10])
    assert match, f"Trade option did not show a price: {rows}"
    price = int(match.group(1))
    good = rows[11].split(" < >")[0].strip()
    assert good, rows
    assert price > 0, f"Trade offered at price 0 for {good}: {rows}"
    direction = "BUY" if trade == "BUY CARGO" else "SELL"
    press(emulator, "a", 240)
    rows = screen_lines(emulator)
    assert rows[10].startswith(f"Quantity: {quantity} / "), rows
    return direction, price, good


def do_trade(emulator):
    """Accept one unit; the caller accounts the exact credits/hold delta."""
    direction, price, good = open_orbital_quantity(emulator)
    rows = press_a_confirm(emulator, notice="Cargo transferred")
    assert notice_in(rows) == "Cargo transferred", rows
    shot(emulator, "enc-trade.png")
    print(f"PASS: orbital trade {direction.lower()} of {good} at {price} cr/unit", flush=True)
    return direction, price, good


def do_bribe(emulator):
    """Police bribe with contraband aboard. Returns the exact bribe cost."""
    options = encounter_options(emulator)
    names = [option[0] for option in options]
    assert "OFFER BRIBE" in names, f"Bribe not offered: {names} {screen_lines(emulator)}"
    for _ in range(5):
        options = encounter_options(emulator)
        names = [option[0] for option in options]
        selected = [option[1] for option in options].index(True)
        if names[selected] == "OFFER BRIBE":
            break
        press(emulator, "down", 80)
    else:
        raise AssertionError(f"Could not select OFFER BRIBE: {screen_lines(emulator)}")
    rows = screen_lines(emulator)
    match = re.match(r"^Cost: (\d+) cr", rows[11])
    assert match, f"Bribe option did not show a cost: {rows}"
    cost = int(match.group(1))
    assert cost > 0, f"Bribe cost is 0: {rows}"
    rows = press_a_confirm(emulator, notice="Patrol let you pass")
    assert notice_in(rows) == "Patrol let you pass", rows
    shot(emulator, "enc-bribe.png")
    print(f"PASS: police bribe cost exactly {cost} credits", flush=True)
    return cost


def ensure_cargo(emulator, state, ledger, good_name, count, attempts=4):
    """Buy `count` units of a good, warping to other worlds if needed.
    Returns the hub state. Raises if it cannot be bought anywhere."""
    total = 0
    for _ in range(attempts):
        bought, state = buy_units(emulator, good_name, count - total)
        total += bought
        if total >= count:
            return state
        exp = {}
        state = voyage(emulator, None, lambda kind: safe_handle(emulator, kind), exp, ledger)
    raise AssertionError(f"Could not buy {count}x {good_name} in {attempts} attempts")


def try_buy_blaster(emulator, state):
    """Try to buy one blaster at this world's market.

    Returns ("bought", state), ("unavailable", state) if no blasters are
    quotable/stocked here, or ("unaffordable", state) if the price exceeds
    the current credits. Always ends back on the hub.
    """
    open_hub_option(emulator, "MARKET")
    set_market_tab(emulator, sell=False)
    for _ in range(10):
        if screen_lines(emulator)[14] == "Blasters":
            break
        press(emulator, "down", 80)
    else:
        raise AssertionError("Blasters not found on the market")
    rows = screen_lines(emulator)
    if "No local quote" in rows[16]:
        return "unavailable", back_to_hub(emulator)
    press(emulator, "a", 120)
    rows = screen_lines(emulator)
    if not rows[3].startswith("Buy: Blasters"):
        return "unavailable", back_to_hub(emulator)
    assert rows[4] == "Patrol seizure risk", rows
    shot(emulator, "market-controlled-cargo-guidance.png")
    match = re.match(r"^Price: (\d+)", rows[5])
    assert match, f"Blaster price missing: {rows}"
    price = int(match.group(1))
    match = re.match(r"^(?:Available|Stock): (\d+)", rows[7])
    assert match, f"Blaster availability missing: {rows}"
    if price == 0 or int(match.group(1)) == 0:
        return "unavailable", back_to_hub(emulator)
    if state[0] < price:
        return "unaffordable", back_to_hub(emulator)
    press(emulator, "a", SAVE_SETTLE)  # Buy one blaster.
    after = back_to_hub(emulator)
    assert after[0] == state[0] - price, \
        f"Blaster buy mis-charged: {state[0]} - {price} != {after[0]}"
    print(f"PASS: bought a blaster at {price} cr (credits {state[0]} -> {after[0]})", flush=True)
    return "bought", after


def route_stress(build_rom):
    OUT.mkdir(parents=True, exist_ok=True)
    done = {"inspect": False, "surrender": False, "trade": False, "bribe": False}
    exp = {"credits": 0, "hold": 0}
    ledger = {"debt": 0}
    cargo = {}  # good -> units owned, tracked alongside exp
    with TemporaryDirectory(prefix="starport-encounter-actions-") as temp:
        rom = Path(temp) / "encounter-actions.gbc"
        shutil.copyfile(build_rom, rom)
        emulator = boot(rom)
        # New game with default difficulty (Normal). No save exists in the
        # fresh temp dir, so START goes straight to a new career.
        press(emulator, "start", 240)
        state = wait_hub(emulator, tries=80)
        assert state == (1000, 0), f"New game did not start at 1000 credits, empty hold: {state}"
        print("PASS: new game started at Relva, 1000 credits", flush=True)

        # Bribe run FIRST, on the deterministic route from Relva. The ROM's
        # galaxy is fixed for this script's boot (new-game seed
        # `ticks ^ 0xBEEF1234`, ticks=330): start world Relva (display 84),
        # nearest Pacifist system Umberlee (display 109), reached via
        # Mintaka (63) - wormhole - Endor (26) - Draylon (24). The blaster
        # is bought at Iralius (40), the cheapest blaster on the route
        # (std 578), reached from Endor. No borrowing: debt interest is
        # charged per warp, so the run is funded from the starting 1000.
        def bribe_handle(kind):
            if kind == "POLICE":
                names = [option[0] for option in encounter_options(emulator)]
                if "OFFER BRIBE" not in names:
                    # With a blaster aboard in a banning system a bribe is
                    # always offered; inspecting here would seize the blaster.
                    raise AssertionError(
                        f"Police contact did not offer a bribe: {names} "
                        f"{screen_lines(emulator)}"
                    )
                cost = do_bribe(emulator)
                done["bribe"] = True
                exp["credits"] -= cost
            elif kind == "PIRATE":
                end_encounter_flee(emulator)
            else:
                select_option(emulator, "PASS")

        def leg(disp, handle, allow_wormhole=False):
            return voyage_to_display(emulator, disp, handle, exp, ledger,
                                     allow_wormhole=allow_wormhole)

        # Clean ship to Iralius: police inspect is safe (no contraband).
        state = leg(63, lambda kind: safe_handle(emulator, kind))  # Mintaka
        state = leg(26, lambda kind: safe_handle(emulator, kind),
                    allow_wormhole=True)  # Endor, via wormhole
        state = leg(40, lambda kind: safe_handle(emulator, kind))  # Iralius
        status, state = try_buy_blaster(emulator, state)
        assert status == "bought", f"Blaster not bought at Iralius: {status}"
        cargo["Blasters"] = 1
        # Blaster aboard, but legal at every destination on the way to
        # Umberlee, so police inspect is still safe there.
        state = leg(26, lambda kind: safe_handle(emulator, kind))  # Endor
        state = leg(24, lambda kind: safe_handle(emulator, kind))  # Draylon
        # Into Umberlee (Pacifist: bans blasters, takes bribes). A police
        # contact here must offer a bribe; shuttle to Yojimbo and back
        # until one appears.
        for _shuttle in range(12):
            if done["bribe"]:
                break
            state = leg(109, bribe_handle)  # Umberlee
            if done["bribe"]:
                break
            state = leg(118, lambda kind: safe_handle(emulator, kind))  # Yojimbo
        assert done["bribe"], "No police bribe was offered at Umberlee"
        print("PASS: bribe run complete (blaster bought at Iralius, "
              "police bribed at Umberlee)", flush=True)

        # Sell the blaster back (it is contraband only in Pacifist systems)
        # to fund phase 1, then stock water for the surrender.
        state = leg(24, lambda kind: safe_handle(emulator, kind))  # Draylon
        sold, state = sell_units(emulator, "Blasters", 1)
        assert sold == 1, f"Blaster did not sell at Draylon: {state}"
        del cargo["Blasters"]
        state = ensure_cargo(emulator, state, ledger, "Water", 3)
        assert state[1] == 3, f"Water purchase did not fill the hold: {state}"
        cargo["Water"] = 3
        print("PASS: blaster sold, bought water", flush=True)

        # Phase 1: inspect, surrender, orbital trade on a clean ship.
        def phase1_handle(kind):
            if kind == "POLICE":
                # Clean ship: inspect is always safe and ends the encounter
                # deterministically (fleeing risks a hull hit for no gain).
                do_inspect(emulator)
                done["inspect"] = True
            elif kind == "PIRATE":
                names = [option[0] for option in encounter_options(emulator)]
                if not done["surrender"] and "SURRENDER CARGO" in names:
                    do_surrender(emulator)
                    done["surrender"] = True
                    exp["hold"] = 0
                    cargo.clear()
                else:
                    end_encounter_flee(emulator)
            elif kind == "TRADER":
                names = [option[0] for option in encounter_options(emulator)]
                if not done["trade"] and any(
                    name in names for name in ("BUY CARGO", "SELL CARGO")
                ):
                    direction, price, good = do_trade(emulator)
                    done["trade"] = True
                    if direction == "BUY":
                        exp["credits"] -= price
                        exp["hold"] += 1
                        cargo[good] = cargo.get(good, 0) + 1
                    else:
                        exp["credits"] += price
                        exp["hold"] -= 1
                        cargo[good] -= 1
                        if cargo[good] <= 0:
                            del cargo[good]
                else:
                    select_option(emulator, "PASS")

        for _voyage in range(60):
            if all((done["inspect"], done["surrender"], done["trade"])):
                break
            state = voyage(emulator, None, phase1_handle, exp, ledger)
            if state[1] == 0:
                state = ensure_cargo(emulator, state, ledger, "Water", 3)
                cargo["Water"] = 3
        else:
            raise AssertionError(f"Phase 1 did not finish the matrix: {done}")
        assert all((done["inspect"], done["surrender"], done["trade"])), done
        print("PASS: phase 1 complete (inspect, surrender, orbital trade)", flush=True)
        emulator.stop()
    print("PASS: encounter action matrix (inspect, surrender, orbital trade, bribe) on the ROM")


def active_bank_bytes(emulator):
    # PyBoy's slice excludes the last address; include the entire 8 KiB bank.
    return bytes(emulator.memory[0, 0xA000:0xBFFF]) + bytes([emulator.memory[0, 0xBFFF]])


def decline_orbital_trade(emulator, case, mode):
    """A proposed quantity never changes the checkpoint; declining is PASS."""
    before = active_bank_bytes(emulator)
    if mode == "pass":
        select_option(emulator, "PASS")
    else:
        assert open_orbital_quantity(emulator) == (case.upper(), 30, "Water")
        press(emulator, "select", 80)
        rows = screen_lines(emulator)
        assert rows[10] == "Quantity: 2 / 2", (case, mode, rows)
        assert active_bank_bytes(emulator) == before, (case, mode, "proposal saved")
        if mode == "cancel":
            press(emulator, "b", SAVE_SETTLE)
        else:
            assert mode == "chord"
            # Both fresh edges enter the same sampled controller frame.
            emulator.button_press("a")
            emulator.button_press("b")
            emulator.tick(2)
            emulator.button_release("a")
            emulator.button_release("b")
            emulator.tick(SAVE_SETTLE)
    expected = (1000, 0 if case == "buy" else 2)
    assert wait_hub(emulator) == expected, (case, mode, screen_lines(emulator))
    after = active_bank_bytes(emulator)
    assert after != before, (case, mode, "arrival not committed")
    return expected, after


# Actual on-cartridge choices, warning lines, result notice and saved hub state.
WARNINGS = {
    "surrender": ("SURRENDER CARGO", "Cargo at risk", "Allow plunder?",
                  "Start: Save", "Cargo surrendered", (1000, 0)),
    "blackmail": ("PAY RANSOM", "Ransom: 500 cr", "Paid from credits",
                  "Start: Save", "Ransom paid/owed", (500, 0)),
    "blackmail-poor": ("PAY RANSOM", "Ransom: 500 cr", "Debt: +400 cr",
                       "Start: Save", "Ransom paid/owed", (0, 0)),
    "inspect-reactor": ("ALLOW INSPECTION", "Reactor confiscated", "No fine or arrest",
                        "Start: Save", "Cargo confiscated", (1000, 0)),
    "customs-reactor": ("SURRENDER TO LAW", "Jail 30 days", "Fine 500 cr",
                        "Reactor lost", "Arrested by police", (500, 0)),
    # 10,000 inspection + 67,000 arrest + 3,350 Wild surcharge.
    "inspect-wild": ("ALLOW INSPECTION", "Jail 30 days", "Fine 80350 cr",
                     "Wild arrested too", "Arrested by police", (919650, 0)),
    "yield": ("SURRENDER TO LAW", "Jail 42 days", "Fine 4500 cr",
              "Ship will be sold", "Arrested by police", (5500, 0)),
    "artifact": ("GIVE ARTIFACT", "Lose the artifact", "Delivery canceled",
                 "Start: Save", "Artifact lost", (1000, 0)),
    "bribe-poor": ("ALLOW INSPECTION", "Lose Blasters", "Fine 250 cr",
                   "Start: Save", "Cargo confiscated", (0, 0)),
}


def confirm_warning(emulator, case):
    action, first, second, footer, result, expected = WARNINGS[case]
    before = cartridge(emulator)
    contact = screen_lines(emulator)[:10]
    rows = select_option(emulator, action)
    label = {"ALLOW INSPECTION": "Inspect", "SURRENDER CARGO": "Surrender", "PAY RANSOM": "Pay",
             "SURRENDER TO LAW": "Surrender", "GIVE ARTIFACT": "Give"}[action]
    assert rows[10:13] == [first, second, footer], (case, rows)
    assert graphical_footer(emulator) == f"A: {label} B: Cancel", (case, rows)
    assert cartridge(emulator) == before
    shot(emulator, f"enc-warning-{case}.png")
    press(emulator, "b", 180)
    canceled = screen_lines(emulator)
    assert canceled[:10] == contact and not encounter_confirmation(emulator), (case, canceled)
    assert (action, True) in encounter_options(emulator) and cartridge(emulator) == before
    press(emulator, "a", 180)
    assert screen_lines(emulator) == rows and cartridge(emulator) == before
    press(emulator, "a", SAVE_SETTLE)
    rows = screen_lines(emulator)
    assert result in rows, (case, rows)
    return expected


def check_arrest_state(emulator, case):
    # Days include the eleven days already elapsed at customs. Insolvency
    # costs the original Gnat, even after the next cold boot.
    if case in ("yield", "customs-reactor", "inspect-wild"):
        day, ship = {"yield": (42, "Flea"), "customs-reactor": (41, "Gnat"),
                     "inspect-wild": (30, "Grasshopper")}[case]
        rows = screen_lines(emulator)
        assert rows[4] == f"Day {day}" and rows[5].startswith(ship + " "), (case, rows)


def fixture_matrix(build_rom, planner):
    """Controller-level transaction checks, isolated from random route length.

    Each fixture uses the production SRAM writer and real ROM loader. Real
    travel remains covered by the independent smoke/career replay suites.
    """
    OUT.mkdir(parents=True, exist_ok=True)
    cases = [(case, "confirm") for case in
             ("inspect", "bribe", *WARNINGS, "buy", "sell")]
    cases += [(case, mode) for case in ("buy", "sell")
              for mode in ("pass", "cancel", "chord")]
    pass_records = {}
    for case, mode in cases:
        with TemporaryDirectory(prefix=f"starport-action-{case}-{mode}-") as temp:
            rom = Path(temp) / "action.gbc"
            shutil.copyfile(build_rom, rom)
            ram = rom.with_suffix(".gbc.ram")
            payload = subprocess.check_output([planner.resolve(), "--enc-action-" + case])
            assert len(payload) == 32768
            ram.write_bytes(payload)
            emulator = boot(rom)
            try:
                press(emulator, "a", 1200)
                assert "SPACE ENCOUNTER" in screen_lines(emulator), (case, screen_lines(emulator))
                if mode != "confirm":
                    expected, record = decline_orbital_trade(emulator, case, mode)
                    if mode == "pass":
                        pass_records[case] = record
                    else:
                        assert record == pass_records[case], (case, mode, "save differs from PASS")
                elif case == "inspect":
                    # SELECT opens the dangerous-action warning, not combat.
                    before = bytes(emulator.memory[0, 0xA000:0xBFFF])
                    press(emulator, "select", 180)
                    assert encounter_confirmation(emulator, "Attack")
                    press(emulator, "b", 180)
                    assert not encounter_confirmation(emulator, "Attack")
                    assert before == bytes(emulator.memory[0, 0xA000:0xBFFF])
                    assert "Battle round: 0" in screen_lines(emulator)
                    press(emulator, "b", 180)
                    assert encounter_confirmation(emulator, "Retreat")
                    press(emulator, "b", 180)
                    assert before == bytes(emulator.memory[0, 0xA000:0xBFFF])
                    do_inspect(emulator)
                    expected = (1000, 0)
                elif case == "bribe":
                    assert do_bribe(emulator) == 600
                    expected = (400, 1)
                elif case in WARNINGS:
                    if case == "bribe-poor":
                        # Denial must leave the contraband intact.
                        rows = select_option(emulator, "OFFER BRIBE", notice="Not enough credits")
                        assert "Not enough credits" in rows and "Cost: 500 cr" in rows, rows
                        assert graphical_footer(emulator)=="B: Retreat" and not encounter_confirmation(emulator)
                    if case == "yield":
                        # Saving the warning persists the unresolved contact.
                        rows = select_option(emulator, "SURRENDER TO LAW")
                        assert "Ship will be sold" in rows, rows
                        press(emulator, "start", SAVE_SETTLE)
                        emulator.stop(save=True)
                        emulator = boot(rom)
                        press(emulator, "a", 1200)
                        rows = screen_lines(emulator)
                        assert "SPACE ENCOUNTER" in rows and not encounter_confirmation(emulator), rows
                    expected = confirm_warning(emulator, case)
                else:
                    direction, price, good = do_trade(emulator)
                    assert (direction.lower(), price, good) == (case, 30, "Water")
                    expected = (970, 1) if case == "buy" else (1030, 1)
                assert wait_hub(emulator) == expected, (case, screen_lines(emulator))
                check_arrest_state(emulator, case)
                if mode == "confirm" and case in ("bribe", "buy", "sell"):
                    open_hub_option(emulator, "MARKET")
                    set_market_tab(emulator, sell=True)
                    inventory_row = 9 if case == "bribe" else 4
                    rows = screen_lines(emulator)
                    assert int(rows[inventory_row].split()[-1]) == 1, (case, rows)
                # Successful actions autosave. Restart and verify cash/cargo.
                emulator.stop(save=True)
                emulator = boot(rom)
                press(emulator, "a", 1200)
                assert wait_hub(emulator) == expected, (case, screen_lines(emulator))
                check_arrest_state(emulator, case)
                if mode != "confirm":
                    assert active_bank_bytes(emulator) == pass_records[case], (case, mode, "cold resume changed save")
                print(f"PASS: {case} {mode} exact credits/cargo and cold resume {expected}", flush=True)
            finally:
                emulator.stop(save=False)
    print("PASS: deterministic ROM encounter action matrix")


def orbital_confirmation_matrix(build_rom, planner, output):
    """A disabled confirm cannot silently turn into an orbital decline.

    Fixtures and expected full-game bytes use each cartridge's actual codec
    and game actions. Controller input is the only way the ROM changes state;
    symbol hooks are read-only action counters, with no fault injection.
    """
    from emulator_clock_policy import EXPECT_FAST, assert_speed
    from emulator_defeat_test import graphical_footer
    from emulator_quest_offers_review import configure
    from profile_startup import symbols

    configure(10, True)
    scale = 1 if EXPECT_FAST else 2
    settle = 90 * scale
    build_rom, planner = build_rom.resolve(), planner.resolve()
    output.mkdir(parents=True, exist_ok=True)
    names = symbols(build_rom.with_suffix(".noi"))
    address = names["st_main_game"][1]
    results = []
    cases = [(case, mode) for case in ("buy-zero", "buy-below", "meltdown-zero")
             for mode in ("back", "chord")]
    cases += [(case, "confirm") for case in
              ("buy-exact", "buy-normal", "sell-normal", "meltdown-exact")]

    def command(name, raw):
        return subprocess.check_output([str(planner), "--orbital-" + name], input=raw[:8192])

    for case, mode in cases:
        payload = subprocess.check_output([str(planner), "--orbital-" + case])
        assert len(payload) == 32768
        saved = json.loads(command("state", payload))
        before_game = command("game", payload)
        assert len(before_game) == saved["game_bytes"]
        assert 0xC000 <= address < address + len(before_game) <= 0xD000
        expected = command("expect-" + ("decline" if mode != "confirm" else
                           "sell" if case == "sell-normal" else "buy"), payload)
        disabled = mode != "confirm"
        terminal = case.startswith("meltdown-")
        prefix = case + "-" + mode
        with TemporaryDirectory(prefix="starport-orbital-confirm-") as temp:
            rom = Path(temp) / "orbital.gbc"
            shutil.copyfile(build_rom, rom)
            rom.with_suffix(".gbc.ram").write_bytes(payload)
            p = boot(rom)
            calls = Counter()
            callbacks = []

            def capture(label):
                p.tick(1, render=True)
                p.screen.image.save(output / f"{prefix}-{label}.png")

            def game():
                return bytes(p.memory[address:address + len(before_game)])

            try:
                press(p, "a", 1200 * scale)
                assert "SPACE ENCOUNTER" in screen_lines(p), (case, screen_lines(p))
                assert game() == before_game, (case, "loaded fixture differs")
                for symbol in ("st_game_encounter_action", "st_game_encounter_trade_amount"):
                    def called(_, name=symbol):
                        calls[name] += 1
                    callbacks.append(called)
                    # Integrated achievements call the evidence entry point
                    # directly; count the same logical decline in both ROMs.
                    target = "st_game_encounter_action_evidence" if (
                        symbol == "st_game_encounter_action" and
                        "st_game_encounter_action_evidence" in names) else symbol
                    p.hook_register(*names[target], called, None)
                assert open_orbital_quantity(p, 0 if disabled else 1) == (
                    "SELL" if case == "sell-normal" else "BUY", 30, "Water")
                before = cartridge(p)
                assert before == payload and game() == before_game
                page = p.memory[names["st_main_page"][1]]
                capture("quantity")
                pixels = p.screen.image.convert("RGB").tobytes()

                def unchanged():
                    assert p.memory[names["st_main_page"][1]] == page, (case, "disabled A changed page")
                    assert screen_lines(p)[10] == "Quantity: 0 / 0", screen_lines(p)
                    assert graphical_footer(p) == "B: Cancel", screen_lines(p)
                    assert game() == before_game, (case, "disabled A changed game/RNG/encounter")
                    assert cartridge(p) == before, (case, "disabled A wrote SRAM")
                    assert not any(calls.values()), (case, calls)
                    p.tick(1, render=True)
                    assert p.screen.image.convert("RGB").tobytes() == pixels, (case, "disabled A changed display")
                    assert_speed(p)

                if disabled:
                    unchanged()
                    press(p, "a", settle)
                    unchanged()
                    p.button_press("a")
                    p.tick(3 * settle)
                    unchanged()
                    p.button_release("a")
                    p.tick(settle)
                    unchanged()
                    press(p, "a", 600 * scale)
                    unchanged()
                    capture("refused")
                else:
                    assert "A: " in graphical_footer(p), screen_lines(p)

                if mode == "chord":
                    p.button_press("a")
                    p.button_press("b")
                    p.tick(2)
                    p.button_release("b")
                    p.tick(600 * scale)
                elif mode == "confirm":
                    # Holding confirm through the transition cannot transfer
                    # a second unit or replay A on the destination screen.
                    p.button_press("a")
                    p.tick(600 * scale)
                else:
                    press(p, "b", 600 * scale)
                assert game() == expected, (case, mode, "wrong game/action result")
                assert calls["st_game_encounter_action"] == int(disabled), (case, mode, calls)
                assert calls["st_game_encounter_trade_amount"] == int(not disabled), (case, mode, calls)
                assert ("SHIP DESTROYED" in screen_lines(p)) if terminal else hub_state(p) is not None, screen_lines(p)
                after = cartridge(p)
                assert after != before and after[8192:] == before[8192:], (case, mode, "wrong player save")
                assert command("game", after) == expected, (case, mode, "wrong saved game")
                result = json.loads(command("state", after))
                assert result["status"] == (2 if terminal else 1), (case, mode, result)
                assert result["state"]["completed"] == int(terminal), (case, mode, result)
                capture("resolved")
                if mode != "back":
                    p.button_release("a")
                    p.tick(settle)
                    assert game() == expected and cartridge(p) == after
                    assert sum(calls.values()) == 1, (case, mode, calls)
                    assert ("SHIP DESTROYED" in screen_lines(p)) if terminal else hub_state(p) is not None, screen_lines(p)
                assert_speed(p)
                output.joinpath(prefix + ".ram").write_bytes(after)
                # Restore through an actual cold boot. Do not inject any
                # WRAM/SRAM bytes into a running emulator.
                p.stop(save=True)
                p = boot(rom)
                press(p, "a", 1200 * scale)
                assert ("SHIP DESTROYED" in screen_lines(p)) if terminal else hub_state(p) is not None, screen_lines(p)
                assert game() == expected and cartridge(p) == after, (case, mode, "cold state differs")
                capture("cold")
                results.append({"case": case, "mode": mode, "disabled_checks": 5 if disabled else 0,
                    "action_calls": dict(calls), "state": result})
                print(f"PASS: orbital {case} {mode}, exact game/action, all-bank isolation and cold state", flush=True)
            except Exception:
                capture("failure")
                output.joinpath(prefix + "-failure.txt").write_text("\n".join(screen_lines(p)) + "\n")
                raise
            finally:
                p.stop(save=False)
    output.joinpath("summary.json").write_text(json.dumps({
        "rom_sha256": hashlib.sha256(build_rom.read_bytes()).hexdigest(),
        "double_speed": EXPECT_FAST, "routes": results,
    }, indent=2) + "\n")
    print("PASS: unavailable orbital A stays put; explicit declines and valid trades resolve once", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("planner", type=Path, nargs="?", default=Path("build/career-replay-planner"))
    parser.add_argument("--route-stress", action="store_true")
    parser.add_argument("--orbital-only", action="store_true")
    parser.add_argument("--output", type=Path, default=Path("build/orbital-confirm"))
    args = parser.parse_args()
    if args.route_stress:
        route_stress(args.rom)
    else:
        from emulator_quest_offers_review import configure
        configure(10, True)
        if not args.orbital_only:
            fixture_matrix(args.rom, args.planner)
        orbital_confirmation_matrix(args.rom, args.planner, args.output)
