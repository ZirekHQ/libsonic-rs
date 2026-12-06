"""Bounds how far the fork's goldens may diverge from upstream waywardgeek/sonic.

usage: check_upstream.py FORK.tsv UPSTREAM.tsv

Only the identity path (speed 1, pitch 1) must match byte for byte. Every "sr"
matrix row with non-empty upstream output may only run longer than upstream, by
at most MAX_GROWTH. Other rows are not checked.
"""

import sys

MAX_GROWTH = 1.05


def read(path):
    with open(path, encoding="utf-8") as f:
        return {k: (int(n), h) for k, n, h in (line.rstrip("\n").split("\t") for line in f)}


def is_identity(case_id):
    parts = case_id.split("-")
    return len(parts) == 5 and parts[2] == "s1" and parts[3] == "p1"


def problems(fork, upstream):
    if fork.keys() != upstream.keys():
        return [f"case ids differ: {sorted(fork.keys() ^ upstream.keys())[:5]}"]
    found = []
    for case_id, (fork_len, fork_hash) in fork.items():
        up_len, up_hash = upstream[case_id]
        if is_identity(case_id):
            if (fork_len, fork_hash) != (up_len, up_hash):
                found.append(f"{case_id}: identity path differs from upstream")
        elif case_id.startswith("sr") and up_len > 0:
            ratio = fork_len / up_len
            if not 1.0 <= ratio <= MAX_GROWTH:
                found.append(f"{case_id}: length ratio {ratio:.4f} outside [1, {MAX_GROWTH}]")
    return found


def main(argv):
    if len(argv) != 3:
        print(__doc__, file=sys.stderr)
        return 2
    fork, upstream = read(argv[1]), read(argv[2])
    found = problems(fork, upstream)
    for line in found[:40]:
        print(line)
    identity = sum(1 for k in fork if is_identity(k))
    print(f"{identity} identity rows equal upstream; {len(found)} problems")
    if identity == 0:
        print("no identity rows found: the case id format may have changed", file=sys.stderr)
        return 1
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
