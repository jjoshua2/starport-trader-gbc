"""Read a complete linked game object, including its CGB work RAM bank 1 tail."""
# SPDX-License-Identifier: GPL-2.0-or-later


def game_bytes(p, address, size):
    end = address + size
    assert 0xc000 <= address < end <= 0xe000, (hex(address), size)
    split = min(end, 0xd000)
    fixed = bytes(p.memory[address:split]) if address < split else b""
    # The chart cache temporarily switches SVBK. Never sample its scratch
    # bank in place of the game's live variables or change the selector.
    banked = bytes(p.memory[1, max(address, 0xd000):end]) if end > 0xd000 else b""
    assert len(fixed) + len(banked) == size
    return fixed + banked
