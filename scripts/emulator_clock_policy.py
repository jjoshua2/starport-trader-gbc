"""Explicit opt-in expectations for paired speed-policy diagnostics.
Ordinary historical regression tests still require normal interactive speed.
"""
EXPECT_FAST = False

def assert_speed(p):
    assert bool(p.memory[0xff4d] & 0x80) == EXPECT_FAST, (
        "unexpected KEY1 clock mode", hex(p.memory[0xff4d]), EXPECT_FAST)
