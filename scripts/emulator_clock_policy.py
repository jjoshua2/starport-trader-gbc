"""Explicit opt-in expectations for paired speed-policy diagnostics.
Ordinary historical regression tests still require normal interactive speed.
"""
EXPECT_FAST = False

def assert_speed(p):
    assert bool(p.memory[0xff4d] & 0x80) == EXPECT_FAST, (
        "unexpected KEY1 clock mode", hex(p.memory[0xff4d]), EXPECT_FAST)

# Only the dedicated service comparison installs this monitor. The
# emulator may stop a frame inside an interrupt-masked WRAM ferry.
# A sampled spare bank is legal *inside* that worker, never at its
# entry/exit or the next main-loop input/audio boundary.
BANK_GUARD = None

class WorkerBankGuard:
    def __init__(self,p,names):
        self.p=p
        self.active=False
        self.completed=0
        self.resampled=0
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
        def audio(_):
            live()
            assert not self.active
        for name,fn in (("st_local_precache_work",begin),
                        ("st_local_precache_slice_end",end),
                        ("st_audio_tick",audio)):
            bank,addr=names[name]
            p.hook_register(bank,addr,fn,None)

    def settle(self):
        p=self.p
        if (p.memory[0xff70]&7)<=1:
            return
        assert self.active, ("spare bank outside private worker",hex(p.memory[0xff70]))
        completed=self.completed
        # This happens only AFTER the measured frame and ordinary 40f
        # settle. Do not alter timing or skip the exact pixel comparison.
        for _ in range(3):
            p.tick(1)
            if self.completed>completed and (p.memory[0xff70]&7)<=1:
                self.resampled+=1
                return
        raise AssertionError(("worker failed to restore bank promptly",completed,self.completed))

def assert_live_bank(p):
    if BANK_GUARD is not None:
        assert BANK_GUARD.p is p
        BANK_GUARD.settle()
    assert (p.memory[0xff70]&7)<=1
