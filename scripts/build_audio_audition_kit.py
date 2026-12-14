#!/usr/bin/env python3
"""Build disposable audio scenarios from matching trusted CI artifacts.
Compiles the packaged host planner: use only trusted GitHub release artifacts.
SPDX-License-Identifier: GPL-2.0-or-later
"""
import argparse
from binascii import crc_hqx
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import tempfile
import zipfile

from verify_audio_atlas import verify

SCENARIOS = (
    ('title', None, 'Wait at title; SELECT, RIGHT opens Flight Controls. SELECT toggles music; B returns; B on Career Menu toggles master sound.', 'Title motif then music; mute silent.'),
    ('market', '--market-local-event', 'Resume; MARKET; A,A buys Water; RIGHT; A,A sells. B returns to port; open GALAXY MAP.', 'Dock/navigation themes and trade cue.'),
    ('quiet-warp', '--autosave-quiet-voyage', 'Resume; GALAXY MAP; A,A.', 'Warp and landing.'),
    ('auto-combat', '--continuous-attack', 'Resume; SELECT attacks automatically; hold RIGHT, release, then B to stop.', 'Encounter music and laser; no new result after stop.'),
    ('shield', '--continuous-shield-only', 'Resume; A attacks.', 'Distinct shield impact.'),
    ('retreat', '--continuous-flee', 'Resume; DOWN selects FLEE; A.', 'Retreat cue.'),
    ('wreck', '--continuous-wreck', 'Resume; A attacks one-hull enemy. START saves; cold resume.', 'Explosion on destruction, no replay on resume.'),
    ('auto-wreck', '--continuous-wreck-auto', 'Resume; SELECT; try B after round 1 before round 2. If stopped, A authorizes next round.', 'No premature explosion.'),
    ('service', '--quick-service', 'Resume; SERVICE SHIP; A.', 'Fuel/repair cue.'),
    ('paper', '--news-browse', 'Resume; SELECT, SELECT, A buys newspaper.', 'Paper cue only on purchase.'),
    ('disposal', '--market-unquoted-good', 'Resume; MARKET, RIGHT, UP, SELECT, A.', 'Cargo disposal cue.'),
    ('surrender', '--enc-action-surrender', 'Resume; choose SURRENDER CARGO; A twice.', 'Alert, not victory.'),
    ('police', '--enc-action-bribe-poor',
     'Resume and select OFFER BRIBE. The quote shows "Not enough credits"; '
     'press A once to hear the denial cue without opening a confirmation. '
     'Select ALLOW INSPECTION and press A. Review the confiscation/fine warning, '
     'then press A: Inspect to accept or B: Cancel to back out.',
     'Bribe denial, then the seizure alert when the inspection is accepted.'),
    ('reward', '--campaign-lottery', 'Resume; SELECT, A opens LOTTERY WINNER; A claims.', 'Quest theme and reward.'),
    ('victory', '--powercut-moon', 'Resume; SELECT, A opens moon claim; A accepts.', 'Quest-to-victory music.'),
    ('retirement', '--ending-retired', 'A views LAST RESULT; listen for a full loop.', 'Retirement music.'),
    ('defeat-result', '--ending-defeated', 'A views LAST RESULT; listen for a full loop.', 'Defeat music without explosion.'),
    ('combat-rescue', '--continuous-audio-rescue', 'Resume; A attacks; cold resume after recovery.', 'Rescue, new Flea, no replay.'),
    ('combat-defeat', '--continuous-audio-defeat', 'Resume; A attacks; cold resume after SHIP DESTROYED.', 'Loss explosion, defeat music, no explosion replay.'),
    ('reactor-pass-loss', '--enc-action-meltdown-pass', 'Resume; choose PASS; A.', 'Defeat rather than landing.'),
    ('reactor-pass-rescue', '--enc-action-meltdown-pass-pod', 'Resume; choose PASS; A.', 'Rescue rather than landing.'),
    ('reactor-orbit-loss', '--enc-action-meltdown-buy', 'Resume; choose BUY CARGO; A,A.', 'Defeat rather than trade.'),
    ('reactor-orbit-rescue', '--enc-action-meltdown-buy-pod', 'Resume; choose BUY CARGO; A,A.', 'Rescue rather than trade.'),
    ('reactor-cancel-rescue', '--enc-action-meltdown-buy-pod', 'Resume; choose BUY CARGO; A,B.', 'Rescue rather than cancel.'),
    ('reactor-warp-loss', '--audio-meltdown-quiet', 'Resume; GALAXY MAP; A,A.', 'Defeat at arrival.'),
    ('reactor-warp-rescue', '--audio-meltdown-quiet-pod', 'Resume; GALAXY MAP; A,A.', 'Warp then rescue.'),
    ('reactor-warp-rescue-reduced', '--audio-meltdown-quiet-pod', 'Before resume, SELECT, RIGHT, A toggles reduced motion; B; resume; GALAXY MAP; A,A.', 'Direct rescue with reduced motion.'),
)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def names(z):
    result = set(z.namelist())
    require(len(result) == len(z.namelist()), 'Duplicate ZIP member')
    return result


