#!/usr/bin/env python3
# Checks the fork's own files. Upstream files are left alone so merges stay clean.
# Run from the repository root: python3 warp/lint.py

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

FORK_DOCS = ["AGENTS.md", "README.md", "SECURITY.md", "CONTRIBUTING.md",
             ".github/PULL_REQUEST_TEMPLATE.md"]
FORK_DOC_GLOBS = ["warp/*.md", "docs/*.md"]
FORK_CODE_GLOBS = ["src/base/bittorrent/warp*.h", "src/base/bittorrent/warp*.cpp",
                   "warp/*.sh", "warp/*.py"]
FORK_WORKFLOWS = ["auto_merge_dependabot", "auto_update", "build_wireproxy", "cancel_closed_pr",
                  "release", "update_appimage_tools", "update_warp_helpers"]

# The warp-merge-gate ruleset waits on these job names. Other workflows also
# have a "Check" job, so match the file too.
REQUIRED_JOBS = {"ci_file_health.yaml": "Check", "ci_ubuntu.yaml": "Build result"}
REPO_BLOB = re.compile(r"github\.com/Project516/qbittorrent-warp/blob/warp/([^\s)#\"']+)(?:#([\w-]+))?")

DASHES = re.compile("[\u2013\u2014]")
HISTORY = re.compile(r"used\sto\sbe|was\schanged\sto|before\sthis\schange", re.I)
VERSIONED = re.compile(r"\b(Qt|libtorrent|Boost|OpenSSL|zlib|CMake|Ninja|Python|Go|wgcf|wireproxy)"
                       r"\s+v?\d+(\.\d+)*\b")
LINK = re.compile(r"\[[^\]]*\]\(([^)\s]+)\)")
HOOK_MARKER = "WARP fork:"
OLD_MARKER = "qBittorrent-WARP:"

errors = []


def fail(path, line, msg):
    errors.append(f"{path.relative_to(ROOT)}:{line}: {msg}")


def tracked(patterns):
    out = subprocess.run(["git", "ls-files", "--", *patterns], cwd=ROOT,
                         capture_output=True, text=True, check=True).stdout
    return [ROOT / p for p in out.splitlines() if (ROOT / p).is_file()]


def fork_docs():
    return tracked(FORK_DOCS + FORK_DOC_GLOBS)


def fork_files():
    workflows = [f".github/workflows/{w}.yaml" for w in FORK_WORKFLOWS]
    return fork_docs() + tracked(FORK_CODE_GLOBS + workflows)


def unfenced(text):
    """The text with fenced code blocks blanked, keeping line numbers."""
    lines, fenced = [], False
    for line in text.splitlines():
        if line.lstrip().startswith("```"):
            fenced = not fenced
            lines.append("")
        else:
            lines.append("" if fenced else line)
    return "\n".join(lines)


def without_code(text):
    return re.sub(r"`[^`\n]*`", "", unfenced(text))


def slug(heading):
    heading = re.sub(r"[^\w\- ]", "", heading.replace("`", "").strip().lower())
    return heading.replace(" ", "-")


def anchors(path):
    found, seen = set(), {}
    for line in unfenced(path.read_text(encoding="utf-8")).splitlines():
        if match := re.match(r"#+\s+(.*)", line):
            base = slug(match.group(1))
            count = seen.get(base, 0)
            seen[base] = count + 1
            found.add(base if count == 0 else f"{base}-{count}")
    return found


def check_text(path):
    text = path.read_text(encoding="utf-8")
    is_doc = path.suffix == ".md"
    for number, line in enumerate(text.splitlines(), 1):
        if DASHES.search(line):
            fail(path, number, "en or em dash; use a period, comma or hyphen")
        if not is_doc and HISTORY.search(line):
            fail(path, number, "comment narrates history; describe the current code")


