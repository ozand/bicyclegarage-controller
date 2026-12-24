"""Check staged files and reachable public history without transmitting contents."""

import re
import subprocess
import sys


NOREPLY = re.compile(r"[\w.+\[\]-]+@(?:users\.)?noreply\.github\.com|noreply@github\.com", re.I)
EMAIL = re.compile(r"[\w.+\[\]-]+@[\w.-]+\.[a-z]{2,}\b", re.I)
RULES = {
    "local path": r"(?:[a-z]:[\\/]|/(?:home|Users|mnt)/)[\w.-]+[\\/]",
    "device address": r"\b(?:[0-9a-f]{2}:){5}[0-9a-f]{2}\b",
    "private key": r"-----BEGIN [\w ]*PRIVATE KEY-----",
    "credential": r"\b(?:gh[pousr]_|github_pat_)[a-z0-9_]{20,}|"
                  r"""\b(?:password|api[_-]?key|token|secret)\s*[:=]\s*['"]?[\w./+-]{8,}""",
    "unreviewed sibling link": r"github\.com[/:]ozand/(?!bicyclegarage-controller(?:\.git)?\b(?![-.]))[\w.-]+",
}
CHECKS = {label: re.compile(pattern, re.I) for label, pattern in RULES.items()}
PRIVATE_FILE = re.compile(r"(^|/)(backups?|flash\.bin|\.env(?:\..*)?|id_rsa|id_ed25519)(/|$)|\.(bin|elf|pem|key|p12|pfx)$", re.I)


# Exact Git blobs of verbatim upstream notices with public attribution addresses.
NOTICES = {
    "licenses/COPYING.NEWLIB": "86827de4bcecbe78b0ae77d1e381588f9d4effc7",
    "licenses/lwIP.txt": "d5787ad4f682acf3631fb6c01375b886b52f4acd",
    "licenses/wpa_supplicant.txt": "ce871f52841bb7d5af1a0bf110439843c66b1f60",
}


def inspect_text(text):
    if any(not NOREPLY.fullmatch(mail) for mail in EMAIL.findall(text)):
        yield "personal email"
    for label, pattern in CHECKS.items():
        if pattern.search(text):
            yield label


def git(*args):
    return subprocess.check_output(["git", *args])


def check():
    if git("rev-parse", "--is-shallow-repository").strip() == b"true":
        raise SystemExit("Full history required. Fetch the complete branch before checking.")

    # Both commands return mode, object details, a tab, then a NUL-terminated path.
    entries = set()
    for raw in git("log", "-z", "--format=%H%n%ae%n%ce%n%B").split(b"\0"):
        if not raw:
            continue
        sha, author, committer, message = raw.decode(errors="replace").split("\n", 3)
        if not all(NOREPLY.fullmatch(address) for address in (author, committer)):
            yield f"{sha[:10]}: use GitHub noreply for author and committer"
        for label in inspect_text(message):
            yield f"{sha[:10]}: {label} in commit message"
        for item in git("ls-tree", "-rz", sha).split(b"\0"):
            if item:
                meta, path = item.split(b"\t", 1)
                entries.add((meta.split()[2], path))
    for item in git("ls-files", "--stage", "-z").split(b"\0"):
        if item:
            meta, path = item.split(b"\t", 1)
            entries.add((meta.split()[1], path))

    for oid, raw_path in sorted(entries):
        name = raw_path.decode(errors="replace")
        ref = oid.decode()[:10]
        if PRIVATE_FILE.search(name) or any(inspect_text(name)):
            yield f"{ref}: private file or identifying path"
            continue
        data = git("cat-file", "blob", oid.decode())
        if b"\0" in data:
            continue
        for line_no, line in enumerate(data.decode(errors="replace").splitlines(), 1):
            for label in inspect_text(line):
                if label == "personal email" and NOTICES.get(name) == oid.decode():
                    continue
                yield f"{ref}:{line_no}: {label}"


if __name__ == "__main__":
    findings = sorted(set(check()))
    for finding in findings:
        print(finding, file=sys.stderr)
    if findings:
        sys.exit(1)
    print("Public checks passed for staged files and HEAD history.")
