#!/usr/bin/env python3
"""Medallion of Planetographia's splash, in the family style: the ring and helpers of uranographia/tools/splash_art.py.

Usage: tools/planeto_art.py OUT_DIR        (URANOGRAPHIA=path to a copy of the uranographia repo, default ../uranographia)
   ->  OUT_DIR/planetographia-a.svg (the chosen one: Jupiter in front, Saturn behind), -b and -c (the other proposals)
Then: cp OUT_DIR/planetographia-a.svg art/splash/planetographia.svg && make art
"""
import math, os, random, sys
OUT = sys.argv[1]
sys.argv = [sys.argv[0], '/nonexistent', OUT]
URA = os.environ.get('URANOGRAPHIA', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'uranographia'))
sys.path.insert(0, os.path.join(URA, 'tools'))
import splash_art as A
from splash_art import C, R, RI, GOLD, GOLD2, CREAM, D, save, polyline

JUP_DEFS = '''<radialGradient id="jup" cx="42%" cy="40%" r="62%">
  <stop offset="0" stop-color="#f4e6c4"/><stop offset="0.75" stop-color="#e0c38c"/><stop offset="1" stop-color="#a98450"/></radialGradient>
<radialGradient id="sat" cx="42%" cy="38%" r="62%">
  <stop offset="0" stop-color="#f3e4bd"/><stop offset="0.8" stop-color="#d9bd84"/><stop offset="1" stop-color="#a7844c"/></radialGradient>
<radialGradient id="limbdark" cx="50%" cy="50%" r="50%">
  <stop offset="0.65" stop-color="#000" stop-opacity="0"/><stop offset="1" stop-color="#1a1006" stop-opacity="0.45"/></radialGradient>
<filter id="blur2"><feGaussianBlur stdDeviation="2.2"/></filter>
<filter id="blur4"><feGaussianBlur stdDeviation="4"/></filter>'''