def check_doc(path):
    if path.name == "THIRD-PARTY-NOTICES.md":
        return
    text = without_code(path.read_text(encoding="utf-8"))
    for number, line in enumerate(text.splitlines(), 1):
        if match := VERSIONED.search(line):
            fail(path, number, f"'{match.group(0)}' copies a version; name the file that sets it")
    for link in LINK.finditer(text):
        target = link.group(1)
        number = text.count("\n", 0, link.start(1)) + 1
        if not re.match(r"[a-z]+:", target):
            file_part, _, anchor = target.partition("#")
            dest = (path.parent / file_part).resolve() if file_part else path
            if not dest.exists():
                fail(path, number, f"broken link '{target}'")
            elif anchor and dest.suffix == ".md" and anchor not in anchors(dest):
                fail(path, number, f"no heading for '#{anchor}' in {dest.relative_to(ROOT)}")


def check_hooks():
    upstream = [p for p in tracked(["src/*.cpp", "src/*.h", "src/*CMakeLists.txt", "CMakeLists.txt"])
                if not p.name.startswith("warp")]
    for path in upstream:
        text = path.read_text(encoding="utf-8", errors="replace")
        for number, line in enumerate(text.splitlines(), 1):
            if OLD_MARKER in line:
                fail(path, number, f"mark fork hooks with '{HOOK_MARKER}'")
        if re.search(r'#include "(base/bittorrent/)?warp\w+\.h"', text) and HOOK_MARKER not in text:
            fail(path, 1, f"uses fork code but has no '{HOOK_MARKER}' hook comment")


def check_pins():
    engine = ROOT / "src/base/bittorrent/warpengine.cpp"
    notices = ROOT / "warp/THIRD-PARTY-NOTICES.md"
    cpp = engine.read_text(encoding="utf-8")
    text = notices.read_text(encoding="utf-8")

    cpp_sums = set(re.findall(r'u"([0-9a-f]{64})"', cpp))
    notice_sums = set(re.findall(r"\b[0-9a-f]{64}\b", text))
    for missing in sorted(cpp_sums - notice_sums):
        fail(notices, 1, f"SHA-256 {missing} from warpengine.cpp is missing")
    for extra in sorted(notice_sums - cpp_sums):
        fail(notices, 1, f"SHA-256 {extra} is not pinned in warpengine.cpp")

    for tool, license_name in (("wgcf", "MIT"), ("wireproxy", "ISC")):
        pinned = re.search(rf"// {tool} (\S+) - {license_name}", cpp)
        listed = re.search(rf"github\.com/\S+/{tool}>\n\* Version: v(\S+)", text)
        if not pinned or not listed or pinned.group(1) != listed.group(1):
            fail(notices, 1, f"{tool} version does not match warpengine.cpp")


def check_required_jobs():
    for name, job in REQUIRED_JOBS.items():
        workflow = ROOT / ".github/workflows" / name
        text = workflow.read_text(encoding="utf-8") if workflow.is_file() else ""
        if job not in re.findall(r"^    name:\s*(.+?)\s*$", text, re.M):
            errors.append(f".github/workflows/{name}: no job named '{job}'; the merge ruleset requires it")


def check_repo_links(path):
    """Links into this repo's default branch, such as the ones in published release notes."""
    text = path.read_text(encoding="utf-8")
    for link in REPO_BLOB.finditer(text):
        number = text.count("\n", 0, link.start()) + 1
        dest = ROOT / link.group(1)
        if not dest.exists():
            fail(path, number, f"broken link to '{link.group(1)}'")
        elif link.group(2) and dest.suffix == ".md" and link.group(2) not in anchors(dest):
            fail(path, number, f"no heading for '#{link.group(2)}' in {link.group(1)}")


def main():
    for path in fork_files():
        check_text(path)
        check_repo_links(path)
    for path in fork_docs():
        check_doc(path)
    check_hooks()
    check_pins()
    check_required_jobs()
    for error in errors:
        print(error)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
