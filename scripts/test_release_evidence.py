#!/usr/bin/env python3
"""Small negative tests for exact-matrix and software-evidence validation."""
import json
from pathlib import Path
import tempfile
import unittest

from summarize_playthrough import expected_matrix, load
from write_acceptance_record import record, digest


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

    def test_commit_and_rom_atlas_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p/"starport-trader.gbc").write_bytes(b"test ROM")
            (p/"source.zip").write_bytes(b"test source")
            (p/"source-commit.txt").write_text("exact\n")
            manifest = {"source_commit": "exact", "rom_sha256": digest(p/"starport-trader.gbc"),
                        "screens": [{"file": "screen.png"}]}
            (p/"manifest.json").write_text(json.dumps(manifest))
            record(p, p, p/"out", "exact", "https://example.test/run")
            self.assertFalse(json.loads((p/"out/software-acceptance.json").read_text())["hardware_verified"])
            manifest["rom_sha256"] = "wrong"
            (p/"manifest.json").write_text(json.dumps(manifest))
            with self.assertRaises(ValueError):
                record(p, p, p/"bad", "exact", "https://example.test/run")
            with self.assertRaises(ValueError):
                record(p, p, p/"bad", "wrong", "https://example.test/run")


if __name__ == "__main__":
    unittest.main()
