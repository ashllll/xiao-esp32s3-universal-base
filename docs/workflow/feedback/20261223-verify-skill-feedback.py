"""Static verification for the 2026-12-23 skill feedback edits."""
from __future__ import annotations

import hashlib
import os
import re
import sys
from pathlib import Path

BACKUP_ROOT = Path(os.environ.get("DSH_SKILL_BACKUP_ROOT") or (Path.home() / ".dsh/skill-backups/xiao-feedback-20261223"))
SKILLS_ROOT = Path(os.environ.get("DSH_SKILLS_ROOT") or (Path.home() / ".dsh/skills"))
SKILLS = ["easyeda-pro-design", "hw-review", "lceda-layout-skill"]
MD_LINK = re.compile(r"\[[^\]]*\]\(([^)]+)\)")

errors: list[str] = []
warnings: list[str] = []
changed: list[Path] = []
added: list[Path] = []


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def local_links(text: str, path: Path, root: Path) -> set[str]:
    broken: set[str] = set()
    for raw in MD_LINK.findall(text):
        target = raw.strip()
        if target.startswith("<") and target.endswith(">"):
            target = target[1:-1]
        if not target or target.startswith(("http://", "https://", "mailto:", "#", "data:")):
            continue
        target = target.split("#", 1)[0]
        if not target:
            continue
        candidate = (path.parent / target).resolve() if not Path(target).is_absolute() else Path(target)
        if not candidate.exists():
            broken.add(raw)
    return broken


for skill in SKILLS:
    backup = BACKUP_ROOT / skill
    current = SKILLS_ROOT / skill
    if not backup.is_dir() or not current.is_dir():
        errors.append(f"missing backup or skill dir: {skill}")
        continue
    def ignored(p: Path) -> bool:
        return any(part in {".git", "__pycache__", ".pytest_cache", ".mypy_cache"} for part in p.parts) or p.suffix == ".pyc"

    backup_files = {p.relative_to(backup) for p in backup.rglob("*") if p.is_file() and not ignored(p)}
    current_files = {p.relative_to(current) for p in current.rglob("*") if p.is_file() and not ignored(p)}
    for rel in sorted(backup_files - current_files):
        errors.append(f"removed file: {skill}/{rel}")
    for rel in sorted(current_files - backup_files):
        added.append(current / rel)
    for rel in sorted(backup_files & current_files):
        if sha(backup / rel) != sha(current / rel):
            changed.append(current / rel)

for path in changed + added:
    raw = path.read_bytes()
    if b"\x00" in raw:
        errors.append(f"NUL byte in {path.name}")
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        errors.append(f"not UTF-8: {path}: {exc}")
        continue
    if path.suffix.lower() != ".md":
        continue
    rel = None
    for skill in SKILLS:
        root = (SKILLS_ROOT / skill).resolve()
        try:
            rel = path.resolve().relative_to(root)
            break
        except ValueError:
            continue
    if rel is None:
        continue
    backup = BACKUP_ROOT / skill / rel
    broken_new = local_links(text, path, backup.parent)
    broken_old = local_links(backup.read_text(encoding="utf-8"), backup, backup.parent) if backup.exists() else set()
    for link in sorted(broken_new - broken_old):
        errors.append(f"new broken local link in {skill}/{rel}: {link}")
    if text.count("```") % 2 != 0:
        errors.append(f"unbalanced code fence in {skill}/{rel}")

for skill, expected_name in [("easyeda-pro-design", "easyeda-pro-design"), ("hw-review", "hw-review"), ("lceda-layout-skill", "lceda-layout-skill")]:
    p = SKILLS_ROOT / skill / "SKILL.md"
    text = p.read_text(encoding="utf-8")
    if not text.startswith("---\n") or "\n---\n" not in text[4:]:
        errors.append(f"frontmatter malformed: {skill}/SKILL.md")
    else:
        fm = text.split("\n---\n", 1)[0]
        m = re.search(r"^name:\s*(\S+)", fm, re.M)
        if not m or m.group(1) != expected_name:
            errors.append(f"frontmatter name mismatch: {skill}/SKILL.md")

print("CHANGED FILES:")
for p in sorted(changed):
    print("  M", p)
print("ADDED FILES:")
for p in sorted(added):
    print("  A", p)
print(f"TOTAL changed={len(changed)} added={len(added)} errors={len(errors)} warnings={len(warnings)}")
for e in errors:
    print("ERROR:", e)
for w in warnings:
    print("WARN:", w)
sys.exit(1 if errors else 0)
