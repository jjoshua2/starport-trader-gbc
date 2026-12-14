#!/usr/bin/env python3
"""Small negative tests for exact-matrix and software-evidence validation."""
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from summarize_playthrough import balance_compare, expected_matrix, load, stop_counts
from write_acceptance_record import record, digest
from verify_generated_art import verify as verify_art
from report_rom_banks import bank_budget
from verify_visual_evidence import verify_manifest, verify_bank_report


class EvidenceTest(unittest.TestCase):
    def rows(self):
        return {(s, p, d): {"coverage_mode": 1, "competitive_mode": 0,
                            "challenge_profile": "classic", "skill_budget": 20}
                for s in (10, 11) for p in ("merchant", "pirate", "navy", "explorer")
                for d in range(5)}

    def test_missing_and_unexpected(self):
        spec = ("10", "2", "all", "all")
        rows = self.rows()
        expected_matrix(rows, spec, "coverage")
        rows.pop((11, "navy", 4))
        with self.assertRaises(ValueError):
            expected_matrix(rows, spec, "coverage")
        rows[12, "navy", 4] = rows[10, "navy", 4].copy()
        with self.assertRaises(ValueError):
            expected_matrix(rows, spec, "coverage")

    def test_wrong_mode_and_lab(self):
        rows = self.rows()
        rows[10, "merchant", 0]["competitive_mode"] = 1
        with self.assertRaises(ValueError):
            expected_matrix(rows, ("10", "2", "all", "all"), "coverage")
        rows[10, "merchant", 0]["competitive_mode"] = 0
        rows[10, "merchant", 0]["skill_budget"] = 25
        with self.assertRaises(ValueError):
            expected_matrix(rows, ("10", "2", "all", "all"), "coverage")

    def test_duplicate_career(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "rows.jsonl"
            row = {"seed": 10, "policy": "merchant", "difficulty": 0,
                   "commands": 1, "accepted": 1, "rejected": 0}
            path.write_text((json.dumps(row)+"\n")*2)
            with self.assertRaises(ValueError):
                load([path])

    def test_stalls_and_budgets_are_separate(self):
        reasons = ("port_stalled", "port_stalled", "contact_stalled", "budget",
                   "contact_budget", "voyage_budget", "day_budget", "moon", "defeat")
        self.assertEqual(stop_counts({"stop": reason} for reason in reasons), (2, 1, 4))

    def test_paired_budget_stops_and_retirement(self):
        key = (10, "merchant", 3)
        row = dict(policy="merchant", difficulty=3, skills=[7, 2, 8, 3],
                   coverage_mode=0, competitive_mode=0, ending=0,
                   stop="contact_stalled", peak_port_worth=1000)
        candidate = dict(row, competitive_mode=1, stop="contact_budget")
        output = io.StringIO()
        with redirect_stdout(output):
            balance_compare({key: candidate}, {key: row})
        header, values = output.getvalue().splitlines()[:2]
        report = dict(zip(header.split(" | "), values.split(" | ")))
        self.assertEqual(report["deaths old/new"], "0/0")
        self.assertEqual(report["contact stalls old/new"], "1/0")
        self.assertEqual(report["budget stops old/new"], "0/1")
        for retired in (row, candidate):
            retired["ending"] = 2
            with self.assertRaisesRegex(ValueError, "retirement"):
                balance_compare({key: candidate}, {key: row})
            retired["ending"] = 0

    @patch("write_acceptance_record.review_identity")
    def test_commit_and_rom_atlas_identity(self, review):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p/"starport-trader.gbc").write_bytes(b"one game")
            (p/"source.zip").write_bytes(b"test source")
            review.return_value = {"rom_sha256": digest(p/"starport-trader.gbc"),
                                   "source_zip_sha256": digest(p/"source.zip"),
                                   "native_screenshots": 12}
            manifest = {"source_commit": "exact", "rom_sha256": "a"*64,
                        "screens": [{"file": "screen.png"}]}
            (p/"manifest.json").write_text(json.dumps(manifest))
            (p/"verified-evidence.json").write_text(json.dumps({
                "source_commit": "exact", "rom_sha256": "a"*64,
                "manifest_sha256": digest(p/"manifest.json"), "verified_native_captures": 1}))
            record(p, p, p/"out", "exact", "https://example.test/run", p)
            accepted = json.loads((p/"out/software-acceptance.json").read_text())
            self.assertFalse(accepted["hardware_verified"])
            self.assertEqual(accepted["rom_sha256"], digest(p/"starport-trader.gbc"))
            self.assertEqual(accepted["native_screenshots"], 12)
            self.assertIn("achievements", accepted["passed_workflows"])
            with self.assertRaises(ValueError):
                record(p, p, p/"bad", "wrong", "url", p)
            manifest["rom_sha256"] = "wrong"
            (p/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaisesRegex(ValueError, "atlas"):
                record(p, p, p/"bad", "exact", "url", p)
            (p/"starport-trader.gbc").write_bytes(b"other")
            with self.assertRaisesRegex(ValueError, "cartridge"):
                record(p, p, p/"bad", "exact", "url", p)

    def test_generated_art_must_reproduce_not_merely_exist(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p/"scripts").mkdir()
            (p/"src").mkdir()
            header = "/* Generated by scripts/generate_sample_tiles.py */\n123\n"
            out = p/"src/sample_tiles.h"
            out.write_text(header)
            generator = p/"scripts/generate_sample_tiles.py"
            prefix = "from pathlib import Path\nroot=Path(__file__).resolve().parents[1]\n"
            generator.write_text(prefix + "(root/'src/sample_tiles.h').write_text(" + repr(header) + ")\n")
            verify_art(p)
            generator.write_text("pass\n")
            with self.assertRaises(ValueError):
                verify_art(p)
            generator.write_text(prefix + "(root/'src/sample_tiles.h').write_text('wrong')\n")
            with self.assertRaises(ValueError):
                verify_art(p)
            generator.write_text(prefix + "(root/'src/sample_tiles.h').write_text(" + repr(header) + ")\n(root/'src/undeclared.h').write_text('extra')\n")
            with self.assertRaises(ValueError):
                verify_art(p)
            # The validator never changes the actual tree, even on failure.
            self.assertEqual(out.read_text(), header)
            self.assertFalse((p/"src/undeclared.h").exists())

    def test_exact_linker_bank_budget(self):
        fixed = [("_CODE",0x200,0x1000),("_HOME",0x1200,0x500),
                 ("_INITIALIZER",0x1700,0x10),("_GSINIT",0x1710,0x10),
                 ("_GSFINAL",0x1720,1)]
        switch = [(f"_CODE_{b}",(b<<16)+0x4000,0x1000+b) for b in range(1,16)]
        def render(areas):
            return "\n".join(f"{n} {a:08X} {s:08X} = {s}. bytes (REL,CON)"
                             for n,a,s in areas)
        rows = bank_budget(render(fixed+switch))
        self.assertEqual(rows[0]["free_tail_bytes"],0x4000-0x1721)
        self.assertEqual(rows[15]["free_tail_bytes"],0x3000-15)
        expanded = bank_budget(render(fixed+switch+[("_CODE_16",0x104000,0x1000),
                                                   ("_CODE_255",0xff4000,0x2000)]),256)
        self.assertEqual(len(expanded),256)
        self.assertEqual(expanded[16]["free_tail_bytes"],0x3000)
        self.assertEqual(expanded[17]["free_tail_bytes"],0x4000)
        self.assertEqual(expanded[255]["free_tail_bytes"],0x2000)
        # Derive capacity from the actual ROM, not the untrusted report.
        legacy_map=render(fixed+switch)
        expanded_map=render(fixed+switch+[("_CODE_16",0x104000,0x1000),
                                         ("_CODE_255",0xff4000,0x2000)])
        report={"source_commit":"commit","rom_sha256":"a"*64,"bank_size":0x4000,"banks":expanded}
        verify_bank_report(report,expanded_map,"commit","a"*64,256*0x4000)
        with self.assertRaises(ValueError):
            verify_bank_report(report,expanded_map,"commit","a"*64,16*0x4000)
        with self.assertRaises(ValueError):
            verify_bank_report(report,expanded_map,"commit","a"*64,256*0x4000-1)
        with self.assertRaises(ValueError):
            verify_bank_report(dict(report,banks=expanded[:16]),expanded_map,"commit","a"*64,256*0x4000)
        verify_bank_report(dict(report,banks=rows),legacy_map,"commit","a"*64,16*0x4000)
        with self.assertRaises(ValueError):
            verify_bank_report(dict(report,banks=rows),legacy_map,"commit","a"*64,256*0x4000)
        for bad_extra in [("_CODE_256",0x1004000,1),("_CODE_17",0x114000,0x4001),
                          ("_CODE_18",0x124001,1)]:
            with self.assertRaises(ValueError):
                bank_budget(render(fixed+switch+[bad_extra]),256)
        for bad in (switch[:-1],switch+[switch[0]],
                    switch[:-1]+[("_CODE_15",0xF4000,0x4001)],
                    switch[:-1]+[("_CODE_15",0xF4001,0x1000)],
                    switch+[("_CODE_16",0x104000,1)]):
            with self.assertRaises(ValueError):
                bank_budget(render(fixed+bad))
        with self.assertRaises(ValueError):
            bank_budget(render(fixed[:-1]+[("_GSFINAL",0x171F,1)]+switch))

        # Recognize area names independently of their fields. The old
        # findall parser silently discarded every malformed extra below.
        for malformed in (
                "_CODE_15 000F4000 00004001 = invalid. bytes (REL,CON)",
                "_CODE_15 000F4000 00004001 = 16385. bytes (REL,OVR)",
                "_CODE_16 00104000 00000001 = 1. bytes (REL,OVR)",
                "_CODE_16 0010400Z 00000001 = 1. bytes (REL,CON)",
                "_CODE_16 00104000 BADSIZE = 1. bytes (REL,CON)",
                "_CODE_16 00104000 00000001 = 1. bytes (REL,CON) trailing",
                "_CODE_16",
                "_CODE_foo 00104000 00000001 = 1. bytes (REL,CON)",
                "_HOME 00001200 00000001 = invalid. bytes (REL,CON)"):
            with self.subTest(malformed=malformed):
                corrupt = expanded_map + "\n" + malformed
                with self.assertRaises(ValueError):
                    bank_budget(corrupt, 256)
                with self.assertRaises(ValueError):
                    verify_bank_report(report, corrupt, "commit", "a"*64, 256*0x4000)

        # Real linker maps include form feeds, indentation, non-ROM areas,
        # and address-first symbol records; none are extra ROM area rows.
        surrounding = ("\f\n  _DATA 0000C000 00000001 = 1. bytes (REL,CON)\n"
                       "  00014000  s__CODE_1\n")
        self.assertEqual(bank_budget(surrounding + expanded_map + "\n", 256), expanded)


    def test_chromatic_acceptance_preflight(self):
        import subprocess
        import sys
        from verify_chromatic_readback import verify_package, verify_acceptance_record, sha
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            rom = bytearray(4096*1024)
            rom[0x143] = 0xc0
            rom[0x147:0x14a] = bytes((0x1b,7,3))
            check = 0
            for value in rom[0x134:0x14d]:
                check = (check-value-1)&255
            rom[0x14d] = check
            rom[0x14e:0x150] = (sum(rom) % 65536).to_bytes(2, "big")
            source = b"source fixture"
            (p/"starport-trader.gbc").write_bytes(rom)
            (p/"source.zip").write_bytes(source)
            (p/"source-commit.txt").write_text("a"*40+"\n")
            (p/"SHA256SUMS").write_text(f"{sha(rom)}  starport-trader.gbc\n{sha(source)}  source.zip\n")
            identity = verify_package(p)
            evidence = {**identity, "passed_workflows": ["build","bank","encounter","score",
                        "stress","generation","coverage","startup"], "native_screenshots":231,
                        "workflow_run":"https://example.test/run", "hardware_verified":False,
                        "visual_quality_accepted":False}
            record_path = p/"software-acceptance.json"
            record_path.write_text(json.dumps(evidence))
            self.assertTrue(verify_acceptance_record(identity, record_path)["software_record_matches"])
            script = Path(__file__).resolve().with_name("verify_chromatic_readback.py")
            cmd = [sys.executable, str(script), str(p), "--preflight", "--acceptance-record", str(record_path)]
            before = {path:path.read_bytes() for path in p.iterdir()}
            result = json.loads(subprocess.check_output(cmd))
            self.assertTrue(result["preflight_checks_pass"])
            self.assertTrue(result["software_record_matches"])
            self.assertFalse(result["hardware_verified"])
            self.assertNotIn("readback_checks_pass", result)
            self.assertEqual(before, {path:path.read_bytes() for path in p.iterdir()})
            for edits in (
                {"source_commit":"b"*40}, {"rom_sha256":"b"*64}, {"source_zip_sha256":"b"*64},
                {"passed_workflows":evidence["passed_workflows"][:-1]},
                {"passed_workflows":["build"]*8}, {"passed_workflows":[None]*8},
                {"native_screenshots":0}, {"native_screenshots":True}, {"hardware_verified":True},
                {"visual_quality_accepted":True}, {"workflow_run":""},
            ):
                record_path.write_text(json.dumps(dict(evidence, **edits)))
                with self.assertRaises(ValueError):
                    verify_acceptance_record(identity, record_path)
            record_path.write_text(json.dumps(evidence))
            for bad in (cmd+["--schema","17"], cmd[:-2], cmd[:3]):
                self.assertNotEqual(subprocess.run(bad,capture_output=True).returncode, 0)
            # Both downloads use the same record, but distinct ROM and metadata identities.
            from verify_release_package import REVIEW_ROM
            review = p / "review"
            review.mkdir()
            (review/REVIEW_ROM).write_bytes(rom)
            (review/"source.zip").write_bytes(source)
            (review/"source-commit.txt").write_text("a"*40)
            (review/"SHA256SUMS").write_text(f"{sha(rom)}  {REVIEW_ROM}\n{sha(source)}  source.zip\n")
            (review/"review-build.json").write_text(json.dumps(identity))
            integrated = verify_package(review)
            with self.assertRaisesRegex(ValueError, "Missing integrated"):
                verify_acceptance_record(integrated, record_path)
            pair = {**evidence, "achievement_review": {**integrated, "native_screenshots": 17}}
            record_path.write_text(json.dumps(pair))
            with self.assertRaisesRegex(ValueError, "workflows"):
                verify_acceptance_record(integrated, record_path)
            pair["passed_workflows"] = evidence["passed_workflows"] + ["achievements"]
            record_path.write_text(json.dumps(pair))
            self.assertEqual(verify_acceptance_record(integrated, record_path)["native_screenshots"], 17)
            self.assertEqual(verify_acceptance_record(identity, record_path)["native_screenshots"], 231)
            (review/"review-build.json").write_text(json.dumps(identity, indent=2))
            with self.assertRaisesRegex(ValueError, "review_build_sha256"):
                verify_acceptance_record(verify_package(review), record_path)
            # Even a recomputed file digest must not hide a corrupt ROM body.
            rom[-1] ^= 1
            (p/"starport-trader.gbc").write_bytes(rom)
            (p/"SHA256SUMS").write_text(f"{sha(rom)}  starport-trader.gbc\n{sha(source)}  source.zip\n")
            with self.assertRaisesRegex(ValueError, "global checksum"):
                verify_package(p)
            # A matching record cannot bypass package integrity or header checks.
            (p/"SHA256SUMS").write_text("bad")
            self.assertNotEqual(subprocess.run(cmd,capture_output=True).returncode, 0)

    def test_chromatic_readback_chain(self):
        from binascii import crc_hqx
        from verify_chromatic_readback import verify_rom, verify_sequence, sha
        from inspect_sram import BANK, HEADER
        schema, size = 17, 80

        def record_bytes(sequence, marker):
            payload = bytes((marker,)) * (size-HEADER)
            header = b"STG1" + schema.to_bytes(2,"little") + len(payload).to_bytes(2,"little") + sequence.to_bytes(4,"little")
            return header + crc_hqx(header[4:]+payload,0xffff).to_bytes(2,"little") + payload

        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            rom=bytearray(256*1024)
            rom[0x143]=0xc0
            rom[0x147:0x14a]=bytes((0x1b,3,3))
            check=0
            for b in rom[0x134:0x14d]:
                check=(check-b-1)&255
            rom[0x14d]=check
            rom[0x14e:0x150]=(sum(rom) % 65536).to_bytes(2, "big")
            rom=bytes(rom)
            (p/"starport-trader.gbc").write_bytes(rom)
            (p/"source.zip").write_bytes(b"source fixture")
            (p/"source-commit.txt").write_text("a"*40+"\n")
            (p/"SHA256SUMS").write_text(f"{sha(rom)}  starport-trader.gbc\n{sha(b'source fixture')}  source.zip\n")
            readback=p/"readback.gbc"
            readback.write_bytes(rom)
            self.assertEqual(verify_rom(p,readback)["rom_sha256"],sha(rom))
            readback.write_bytes(rom[:-1]+b"x")
            with self.assertRaisesRegex(ValueError,"readback differs"):
                verify_rom(p,readback)
            readback.write_bytes(rom)
            (p/"SHA256SUMS").write_text("wrong")
            with self.assertRaisesRegex(ValueError,"checksum"):
                verify_rom(p,readback)

            raw=bytearray(4*BANK)
            for i in range(4):
                start=i*BANK
                raw[start:start+size]=record_bytes(0xfffffffe,i+1)
                raw[start+size:start+2*size]=record_bytes(0xffffffff,i+1)
            baseline=p/"baseline.sav"
            baseline.write_bytes(raw)
            steps=[]
            snapshots=[]
            for career in (2,4,1,3):
                start=(career-1)*BANK
                raw[start:start+size]=record_bytes(0,career+10)
                path=p/f"after-{career}.sav"
                path.write_bytes(raw)
                snapshots.append(bytes(raw))
                steps.append((career,path))
            cold=p/"cold.sav"
            cold.write_bytes(raw)
            before_files={path:path.read_bytes() for path in [baseline,*[x[1] for x in steps],cold]}
            evidence=verify_sequence(baseline,steps,cold,schema,size)
            self.assertEqual([s["sequence_advance"] for s in evidence["steps"]],[1]*4)
            self.assertEqual(evidence["cold_comparison"]["changed_careers"],[])
            self.assertEqual(before_files,{path:path.read_bytes() for path in before_files})
            with self.assertRaisesRegex(ValueError,"exactly one"):
                verify_sequence(baseline,steps[:-1]+[steps[0]],cold,schema,size)
            # A valid CRC and forward sequence alone do not establish a changed payload.
            path=steps[0][1]
            bad=bytearray(snapshots[0])
            bad[BANK:BANK+size]=record_bytes(0,2)
            path.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"no actual career payload"):
                verify_sequence(baseline,steps,cold,schema,size)
            # Valid new payload with an older sequence: no newest record progress.
            bad[BANK:BANK+size]=record_bytes(0xfffffffd,12)
            path.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"sequence did not advance"):
                verify_sequence(baseline,steps,cold,schema,size)
            # Extra writes to a foreign bank, even unused tail bytes, are forbidden.
            bad=bytearray(snapshots[0])
            bad[3*BANK+2*size]=1
            path.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"unexpected changed banks"):
                verify_sequence(baseline,steps,cold,schema,size)
            bad=bytearray(snapshots[0])
            bad[BANK+HEADER]^=1
            path.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"valid headers and CRC"):
                verify_sequence(baseline,steps,cold,schema,size)
            path.write_bytes(snapshots[0])
            # A duplicated newest payload across banks detects an aliased dump.
            bad=bytearray(baseline.read_bytes())
            bad[BANK:2*BANK]=bad[:BANK]
            alias=p/"alias.sav"
            alias.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"not distinct"):
                verify_sequence(alias,steps,cold,schema,size)
            bad=bytearray(snapshots[-1])
            bad[2*BANK+2*size]=1
            cold.write_bytes(bad)
            with self.assertRaisesRegex(ValueError,"Cold readback"):
                verify_sequence(baseline,steps,cold,schema,size)

    def test_required_visual_inventory_and_candidate(self):
        m = {"source_commit":"commit", "rom_sha256":"a"*64,
             "native_size":[160,144], "scales":[1,3], "excluded":[],
             "screens":[{"file":"title.png", "sha256":"b"*64, "page":1, "cell":1}]}
        required = {"title":["title.png"]}
        verify_manifest(m, "commit", "a"*64, required)
        for wrong in ("other", ""):
            with self.assertRaises(ValueError):
                verify_manifest(m, wrong, "a"*64, required)
        with self.assertRaises(ValueError):
            verify_manifest(m, "commit", "c"*64, required)
        with self.assertRaises(ValueError):
            verify_manifest(m, "commit", "a"*64, {"title":["missing.png"]})
        original = m["screens"][0].copy()
        for edits in ({"file":"../title.png"}, {"sha256":"bad"}, {"page":2}, {"cell":2}):
            m["screens"][0] = dict(original, **edits)
            with self.assertRaises(ValueError):
                verify_manifest(m, "commit", "a"*64, required)
        m["screens"] = [original, dict(original, cell=2)]
        with self.assertRaises(ValueError):
            verify_manifest(m, "commit", "a"*64, required)
        m["screens"] = [original]
        m["excluded"] = [{"file":"scaled.png"}]
        with self.assertRaises(ValueError):
            verify_manifest(m, "commit", "a"*64, required)

    def test_offline_gallery_preserves_original_capture_bytes(self):
        from base64 import b64decode
        from html.parser import HTMLParser
        from visual_gallery import write_gallery

        class Review(HTMLParser):
            def __init__(self):
                super().__init__()
                self.images = []
                self.groups = []
            def handle_starttag(self, tag, attrs):
                attrs = dict(attrs)
                if tag == "img":
                    self.images.append(b64decode(attrs["src"].split(",", 1)[1]))
                if tag == "figure":
                    self.groups.append(attrs["data-groups"])

        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            names = ["first.png", "second.png"]
            payloads = [b"test PNG one", b"test PNG two"]
            for name, payload in zip(names, payloads):
                (p/name).write_bytes(payload)
            manifest = {
                "source_commit": "exact", "rom_sha256": "a"*64,
                "screens": [{"file": name, "sha256": digest(p/name), "page": 1, "cell": i+1}
                            for i, name in enumerate(names)]
            }
            output = p/"review.html"
            groups = {"market": ["first.png"], "other review": ["first.png"]}
            write_gallery(manifest, p, output, groups)
            review = Review()
            review.feed(output.read_text())
            self.assertEqual(review.images, payloads)
            self.assertEqual(review.groups, ["market|other review", "other captured states"])
            self.assertIn("exact", output.read_text())
            self.assertIn("image-rendering:pixelated", output.read_text())
            # Supplemental production captures remain outside the acceptance
            # manifest; only the HTML gallery gains the extra group.
            import struct
            import zlib
            def chunk(kind, data):
                return (struct.pack(">I", len(data)) + kind + data
                        + struct.pack(">I", zlib.crc32(kind + data)))
            native = (b"\x89PNG\r\n\x1a\n"
                      + chunk(b"IHDR", struct.pack(">IIBBBBB", 160, 144, 8, 0, 0, 0, 0))
                      + chunk(b"IDAT", zlib.compress(bytes(161 * 144)))
                      + chunk(b"IEND", b""))
            q = p/"quests"
            for folder in ("catalog", "experiment", "jarek", "moon"):
                (q/folder).mkdir(parents=True)
                (q/folder/"offer.png").write_bytes(native)
            (q/"manifest.json").write_text(json.dumps({"rom_sha256": "a"*64}))
            write_gallery(manifest, p, output, groups, quest_dir=q)
            review = Review()
            review.feed(output.read_text())
            self.assertEqual(review.images, payloads + [native]*4)
            self.assertEqual(review.groups[2:], ["full production quest catalog"]*4)
            self.assertEqual(len(manifest["screens"]), 2)
            self.assertIn("dedicated controller fixture", output.read_text())
            (q/"manifest.json").write_text(json.dumps({"rom_sha256": "b"*64}))
            with self.assertRaisesRegex(ValueError, "Quest gallery ROM hash mismatch"):
                write_gallery(manifest, p, output, groups, quest_dir=q)
            (q/"manifest.json").write_text(json.dumps({"rom_sha256": "a"*64}))
            (q/"moon"/"offer.png").write_bytes(b"wrong")
            with self.assertRaisesRegex(ValueError, "Non-native quest gallery capture"):
                write_gallery(manifest, p, output, groups, quest_dir=q)
            (p/"second.png").write_bytes(b"wrong")
            with self.assertRaisesRegex(ValueError, "capture hash mismatch"):
                write_gallery(manifest, p, output, groups)


if __name__ == "__main__":
    unittest.main()