def jupiter(cx, cy, rj, cid, rnd, detail=True):
    """Jupiter seen with north up: oblate disc, belts, festoons, the Great Red Spot in the south."""
    ry = rj * 0.935
    o = [f'<clipPath id="{cid}"><ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rj}" ry="{ry:.1f}"/></clipPath>',
         f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rj}" ry="{ry:.1f}" fill="url(#jup)"/>',
         f'<g clip-path="url(#{cid})">']
    # belts: (centre latitude as fraction of ry, half-width, colour, opacity)  south is +y
    belts = [(-0.80, 0.20, '#9c7a52', 0.35), (-0.50, 0.06, '#8a6440', 0.55), (-0.26, 0.10, '#7e5434', 0.80),
             (0.20, 0.11, '#7e5434', 0.80), (0.42, 0.04, '#8a6440', 0.55), (0.78, 0.22, '#9c7a52', 0.35)]
    for (lat, hw, col, op) in belts:
        y0 = cy + lat * ry
        pts_t, pts_b = [], []
        for k in range(0, 41):
            x = cx - rj + 2 * rj * k / 40
            w1 = 1.2 * math.sin(k * 0.9 + lat * 7) + 0.8 * math.sin(k * 2.3 + lat * 3)
            w2 = 1.2 * math.sin(k * 1.1 + lat * 5) + 0.8 * math.cos(k * 1.9 + lat * 4)
            pts_t.append((x, y0 - hw * ry + w1)); pts_b.append((x, y0 + hw * ry + w2))
        d = 'M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts_t) + ' L' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in reversed(pts_b)) + ' Z'
        o.append(f'<path d="{d}" fill="{col}" fill-opacity="{op}"/>')
    if detail:
        # festoons hanging from the North Equatorial Belt into the zone
        for k in range(7):
            x = cx - rj * 0.8 + k * rj * 0.27
            y = cy - 0.16 * ry
            o.append(f'<path d="M{x:.1f},{y:.1f} q{rj*0.05:.1f},{rj*0.12:.1f} {rj*0.13:.1f},{rj*0.09:.1f}" fill="none" stroke="#7e5434" stroke-width="1" stroke-opacity="0.6"/>')
        # white ovals in the south
        for k in range(4):
            x = cx - rj * 0.5 + k * rj * 0.33
            o.append(f'<ellipse cx="{x:.1f}" cy="{cy + 0.58 * ry:.1f}" rx="{rj*0.045:.1f}" ry="{rj*0.025:.1f}" fill="#f6ead0" fill-opacity="0.8"/>')
    # Great Red Spot, sitting in a hollow of the South Equatorial Belt
    gx, gy = cx + rj * 0.28, cy + 0.33 * ry
    o.append(f'<ellipse cx="{gx:.1f}" cy="{gy:.1f}" rx="{rj*0.20:.1f}" ry="{rj*0.10:.1f}" fill="#f1dfc0"/>')
    o.append(f'<ellipse cx="{gx:.1f}" cy="{gy:.1f}" rx="{rj*0.15:.1f}" ry="{rj*0.075:.1f}" fill="#b3532e" stroke="#7a3418" stroke-width="0.8"/>')
    o.append(f'<ellipse cx="{gx - rj*0.02:.1f}" cy="{gy - rj*0.01:.1f}" rx="{rj*0.07:.1f}" ry="{rj*0.03:.1f}" fill="#cf7a4c" fill-opacity="0.7"/>')
    # stipple, as in the engraved discs of the family
    for _ in range(int(rj * 4)):
        a, rr = rnd.uniform(0, 2 * math.pi), math.sqrt(rnd.uniform(0, 1))
        o.append(f'<circle cx="{cx + rr*rj*math.cos(a):.1f}" cy="{cy + rr*ry*math.sin(a):.1f}" r="0.4" fill="#6a4a28" fill-opacity="0.35"/>')
    o.append(f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rj}" ry="{ry:.1f}" fill="url(#limbdark)"/>')
    o.append('</g>')
    o.append(f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rj}" ry="{ry:.1f}" fill="none" stroke="{GOLD}" stroke-width="1.4"/>')
    return o


def saturn(cx, cy, rs, tilt, cid, rot=-12):
    """Saturn with its rings open by `tilt` (ratio b/a), the far half of the rings behind the globe."""
    ry = rs * 0.90
    ra = rs * 2.25
    o = [f'<g transform="rotate({rot} {cx:.1f} {cy:.1f})">']

    def ring(a, b, col, w, half):
        # half: 'back' (upper arc, y<cy) or 'front'
        if half == 'back':
            return f'<path d="M{cx - a:.1f},{cy:.1f} A{a:.1f},{b:.1f} 0 0 1 {cx + a:.1f},{cy:.1f}" fill="none" stroke="{col}" stroke-width="{w}"/>'
        return f'<path d="M{cx - a:.1f},{cy:.1f} A{a:.1f},{b:.1f} 0 0 0 {cx + a:.1f},{cy:.1f}" fill="none" stroke="{col}" stroke-width="{w}"/>'
    rings = [(1.95, '#d8c08a', rs * 0.20), (1.62, '#efdcae', rs * 0.26), (1.36, '#9a8358', rs * 0.12)]
    for half in ('back', 'front'):
        if half == 'front':
            # globe with its belts, between the two halves of the rings
            o.append(f'<clipPath id="{cid}"><ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rs}" ry="{ry:.1f}"/></clipPath>')
            o.append(f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rs}" ry="{ry:.1f}" fill="url(#sat)"/>')
            o.append(f'<g clip-path="url(#{cid})">')
            for (lat, hw, op) in ((-0.62, 0.20, 0.25), (-0.30, 0.07, 0.45), (0.18, 0.12, 0.35), (0.55, 0.15, 0.25)):
                o.append(f'<rect x="{cx - rs:.1f}" y="{cy + (lat - hw) * ry:.1f}" width="{2*rs:.1f}" height="{2*hw*ry:.1f}" fill="#8f6c40" fill-opacity="{op}"/>')
            # shadow of the rings on the globe
            o.append(f'<path d="M{cx - rs*1.1:.1f},{cy + rs*0.05:.1f} A{ra*0.62:.1f},{ra*0.62*tilt:.1f} 0 0 0 {cx + rs*1.1:.1f},{cy + rs*0.05:.1f}" fill="none" stroke="#3a2a14" stroke-width="{rs*0.08:.1f}" stroke-opacity="0.55"/>')
            o.append(f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="{rs}" ry="{ry:.1f}" fill="url(#limbdark)"/>')
            o.append('</g>')
        for (f, col, w) in rings:
            o.append(ring(ra * f / 1.95, ra * f / 1.95 * tilt, col, f'{w:.1f}', half))
        # Cassini division
        o.append(ring(ra * 1.80 / 1.95, ra * 1.80 / 1.95 * tilt, '#1a2236', f'{rs*0.05:.1f}', half))
        o.append(ring(ra * 2.06 / 1.95, ra * 2.06 / 1.95 * tilt, GOLD, '0.8', half))
    o.append('</g>')
    return o


def stars(rnd, n, avoid):
    o = []
    for _ in range(n):
        a, rr = rnd.uniform(0, 2 * math.pi), rnd.uniform(0, RI - 3)
        x, y = C + rr * math.cos(a), C + rr * math.sin(a)
        if any(math.hypot(x - ax, y - ay) < ar for ax, ay, ar in avoid): continue
        o.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{rnd.choice([0.6, 0.8, 1.1])}" fill="{CREAM}"/>')
    return o


def film_frame(x, y, w, h, rot, inner):
    """A video frame: a dark rectangle with gold edge and sprocket holes above and below."""
    o = [f'<g transform="rotate({rot} {x + w/2:.1f} {y + h/2:.1f})">',
         f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="#101a2e" stroke="{GOLD}" stroke-width="1"/>']
    o += inner
    o.append('</g>')
    return o


# --- A: Jupiter in front, Saturn behind (the two planets of the brief)
def planeto_a():
    rnd = random.Random(7)
    out = stars(rnd, 45, [(C - 18, C + 16, 92), (C + 70, C - 62, 70)])
    out += saturn(C + 66, C - 64, 30, 0.36, 'sclipA', rot=-18)
    out += jupiter(C - 18, C + 18, 84, 'jclipA', rnd)
    # Io and its shadow on the disc
    out.append(f'<circle cx="{C + 92:.1f}" cy="{C + 52:.1f}" r="3.2" fill="#f1e2b0" stroke="{GOLD}" stroke-width="0.6"/>')
    save('planetographia-a', '\n'.join(out), JUP_DEFS)


# --- B: a strip of video frames curving under Jupiter, the stack converging to one sharp disc
def planeto_b():
    rnd = random.Random(11)
    out = stars(rnd, 40, [(C, C - 8, 92)])
    # the film strip, bent along an arc at the bottom of the medallion
    rr0, n = 104, 7
    for k in range(n):
        ang = 90 + (k - (n - 1) / 2) * 17
        a = ang * D
        x, y = C + rr0 * math.cos(a), C + rr0 * math.sin(a)
        w, h = 30, 22
        inner = [f'<circle cx="{x:.1f}" cy="{y:.1f}" r="7" fill="#d8bd86" fill-opacity="{0.45 + 0.08*abs(k-3)}" filter="url(#blur2)" transform="translate({rnd.uniform(-3,3):.1f},{rnd.uniform(-2,2):.1f})"/>']
        for s in range(4):
            inner.append(f'<rect x="{x - w/2 + 3 + s*7:.1f}" y="{y - h/2 - 5:.1f}" width="3" height="2.4" fill="{GOLD}"/>')
            inner.append(f'<rect x="{x - w/2 + 3 + s*7:.1f}" y="{y + h/2 + 2.6:.1f}" width="3" height="2.4" fill="{GOLD}"/>')
        out += film_frame(x - w / 2, y - h / 2, w, h, ang - 90, inner)
    # ghost discs (the frames before stacking), then the sharp result
    for (dx, dy, op) in ((-9, 4, 0.18), (7, -6, 0.18), (3, 8, 0.15)):
        out.append(f'<circle cx="{C + dx:.1f}" cy="{C - 20 + dy:.1f}" r="68" fill="#e0c38c" fill-opacity="{op}" filter="url(#blur4)"/>')
    out += jupiter(C, C - 20, 66, 'jclipB', rnd)
    save('planetographia-b', '\n'.join(out), JUP_DEFS)


# --- C: Saturn alone, large, with the strip of frames as a diagonal behind it
def planeto_c():
    rnd = random.Random(13)
    out = stars(rnd, 50, [(C, C, 70)])
    for k in range(-4, 5):
        cx, cy = C + k * 34, C + k * 20 + 6
        inner = [f'<ellipse cx="{cx:.1f}" cy="{cy:.1f}" rx="10" ry="4" fill="none" stroke="#cdb27a" stroke-opacity="0.35" stroke-width="1.6" filter="url(#blur2)"/>']
        out += film_frame(cx - 15, cy - 11, 30, 22, 30, inner)
    out += saturn(C, C, 50, 0.38, 'sclipC', rot=-14)
    save('planetographia-c', '\n'.join(out), JUP_DEFS)


if __name__ == '__main__':
    planeto_a(); planeto_b(); planeto_c()
