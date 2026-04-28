from __future__ import annotations

import argparse
import os
import sys
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path


CHINESE_UNICODE_RANGES = (
    (0x2E80, 0x2EFF),   # CJK Radicals Supplement
    (0x2F00, 0x2FDF),   # Kangxi Radicals
    (0x2FF0, 0x2FFF),   # Ideographic Description Characters
    (0x3000, 0x303F),   # CJK Symbols and Punctuation
    (0x31C0, 0x31EF),   # CJK Strokes
    (0x3200, 0x32FF),   # Enclosed CJK Letters and Months
    (0x3300, 0x33FF),   # CJK Compatibility
    (0x3400, 0x4DBF),   # CJK Unified Ideographs Extension A
    (0x4E00, 0x9FFF),   # CJK Unified Ideographs
    (0xF900, 0xFAFF),   # CJK Compatibility Ideographs
    (0xFF00, 0xFFEF),   # Halfwidth and Fullwidth Forms
    (0x2F800, 0x2FA1F), # CJK Compatibility Ideographs Supplement
    (0x20000, 0x2A6DF), # CJK Unified Ideographs Extension B
    (0x2A700, 0x2B73F), # CJK Unified Ideographs Extension C
    (0x2B740, 0x2B81F), # CJK Unified Ideographs Extension D
    (0x2B820, 0x2CEAF), # CJK Unified Ideographs Extension E/F
    (0x2CEB0, 0x2EBEF), # CJK Unified Ideographs Extension F
    (0x30000, 0x3134F), # CJK Unified Ideographs Extension G
    (0x31350, 0x323AF), # CJK Unified Ideographs Extension H
)


@dataclass(frozen=True)
class Finding:
    path: Path
    item_type: str
    matched_characters: str


def contains_chinese_character(text: str) -> bool:
    return bool(extract_chinese_characters(text))


def extract_chinese_characters(text: str) -> str:
    matched_characters: list[str] = []
    seen_characters: set[str] = set()

    for char in text:
        code_point = ord(char)
        for start, end in CHINESE_UNICODE_RANGES:
            if start <= code_point <= end:
                if char not in seen_characters:
                    matched_characters.append(char)
                    seen_characters.add(char)
                break

    return "".join(matched_characters)


def inspect_path(path: Path) -> Finding | None:
    item_type = "目录" if path.is_dir() else "文件"
    matched_characters = extract_chinese_characters(path.name)
    if matched_characters:
        return Finding(path=path, item_type=item_type, matched_characters=matched_characters)
    return None


def raise_walk_error(error: OSError) -> None:
    raise error


def collect_findings(target_path: Path) -> list[Finding]:
    findings: list[Finding] = []

    root_finding = inspect_path(target_path)
    if root_finding is not None:
        findings.append(root_finding)

    if target_path.is_file():
        return findings

    for current_root, dir_names, file_names in os.walk(target_path, topdown=True, onerror=raise_walk_error):
        dir_names.sort()
        file_names.sort()

        current_dir = Path(current_root)

        for dir_name in dir_names:
            finding = inspect_path(current_dir / dir_name)
            if finding is not None:
                findings.append(finding)

        for file_name in file_names:
            finding = inspect_path(current_dir / file_name)
            if finding is not None:
                findings.append(finding)

    findings.sort(key=lambda item: (item.item_type, str(item.path).lower()))
    return findings


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="检测指定路径下名称中是否包含中文字符的文件或文件夹。"
    )
    parser.add_argument(
        "target",
        nargs="?",
        help="要扫描的文件或文件夹路径，默认使用脚本所在目录。",
    )
    return parser


def resolve_target_path(raw_target: str | None) -> Path:
    if raw_target:
        return Path(raw_target).expanduser().resolve()
    return Path(__file__).resolve().parent


def print_report(target_path: Path, findings: list[Finding]) -> None:
    print("=== 中文名称检测报告 ===")
    print(f"生成时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print(f"扫描目标: {target_path}")
    print()

    if not findings:
        print("未发现名称包含中文字符的文件或文件夹。")
        return

    print(f"发现 {len(findings)} 个名称包含中文字符的项目：")
    print()

    for item_type in ("目录", "文件"):
        scoped_items = [item for item in findings if item.item_type == item_type]
        if not scoped_items:
            continue

        print(f"[{item_type}]")
        for item in scoped_items:
            print(f"- {item.path}  ->  命中字符: {item.matched_characters}")
        print()


def main() -> int:
    parser = build_parser()
    args = parser.parse_args()
    target_path = resolve_target_path(args.target)

    if not target_path.exists():
        print(f"错误：路径不存在 -> {target_path}", file=sys.stderr)
        return 2

    findings = collect_findings(target_path)
    print_report(target_path, findings)
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())
