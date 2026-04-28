from __future__ import annotations

import io
import tempfile
import unittest
from pathlib import Path
from contextlib import redirect_stdout

from python.tools.detect_chinese_names import (
    collect_findings,
    contains_chinese_character,
    extract_chinese_characters,
    print_report,
)


class ContainsChineseCharacterTests(unittest.TestCase):
    def test_detects_cjk_ideographs(self) -> None:
        self.assertTrue(contains_chinese_character("中文.txt"))

    def test_detects_fullwidth_punctuation(self) -> None:
        self.assertTrue(contains_chinese_character("screenshot_2026-04-27_19-45-58！.png"))

    def test_ignores_ascii_only_names(self) -> None:
        self.assertFalse(contains_chinese_character("plain-file-name.txt"))

    def test_extracts_unique_matched_characters_in_order(self) -> None:
        self.assertEqual(extract_chinese_characters("中！文中！.txt"), "中！文")


class CollectFindingsTests(unittest.TestCase):
    def test_collects_only_matching_paths(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            (root / "plain-dir").mkdir()
            (root / "中文目录").mkdir()
            (root / "plain.txt").write_text("", encoding="utf-8")
            (root / "含中文.txt").write_text("", encoding="utf-8")
            (root / "screenshot_2026-04-27_19-45-58！.png").write_text("", encoding="utf-8")

            findings = collect_findings(root)
            found_paths = {item.path.name for item in findings}

            self.assertEqual(
                found_paths,
                {
                    "中文目录",
                    "含中文.txt",
                    "screenshot_2026-04-27_19-45-58！.png",
                },
            )

            matched_by_name = {item.path.name: item.matched_characters for item in findings}
            self.assertEqual(matched_by_name["中文目录"], "中文目录")
            self.assertEqual(matched_by_name["含中文.txt"], "含中文")
            self.assertEqual(
                matched_by_name["screenshot_2026-04-27_19-45-58！.png"],
                "！",
            )

    def test_detects_target_file_when_given_a_file_path(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            target_file = Path(temp_dir) / "单文件.txt"
            target_file.write_text("", encoding="utf-8")

            findings = collect_findings(target_file)

            self.assertEqual(len(findings), 1)
            self.assertEqual(findings[0].path, target_file)
            self.assertEqual(findings[0].item_type, "文件")
            self.assertEqual(findings[0].matched_characters, "单文件")


class PrintReportTests(unittest.TestCase):
    def test_report_includes_matched_characters(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            target_file = root / "screenshot_2026-04-27_19-45-58！.png"
            target_file.write_text("", encoding="utf-8")
            findings = collect_findings(root)

            stdout = io.StringIO()
            with redirect_stdout(stdout):
                print_report(root, findings)

            report = stdout.getvalue()
            self.assertIn("命中字符: ！", report)
            self.assertIn(str(target_file), report)


if __name__ == "__main__":
    unittest.main()