def validate_sram(raw):
    require(len(raw) == 32768 and raw[:4] == b'STG1', 'Missing 32 KiB initial career')
    schema = int.from_bytes(raw[4:6], 'little')
    size = 14 + int.from_bytes(raw[6:8], 'little')
    require(schema > 0 and 14 < size <= (8192-2)//2, 'Invalid save header')
    require(crc_hqx(raw[4:12] + raw[14:size], 0xffff) == int.from_bytes(raw[12:14], 'little'), 'Invalid first record CRC')
    return schema, size


def stable_member(archive, name, data):
    """Keep timestamps and platform-dependent ZIP metadata out of the kit."""
    info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
    info.create_system = 3  # Unix metadata, independent of the build host
    info.external_attr = (stat.S_IFREG | 0o644) << 16
    archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)


def publish(target, output):
    # The staging directory lives on the destination filesystem. A hard
    # link publishes the completed archive atomically and fails if any
    # file or symlink already exists at output. Unlike rename(), it never
    # replaces another writer's result. Unsupported filesystems fail safely.
    os.link(target, output)


def build(distribution, atlas_path, output):
    require(not os.path.lexists(output), 'Output exists; choose a new path')
    with zipfile.ZipFile(distribution) as dist, zipfile.ZipFile(atlas_path) as atlas:
        names(dist); names(atlas)
        payload = {n: dist.read(n) for n in ('starport-trader.gbc', 'source.zip', 'source-commit.txt', 'SHA256SUMS', 'LICENSE', 'STATUS.txt')}
        commit = payload['source-commit.txt'].decode().strip()
        rom = payload['starport-trader.gbc']
        require(re.fullmatch(r'[0-9a-f]{40}', commit), 'Invalid source commit')
        require(payload['SHA256SUMS'].decode() == ''.join(f'{sha(payload[n])}  {n}\n' for n in ('starport-trader.gbc','source.zip')), 'Release SHA256SUMS mismatch')
        require(len(rom) == 4194304 and rom[0x147] == 0x1b and rom[0x149] == 3, 'Unexpected ROM mapper/size/SRAM')
        raw_manifest = atlas.read('manifest.json')
        manifest = json.loads(raw_manifest)
        require(manifest.get('complete') is True and not manifest['failures'] and not manifest['missing_clips'], 'Incomplete atlas')
        require(manifest['source_commit'] == commit and manifest['rom_sha256'] == sha(rom), 'Atlas and release differ')
        # Use the same independent PCM and scenario gate as capture CI.
        # Bind it to these exact ROM bytes before compiling packaged source.
        # Integrity checks are not authentication. The user must trust the source.
        with tempfile.TemporaryDirectory(prefix='starport-audition-') as temp:
            root = Path(temp)
            candidate = root/'candidate.gbc'
            candidate.write_bytes(rom)
            verified = verify(atlas_path, rom=candidate, commit=commit, minimum=40)
            clips = manifest['clips']
            require(verified['clips'] == len(clips), 'Atlas inventory changed')
            with zipfile.ZipFile(io.BytesIO(payload['source.zip'])) as src:
                names(src)
                require(src.comment.decode() == commit, 'Source commit mismatch')
                for m in src.infolist():
                    p = PurePosixPath(m.filename)
                    require(not p.is_absolute() and '..' not in p.parts and '\\' not in m.filename and p.parts and p.parts[0] == 'starport-trader-source', 'Unsafe source path')
                    require(stat.S_IFMT(m.external_attr >> 16) in (0, stat.S_IFDIR, stat.S_IFREG), 'Nonregular source member')
                src.extractall(root)
            source = root/'starport-trader-source'
            require((source/'LICENSE').read_bytes() == payload['LICENSE'], 'Source license mismatch')
            subprocess.run(['make', 'build/career-replay-planner'], cwd=source, check=True)
            planner = source/'build/career-replay-planner'
            saves = {}; schema_size = None; cases = []
            for i,(name,flag,steps,expected) in enumerate(SCENARIOS,1):
                if flag and flag not in saves:
                    raw = subprocess.check_output([str(planner),flag], cwd=source)
                    require(raw == subprocess.check_output([str(planner),flag], cwd=source), 'Nondeterministic fixture: '+flag)
                    checked = validate_sram(raw)
                    require(schema_size is None or checked == schema_size, 'Mixed fixture schema')
                    schema_size = checked; saves[flag] = raw
                cases.append(dict(folder=f'scenarios/{i:02d}-{name}',fixture=flag,steps=steps,expected=expected,sram_sha256=sha(saves[flag]) if flag else None))
            info = dict(source_commit=commit,rom_sha256=sha(rom),source_zip_sha256=sha(payload['source.zip']),atlas_manifest_sha256=sha(raw_manifest),atlas_clips=len(clips),schema=schema_size[0],record_bytes=schema_size[1],scenarios=cases,hardware_verified=False,kit_emulator_executed=False)
            output.parent.mkdir(parents=True,exist_ok=True)
            with tempfile.TemporaryDirectory(dir=output.parent) as stage:
                target = Path(stage)/'kit.zip'; inventory = {}
                with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED) as out:
                    def write(name,data):
                        if isinstance(data,str): data = data.encode()
                        stable_member(out,name,data); inventory[name] = sha(data)
                    for name,data in payload.items(): write(name,data)
                    write('README.md','# Disposable audio audition kit\n\nExtract to a NEW folder. Never overwrite family careers. Each folder contains the identical tested ROM and, where applicable, a disposable 32 KiB battery save. PyBoy uses .gbc.ram instead of .sav. Use a spare compatible MBC5 cartridge; back up ROM/SRAM and follow programmer instructions. Never write a powered cartridge. Review speaker and headphones at fixed volume. Keep a pristine copy. This kit has not itself been replayed in an emulator or on hardware.\n\n'+'\n'.join(f"- `{c['folder']}`: {c['steps']} Expected: {c['expected']}" for c in cases)+'\n')
                    for c in cases:
                        folder = c['folder']; write(folder+'/starport-trader.gbc',rom)
                        if c['fixture']: write(folder+'/starport-trader.sav',saves[c['fixture']])
                        write(folder+'/README.txt',c['steps']+'\nExpected: '+c['expected']+'\n')
                    write('review-notes.csv','scenario,device/firmware,speaker,headphones,music-off,mute,observations\n'+''.join(c['folder']+',,,,,,\n' for c in cases))
                    info['files_sha256'] = inventory
                    stable_member(out,'manifest.json',(json.dumps(info,indent=2)+'\n').encode())
                with zipfile.ZipFile(target) as check:
                    require(check.testzip() is None and names(check) == set(inventory)|{'manifest.json'}, 'Generated ZIP invalid')
                    for name,digest in inventory.items(): require(sha(check.read(name)) == digest, 'Generated checksum mismatch')
                publish(target, output)
    print(f'PASS: {len(cases)} scenarios, {len(saves)} unique deterministic CRC-checked saves, {len(clips)} matching native clips; physical acceptance pending')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('distribution', type=Path)
    parser.add_argument('atlas', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    # Do not resolve the output's final component: a dangling symlink is
    # still an occupied output path and must never redirect publication.
    output = args.output.absolute()
    build(args.distribution.resolve(),args.atlas.resolve(),output)


if __name__ == '__main__':
    main()
