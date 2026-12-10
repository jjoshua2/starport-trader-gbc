#!/usr/bin/env python3
"""Compare entire fresh-career SRAM records and latency for equivalent ROMs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import shutil
import sys
import math
import statistics
from emulator_defeat_test import boot, screen_lines, PyBoy, title_state, open_title_menu
from emulator_latency_test import wait_hub, check_record, FPS
from emulator_clock_policy import assert_speed

def run(rom, delay):
    with TemporaryDirectory(prefix="starport-startup-parity-") as directory:
        local=Path(directory)/"parity.gbc"
        shutil.copyfile(rom,local)
        p=boot(local)
        try:
            assert title_state(p)=="empty"
            p.tick(delay,render=False)
            frames,_=wait_hub(p,"start",3600,expect_turbo=True)
            stride=check_record(p,0xa000)
            return frames,bytes(p.memory[0,0xa000:0xa000+stride])
        finally:
            p.stop(save=False)

def run_matched_title(rom, delay, title_check=None):
    """Presentation A/B: synchronize actual title-loop samples, not boot frames.

    The optional font upload can take a different number of VBlanks
    before the first title input sample. main.c increments ticks once
    per st_audio_tick, then uses ticks for both the galaxy and captain
    name. Count calls to the existing ROM symbol from power-on; do not
    write ticks, game data, or SRAM. Start with a real START edge after
    exactly the same number of samples and compare the complete record.
    """
    from profile_startup import symbols
    rom = Path(rom)
    names = symbols(rom.with_suffix(".noi"))
    audio = names["st_audio_tick"]
    new_game = names["st_game_new_commander"]
    with TemporaryDirectory(prefix="starport-matched-title-") as directory:
        local = Path(directory)/"parity.gbc"
        shutil.copyfile(rom, local)
        p = PyBoy(str(local), window="null", sound_emulated=False, fast_mode=True)
        p.set_emulation_speed(0)
        samples = [0]
        observed = []
        def tick(_):
            samples[0] += 1
        def capture(_):
            observed.append(samples[0])
        try:
            p.hook_register(*audio, tick, None)
            p.hook_register(*new_game, capture, None)
            target = 420 + delay
            for _ in range(target + 600):
                p.tick(1, render=False)
                if samples[0] >= target:
                    break
            assert samples[0] == target, ("title-loop synchronization", target, samples[0])
            if title_check is None:assert title_state(p)=="empty"
            else:title_check(p)
            assert_speed(p)
            frames, _ = wait_hub(p, "start", 3600, expect_turbo=True)
            assert len(observed) == 1 and target <= observed[0] <= target + 1, (
                "unexpected commander input sample", target, observed)
            stride = check_record(p, 0xa000)
            record = bytes(p.memory[0, 0xa000:0xa000+stride])
            return frames, record, observed[0]
        finally:
            p.stop(save=False)

def run_matched_title_pair(candidate, reference, delay):
    """Compare real START edges at one identical controller sample.

    An emulator frame can end between the audio hook and joypad sample.
    Presentation code can move that boundary by one sample. Keep the
    original four delay neighborhoods and use actual captured sample IDs,
    not nominal wall-clock time. A mismatch is logged and bounded; there
    must still be an exact full-record comparison in every neighborhood.
    """
    current = run_matched_title(candidate, delay)
    old = run_matched_title(reference, delay)
    if current[2] == old[2]:
        return current, old
    assert abs(current[2] - old[2]) == 1, ("title sample drift", delay, current[2], old[2])
    print(f"Title sample boundary at delay {delay}: candidate {current[2]}, "
          f"reference {old[2]}; matching actual input sample", flush=True)
    # Retry the earlier ROM one sample later first; if the boundary skips
    # the desired ID, try the later ROM one sample earlier. Do not accept
    # mismatched samples, seed writes or arbitrary delays.
    if current[2] > old[2]:
        adjusted = run_matched_title(reference, delay + 1)
        if adjusted[2] == current[2]:
            return current, adjusted
        if delay > 0:
            adjusted = run_matched_title(candidate, delay - 1)
            if adjusted[2] == old[2]:
                return adjusted, old
    else:
        adjusted = run_matched_title(candidate, delay + 1)
        if adjusted[2] == old[2]:
            return adjusted, old
        if delay > 0:
            adjusted = run_matched_title(reference, delay - 1)
            if adjusted[2] == current[2]:
                return current, adjusted
    # At a zero-delay boundary both ROMs can still be compared one sample
    # later if both sampled the new START edge at the same actual ID.
    if delay == 0:
        later_current = run_matched_title(candidate, 1)
        later_old = run_matched_title(reference, 1)
        if later_current[2] == later_old[2]:
            return later_current, later_old
    raise AssertionError(("unable to synchronize actual title input", delay, current[2], old[2]))


def main():
    candidate,reference=map(Path,sys.argv[1:3])
    current,old=[],[]
    count=int(sys.argv[3]) if len(sys.argv)>3 else 4
    assert 4<=count<=128
    delays=(0,17,59,103)+tuple(113+i*29 for i in range(count-4))
    for delay in delays:
        a,snapshot=run(candidate,delay)
        b,expected=run(reference,delay)
        assert snapshot==expected, ("Fresh career differs",delay,
            next((i for i,(x,y) in enumerate(zip(snapshot,expected)) if x!=y),None),
            len(snapshot),len(expected))
        current.append(a);old.append(b)
        print(f"PASS: seed-delay {delay} entire {len(snapshot)}-byte save identical; optimized {a/FPS:.3f}s, reference {b/FPS:.3f}s")
    print(f"Mean optimized startup {sum(current)/len(current)/FPS:.3f}s vs reference {sum(old)/len(old)/FPS:.3f}s")
    for label,timings in (("optimized",current),("reference",old)):
        ordered=sorted(timings)
        p95=ordered[math.ceil(.95*len(ordered))-1]
        under=sum(t/FPS<2.0 for t in timings)
        print(f"STARTUP_SWEEP {label}: n={len(ordered)} min={ordered[0]/FPS:.3f}s median={statistics.median(ordered)/FPS:.3f}s p95={p95/FPS:.3f}s max={ordered[-1]/FPS:.3f}s sub2={under}/{len(ordered)}")
    # A genuine end-to-end speedup is required; do not hide slower seeds.
    if count>=32:
        assert sum(current)<sum(old),("No mean improvement",current,old)
        assert sorted(current)[math.ceil(.95*count)-1]<=sorted(old)[math.ceil(.95*count)-1],("p95 regressed",current,old)

if __name__=="__main__":
    main()
