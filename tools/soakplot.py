#!/usr/bin/env python3
"""Plot RSS and CPU per process from the supervisor's hourly `soak:` lines.

Usage: tools/soakplot.py <journal.txt> <out.svg>
Standard library only (no matplotlib on the lab machines). Evaluation
tooling, not part of the product.
"""
import re
import sys

PROCS = ["hub", "micd", "pird", "camd", "supervisor"]
COLORS = {"hub": "#1f77b4", "micd": "#d62728", "pird": "#2ca02c",
          "camd": "#9467bd", "supervisor": "#7f7f7f"}


def parse(path):
    rows = []  # (hours, {proc: (rss_kB, cpu_ms, pid)})
    with open(path) as f:
        for line in f:
            if "sup: soak:" not in line:
                continue
            up = int(re.search(r"up=(\d+)s", line).group(1))
            d = {"supervisor": (int(re.search(r"self_rss=(\d+)", line).group(1)),
                                int(re.search(r"self_cpu=(\d+)", line).group(1)), 0)}
            for m in re.finditer(r"(\w+)=pid:(\d+),rss:(\d+)kB,cpu:(\d+)ms", line):
                d[m.group(1)] = (int(m.group(3)), int(m.group(4)), int(m.group(2)))
            rows.append((up / 3600.0, d))
    return rows


def cpu_pct(rows, p):
    """CPU % of one core per hour; skips an hour where the pid changed
    (a restarted child's CPU counter starts again at 0)."""
    out = []
    for (h0, a), (h1, b) in zip(rows, rows[1:]):
        if p in a and p in b and a[p][2] == b[p][2]:
            out.append((h1, 100.0 * (b[p][1] - a[p][1]) / ((h1 - h0) * 3600e3)))
    return out


def panel(y0, title, ylabel, series, ymax, yticks):
    W, H, L, T = 760, 230, 70, 30
    s = [f'<text x="{L}" y="{y0 + 18}" font-size="14" font-weight="bold">{title}</text>']
    top, bot = y0 + T, y0 + T + H - 50
    sx = lambda h: L + (h / 48.0) * (W - L - 130)
    sy = lambda v: bot - (v / ymax) * (bot - top)
    s.append(f'<line x1="{L}" y1="{bot}" x2="{sx(48)}" y2="{bot}" stroke="black"/>')
    s.append(f'<line x1="{L}" y1="{top}" x2="{L}" y2="{bot}" stroke="black"/>')
    for t in yticks:
        s.append(f'<line x1="{L}" y1="{sy(t)}" x2="{sx(48)}" y2="{sy(t)}" stroke="#ddd"/>')
        s.append(f'<text x="{L - 6}" y="{sy(t) + 4}" font-size="11" text-anchor="end">{t:g}</text>')
    for h in range(0, 49, 6):
        s.append(f'<text x="{sx(h)}" y="{bot + 16}" font-size="11" text-anchor="middle">{h}</text>')
    s.append(f'<text x="{sx(24)}" y="{bot + 32}" font-size="11" text-anchor="middle">hours since start</text>')
    s.append(f'<text x="14" y="{(top + bot) / 2}" font-size="11" transform="rotate(-90 14 {(top + bot) / 2})" text-anchor="middle">{ylabel}</text>')
    for i, (p, pts) in enumerate(series):
        if not pts:
            continue
        path = " ".join(f"{sx(h):.1f},{sy(v):.1f}" for h, v in pts)
        s.append(f'<polyline points="{path}" fill="none" stroke="{COLORS[p]}" stroke-width="2"/>')
        s.append(f'<text x="{sx(48) + 10}" y="{top + 14 + 16 * i}" font-size="12" fill="{COLORS[p]}">{p}</text>')
    return s


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: soakplot.py <journal.txt> <out.svg>")
    rows = parse(sys.argv[1])
    if not rows:
        sys.exit("no soak: lines found")
    rss = [(p, [(h, d[p][0] / 1024.0) for h, d in rows if p in d]) for p in PROCS]
    cpu = [(p, cpu_pct(rows, p)) for p in PROCS]
    body = ['<rect width="100%" height="100%" fill="white"/>']
    body += panel(0, f"RSS per process, {len(rows)} hourly soak lines", "RSS (MB)",
                  rss, 4.5, [0, 1, 2, 3, 4])
    body += panel(240, "CPU per process, each hour", "CPU (% of one core)",
                  cpu, 0.4, [0, 0.1, 0.2, 0.3, 0.4])
    with open(sys.argv[2], "w") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" width="760" height="500" '
                'font-family="sans-serif">\n' + "\n".join(body) + "\n</svg>\n")
    for p, pts in cpu:
        if pts:
            v = [x for _, x in pts]
            print(f"{p}: cpu/hour min {min(v):.3f}% max {max(v):.3f}% (n={len(v)})")


if __name__ == "__main__":
    main()
