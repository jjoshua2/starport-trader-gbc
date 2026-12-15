"""Explicit opt-in expectations for paired speed-policy diagnostics.
Ordinary historical regression tests still require normal interactive speed.
"""
import os

EXPECT_FAST = os.environ.get("ST_TEST_ALWAYS_DOUBLE_SPEED") == "1"

def speed_matches(p):
    return bool(p.memory[0xff4d] & 0x80) == EXPECT_FAST

def assert_speed(p):
    assert speed_matches(p), (
        "unexpected KEY1 clock mode", hex(p.memory[0xff4d]), EXPECT_FAST)

# The service comparison and early Navigator probes use this guard. The
# emulator may stop a frame inside an interrupt-masked WRAM ferry.
# A sampled spare bank is legal *inside* that worker, never at its
# entry/exit or the next main-loop input/audio boundary.
BANK_GUARD = None

class WorkerBankGuard:
    def __init__(self,p,names):
        self.p=p
        self.active=False
        self.completed=0
        self.sampled=0
        self.pending=False
        def live():
            assert (p.memory[0xff70]&7)<=1, ("worker leaked WRAM bank",hex(p.memory[0xff70]))
        def begin(_):
            live()
            assert not self.active
            self.active=True
        def end(_):
            assert self.active
            live()
            self.active=False
            self.completed+=1
            self.pending=False
        def audio(_):
            live()
            assert not self.active
        for name,fn in (("st_local_precache_work",begin),
                        ("st_local_precache_slice_end",end),
                        ("st_audio_tick",audio)):
            bank,addr=names[name]
            p.hook_register(bank,addr,fn,None)

    def verify_sample(self):
        # The VRAM planes and RGB framebuffer are independent of SVBK.
        # Do not advance an extra frame or reject a legal private slice.
        # Its actual exit and next audio/input boundary remain strict.
        p=self.p
        if (p.memory[0xff70]&7)>1:
            assert self.active, ("spare bank outside private worker",hex(p.memory[0xff70]))
            self.sampled+=1
            self.pending=True

    def finish(self):
        assert not self.pending, "sampled private worker did not reach its verified exit"

def assert_live_bank(p):
    if BANK_GUARD is not None:
        assert BANK_GUARD.p is p
        BANK_GUARD.verify_sample()
    else:
        assert (p.memory[0xff70]&7)<=1
