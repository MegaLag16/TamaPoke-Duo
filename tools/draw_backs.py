#!/usr/bin/env python3
"""Original battle backgrounds, drawn entirely by this script: 240x112, day and night.
Nothing is traced, sampled or downloaded.  python3 tools/draw_backs.py [outdir], then tools/gen_backs.py"""
import math, random, sys, os
import numpy as np
from PIL import Image
W, H = 240, 112
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "backs")
hx = lambda s: tuple(int(s[i:i+2], 16) for i in (0, 2, 4))
def ramp(s): return [hx(c) for c in s.split()]

class Art:
    def __init__(s, seed): s.a = np.zeros((H, W, 3), np.uint8); s.r = random.Random(seed)
    def px(s, x, y, c):
        x = int(x); y = int(y)
        if 0 <= x < W and 0 <= y < H: s.a[y, x] = c
    def rect(s, x, y, w, h, c): s.a[max(0, int(y)):max(0, int(y+h)), max(0, int(x)):max(0, int(x+w))] = c
    def ell(s, cx, cy, rx, ry, c, ymax=H, ymin=0):
        for y in range(max(ymin, int(cy-ry)), min(ymax, int(cy+ry)+1)):
            t = 1-((y-cy)/ry)**2
            if t <= 0: continue
            k = rx*math.sqrt(t); s.rect(round(cx-k), y, max(1, round(2*k)), 1, c)
    def poly(s, pts, c):
        ys = [p[1] for p in pts]
        for y in range(max(0, int(min(ys))), min(H, int(max(ys))+1)):
            xs = []
            for (x1, y1), (x2, y2) in zip(pts, pts[1:]+pts[:1]):
                if (y1 <= y+.5) != (y2 <= y+.5): xs.append(x1+(y+.5-y1)*(x2-x1)/(y2-y1))
            xs.sort()
            for p, q in zip(xs[::2], xs[1::2]): s.rect(round(p), y, max(1, round(q)-round(p)), 1, c)
    def line(s, x1, y1, x2, y2, c, w=1):
        n = int(max(abs(x2-x1), abs(y2-y1), 1))
        for i in range(n+1): s.rect(round(x1+(x2-x1)*i/n), round(y1+(y2-y1)*i/n), w, 1, c)
    def noise(s, base, *waves):
        ph = [(a, f, s.r.random()*6.28) for a, f in waves]
        return [base+sum(a*math.sin(x*f+p) for a, f, p in ph) for x in range(W)]
    def below(s, h, c):
        for x in range(W):
            y = max(0, round(h[x])); s.a[y:, x] = c
    def sky(s, cols, bottom):
        """flat bands with a broken, stepped edge so it reads as pixel clusters"""
        n = len(cols)
        for i, c in enumerate(cols): s.rect(0, i*bottom/n, W, bottom, c)
        for i in range(1, n):
            y = round(i*bottom/n)
            x = s.r.randint(0, 20)
            while x < W:
                w = s.r.randint(6, 22); s.rect(x, y-1, w, 1, cols[i]); x += w+s.r.randint(8, 26)
    def stars(s, n, ymax, cols):
        for _ in range(n): s.px(s.r.randrange(W), s.r.randrange(ymax), s.r.choice(cols))
    def cloud(s, x, y, k, c, sh):
        P = [(0, 0, 9, 4), (8, -3, 7, 6), (17, -1, 9, 5), (26, 1, 7, 3)]
        for dx, dy, rx, ry in P: s.ell(x+dx*k, y+dy*k, rx*k, ry*k, sh, ymax=int(y+3*k))
        for dx, dy, rx, ry in P: s.ell(x+dx*k-1, y+dy*k-1, rx*k-1, ry*k-1, c, ymax=int(y+1.5*k))
    def moon(s, x, y, r, c, dark):
        s.ell(x, y, r, r, c); s.ell(x+r*.35, y+r*.3, r*.22, r*.2, dark); s.ell(x-r*.35, y-r*.2, r*.3, r*.25, dark)
        s.ell(x-r*.1, y+r*.6, r*.15, r*.13, dark)
    def ground(s, y0, cols, amp=1.5):
        """bands that get taller toward the viewer"""
        n = len(cols); y = y0
        for i, c in enumerate(cols):
            s.below(s.noise(y, (amp*(i > 0), .05+.02*i), (amp*.5*(i > 0), .17)), c)
            y += (H-y0)*(i+1)*2/(n*(n+1))
    def clearing(s, cx, cy, rx, ry, c, edge=None):
        """the lit patch a Pokemon stands on"""
        if edge: s.ell(cx, cy+1.5, rx+1.5, ry+.8, edge)
        s.ell(cx, cy, rx, ry, c)
        for _ in range(int(rx/2)):       # break the outline up
            a = s.r.random()*6.28; w = s.r.randint(3, 8)
            s.rect(cx+math.cos(a)*rx-w/2, cy+math.sin(a)*ry, w, 1, c)
    def spots(s): return [(167, 42, 38, 7), (57, 104, 52, 9)]   # foe, you
    def free(s, x, y, m=1.0): return all(((x-a)/(c*m))**2+((y-b)/(d*m))**2 > 1 for a, b, c, d in s.spots())
    def tufts(s, n, y0, dk, lt, tall=4, m=1.05, avoid=()):
        L = sorted((y0+(H-y0)*s.r.random()**.8, s.r.randrange(W)) for _ in range(n))
        for y, x in L:
            if not s.free(x, y, m) or any(tuple(s.a[int(y), q % W]) in avoid for q in (x-4, x, x+4)): continue
            k = 1+(y-y0)/(H-y0)*tall
            for i in (-2, -1, 0, 1, 2):
                h = k*(1-.22*abs(i))+s.r.random(); c = lt if i < 0 else dk
                s.line(x+i, y, x+i+(i > 0)-(i < 0), y-h, c)
    def dashes(s, n, y0, c, w=(4, 14), m=1.0):
        for _ in range(n):
            y = y0+(H-y0)*s.r.random(); x = s.r.randrange(W); k = .4+.6*(y-y0)/(H-y0)
            if s.free(x, y, m): s.rect(x, y, max(2, s.r.randint(*w)*k), 1, c)
    def rock(s, x, y, w, h, c):          # c: dark, mid, light
        s.ell(x, y+1, w*.62, max(1.2, h*.16), c[3])
        s.poly([(x-w/2, y), (x-w*.42, y-h*.55), (x-w*.12, y-h), (x+w*.25, y-h*.88), (x+w*.47, y-h*.4), (x+w/2, y)], c[0])
        s.poly([(x-w/2, y-1), (x-w*.40, y-h*.55), (x-w*.12, y-h+1), (x+w*.12, y-h*.8), (x+w*.02, y-h*.3), (x-w*.1, y-1)], c[1])
        s.poly([(x-w*.38, y-h*.5), (x-w*.12, y-h+1), (x+w*.1, y-h*.8), (x-w*.12, y-h*.62)], c[2])
    def leaf(s, x, y, r, c):             # c: dark, mid, light
        s.ell(x, y, r, r*.85, c[0]); s.ell(x-r*.12, y-r*.14, r*.82, r*.66, c[1])
        s.ell(x-r*.3, y-r*.36, r*.42, r*.3, c[2])
        for _ in range(int(r*1.6)):
            a = s.r.random()*6.28; q = r*s.r.uniform(.55, .95); s.rect(x+math.cos(a)*q, y+math.sin(a)*q*.85, 2, 1, c[1] if math.sin(a) > 0 else c[2])
    def pine(s, x, y, h, c, snow=None):  # c: dark, mid, light
        n = max(3, int(h/6)); s.rect(x-1, y-2, max(1, h/14)+1, 3, c[3])
        for i in range(n):
            b = y-2-i*(h-2)/n*.92; w = h*.34*(1-i/n*.82); t = b-(h/n)*1.7
            s.poly([(x-w, b), (x, t), (x+w, b)], c[0]); s.poly([(x-w, b), (x, t), (x+w*.15, b)], c[1])
            if snow: s.poly([(x-w*.75, b-h/n*.45), (x, t), (x+w*.45, b-h/n*.7), (x-w*.1, b-h/n*.5)], snow)
            else: s.line(x-w*.6, b-h/n*.5, x-1, t+1, c[2])
    def save(s, name):
        os.makedirs(OUT, exist_ok=True); Image.fromarray(s.a).save(os.path.join(OUT, name+'.png'))

def meadow(n):
    a = Art(11)
    a.sky(ramp('101a3e 16244e 1f3160 2b4274' if n else '58b4ea 7cc8f0 a4dcf4 cdeef4'), 30)
    if n: a.stars(60, 22, ramp('ffffff 9db4e0 6d86bc')); a.moon(98, 9, 6, hx('f6f0cf'), hx('d9d0a6'))
    else:
        a.cloud(66, 9, .8, hx('ffffff'), hx('d6eaf6')); a.cloud(140, 13, .6, hx('ffffff'), hx('d6eaf6'))
    far, mid, near = ramp('24406a 1f4a58 1d5a50' if n else '8cc0cc 7cc48c 62b45c')
    a.below(a.noise(21, (3, .035), (1.5, .09)), far)
    h = a.noise(25, (3, .028), (1, .07)); a.below(h, mid)
    # windmill on the far hill
    x, y = 122, round(h[122])+2; body, bs, roof, sail = ramp('9aa6c0 6d7aa0 6b3f5c c8d2ea' if n else 'fbf3e0 d8c8ac c85a48 ffffff')
    a.poly([(x-4, y), (x-2.5, y-13), (x+3.5, y-13), (x+5, y)], body); a.poly([(x+1, y), (x+1, y-13), (x+3.5, y-13), (x+5, y)], bs)
    a.poly([(x-4, y-13), (x+.5, y-18), (x+5, y-13)], roof); a.rect(x, y-4, 2, 4, roof)
    if n: a.rect(x, y-9, 1, 2, hx('ffd978'))
    for t in (.5, 2.07, 3.64, 5.21): a.line(x, y-13, x+math.cos(t)*10, y-13+math.sin(t)*10, sail); a.line(x+1+math.cos(t)*4, y-13+math.sin(t)*4, x+1+math.cos(t)*9, y-13+math.sin(t)*9, bs)
    T = ramp('12383e 1c5248 2f7058 2c2a3c' if n else '2f7d46 46a052 78c860 6d4a32')
    for x, y, r in ((186, 24, 5), (194, 25, 6), (203, 24, 5), (56, 27, 4), (63, 28, 5)): a.leaf(x, y, r, T)
    G = ramp('1f6450 1c5a4a 195044 16463e' if n else '74c25a 68b851 5cac4a 509f45')
    a.ground(30, G)
    # winding dirt path between the two spots
    P, PE = ramp('4c5a6c 3a4a5e' if n else 'e2c98c c6a868')
    for y in range(31, H):
        t = (y-31)/(H-31); cx = 122+38*math.sin(t*3.6)-t*6; w = 2+t*21
        a.rect(cx-w-1, y, 2*w+3, 1, PE); a.rect(cx-w+a.r.randint(0, 1), y, 2*w-a.r.randint(0, 2), 1, P)
    # fence
    F, FD = ramp('66708e 444c6c' if n else 'f0dcb4 b08c5c')
    for i in range(5):
        x = 196+i*11; y = 40+i*3.4; h = 9+i*1.3; a.rect(x, y-h, 2, h, F); a.rect(x+2, y-h+1, 1, h-1, FD)
        if i < 4:
            for q in (.35, .7): a.line(x, y-h*(1-q), x+11, y+3.4-(h+1.3)*(1-q), F); a.line(x+3, y-h*(1-q)+1, x+10, y+3.2-(h+1.3)*(1-q)+1, FD)
    L, LE = ramp('2f7a5e 1c5a4a' if n else '92d66c 58a848')
    for p in a.spots(): a.clearing(*p, L, LE)
    a.tufts(120, 36, *(ramp('123c38 2f7a5e') if n else ramp('3c8840 8ad468')), avoid=(P, PE))
    fl = ramp('7c88c8 b48cc8 c8c8e8' if n else 'ffffff ffd84a f47c9c')
    for _ in range(46):
        x, y = a.r.randrange(W), a.r.randint(40, 108)
        if a.free(x, y, 1.05) and not (a.a[y, x] == P).all():
            c = a.r.choice(fl); a.rect(x-1, y, 3, 1, c); a.rect(x, y-1, 1, 3, c); a.px(x, y, hx('8a6cc0' if n else 'f09a30'))
    if n:
        for _ in range(26): x, y = a.r.randrange(W), a.r.randint(26, 100); a.px(x, y, hx('f4f59a')); a.px(x+1, y, hx('9cc870'))
    return a

def beach(n):
    a = Art(22)
    a.sky(ramp('141c44 1c2a58 283c70 385088' if n else '4cb0ec 74c6f2 a2dcf6 d4f0f4'), 22)
    if n: a.stars(55, 18, ramp('ffffff 9db4e0 6d86bc')); a.moon(104, 8, 6, hx('f6f0cf'), hx('d9d0a6'))
    else: a.cloud(96, 8, .7, hx('ffffff'), hx('dceef6')); a.cloud(150, 13, .5, hx('ffffff'), hx('dceef6'))
    S = ramp('1c3c74 20487e 28588c' if n else '2f8ccc 38a4d8 52bfe0')
    for i, c in enumerate(S): a.rect(0, 21+i*5, W, 40, c)
    a.r = random.Random(5)
    for _ in range(38): a.rect(a.r.randrange(W), a.r.randint(22, 35), a.r.randint(3, 10), 1, hx('3c70a0' if n else '8fdcee'))
    if n:
        for y in range(22, 36): w = 3+(y*7 % 5); a.rect(104-w+(y % 3), y, w*2, 1, hx('c8d0c0') if y % 2 else S[2])
    # headland with a lighthouse
    R = ramp('1c2844 2b3b5c 40547a' if n else '4d7a5c 6ea66a 9cc87c'); C = ramp('2c3454 48547c' if n else 'a88a6c d0b48c')
    a.poly([(110, 26), (118, 21), (128, 17), (140, 17), (149, 22), (156, 26)], C[0]); a.poly([(114, 24), (128, 17), (133, 17), (130, 26), (114, 26)], C[1])
    a.poly([(116, 22), (128, 16), (140, 16), (150, 22), (140, 20), (128, 21)], R[1]); a.poly([(120, 20), (128, 16), (138, 16), (128, 18)], R[2]); a.rect(108, 26, 50, 1, hx('8ca8c8' if n else 'e8f8fc'))
    if n: a.poly([(130, 3), (40, -4), (40, 9)], hx('2e3c74'))
    w1, w2, rd = ramp('b8c0d8 8088ac 7c4460' if n else 'fffaf0 d8d0c4 e0523c')
    a.poly([(130, 17), (131.6, 4), (137, 4), (138.6, 17)], w1); a.poly([(135, 17), (135, 4), (137, 4), (138.6, 17)], w2)
    a.rect(131, 7, 7, 3, rd); a.rect(131, 13, 8, 3, rd); a.rect(132, 1, 5, 3, hx('ffe88c' if n else '9adcec')); a.rect(131, 4, 7, 1, hx('30364c')); a.rect(132, 0, 5, 1, rd)
    # sail boat
    a.poly([(88, 23), (88, 11), (80, 22)], w1); a.poly([(90, 22), (90, 13), (96, 22)], rd); a.poly([(78, 24), (99, 24), (95, 27), (82, 27)], hx('4a3c54' if n else '8c5438'))
    D = ramp('8e92b0 8288a8 767ca0 6c7298' if n else 'fbe6ae f6dc9c f0d08a e8c478')
    sh = a.noise(36, (2, .03), (1, .08))
    a.below([v-4 for v in sh], hx('3c74a0' if n else '86dce4')); a.below([v-1.6 for v in sh], hx('c4d4ec' if n else 'ffffff')); a.below([v+.6 for v in sh], hx('5e648c' if n else 'd8b878'))
    a.ground(39, D)
    for p in a.spots(): a.clearing(*p, hx('a4a8c4' if n else 'fff4cc'), hx('6c7298' if n else 'e6c680'))
    a.dashes(60, 44, hx('646a92' if n else 'dcb468')); a.dashes(40, 44, hx('9ca0bc' if n else 'fff0c0'))
    # leaning palm, right
    TK = ramp('3c3450 54486c' if n else '8c5c38 b8804c'); LF = ramp('16404a 22605c 3c8470' if n else '2c8048 44a850 8cd05c')
    for i in range(62):
        t = i/62; x = 230-22*t**1.6; y = 84-60*t; w = 5-2.4*t; a.rect(x-w/2, y, w, 2, TK[1] if i % 6 else TK[0]); a.rect(x+w/2-1, y, 1, 2, TK[0])
    a.ell(232, 85, 13, 2.4, hx('646a92' if n else 'dcb468'))
    for ang, ln in ((3.35, 25), (2.75, 24), (3.9, 20), (-.05, 26), (.45, 24), (-.75, 20), (2.2, 17), (1.0, 17)):
        for i in range(ln):
            t = i/ln; x = 208+math.cos(ang)*i; y = 23+math.sin(ang)*i+9*t*t; w = 4.6*math.sin(math.pi*min(1, t*.85+.12))
            a.rect(x, y-w*.5, 1, w*.5+1, LF[2] if t < .75 else LF[1]); a.rect(x, y+1, 1, w, LF[0] if i % 3 == 0 else LF[1])
    a.ell(207, 27, 2, 2, TK[0]); a.ell(211, 28, 2, 2, TK[0])
    # starfish, shells, driftwood
    st = hx('a8688c' if n else 'f07c54')
    for x, y in ((112, 60), (30, 62)):
        for k in range(5): t = -1.57+k*1.257; a.line(x, y, x+math.cos(t)*3.4, y+math.sin(t)*3, st)
    for x, y in ((140, 68), (86, 74), (22, 82), (118, 106)): a.ell(x, y, 2.4, 1.8, w1); a.px(x, y, rd); a.rect(x-2, y+2, 5, 1, hx('646a92' if n else 'dcb468'))
    a.line(208, 104, 236, 99, TK[0], 3); a.line(208, 102, 236, 97, TK[1], 3)
    return a

def forest(n):
    a = Art(33)
    a.rect(0, 0, W, H, hx('16304a' if n else 'c4eaa8'))
    B = ramp('1b3a54 1a3450 142a42' if n else 'a4d890 80c078 5a9c60')
    a.below(a.noise(20, (3, .06), (2, .15)), B[0])
    def trunks(xs, w, c, cl, y):
        for x in xs:
            k = w*a.r.uniform(.8, 1.2)
            for yy in range(0, y+1): f = max(0, yy-y+7)**2*.05; a.rect(x-k/2-f, yy, k+2*f, 1, c); a.rect(x-k/2-f+1, yy, max(1, k*.28), 1, cl)
    trunks([70, 84, 97, 108, 124, 135, 149, 160, 176], 3, *(ramp('214662 2a5674') if n else ramp('8cc07c a4d48c')), 25)
    trunks([60, 78, 116, 142, 188], 6, *(ramp('17324c 214a66') if n else ramp('6c9c60 8cb870')), 27)
    if not n:      # light shafts
        for x in (90, 128, 152): 
            for y in range(0, 28): a.rect(x-y*.6, y, 7, 1, hx('def6bc'))
    else:
        a.moon(103, 7, 5, hx('e4f0dc'), hx('b8d0c0'))
    a.below(a.noise(26, (1.5, .1), (1, .33)), B[1]); 
    G = ramp('1c4c50 194448 163c42 12343a' if n else '64a858 589c50 4c9048 428442')
    a.ground(30, G)
    L, LE = ramp('2f6a64 194448' if n else '94cc6c 4c9048')
    for p in a.spots(): a.clearing(*p, L, LE)
    a.dashes(70, 34, hx('143c40' if n else '3c7c40')); a.dashes(40, 36, hx('286058' if n else '7cbc60'))
    # big framing trunks
    BK = ramp('141c34 243050 34466a' if n else '4a3428 6c4c38 94704c')
    for x, w, y in ((40, 17, 46), (205, 20, 50)):
        for yy in range(0, y+1):
            f = max(0, yy-y+13)**2*.055; a.rect(x-w/2-f, yy, w+2*f, 1, BK[0]); a.rect(x-w/2-f+1, yy, w*.62+f, 1, BK[1]); a.rect(x-w/2-f+2, yy, w*.2, 1, BK[2])
        for _ in range(9): q = x-w/2+a.r.random()*w*.8; yy = a.r.randint(0, y-10); a.rect(q, yy, 1, a.r.randint(4, 10), BK[0])
        a.ell(x+2, 26, 3, 4, BK[0]); a.ell(x+2, 26, 1.6, 2.4, hx('0c1224' if n else '2c201c'))
        for i in range(12): a.rect(x-w/2-3+i*2.2, y-2-a.r.randint(0, 3), 3, 3, hx('2c6458' if n else '78b04c'))
    # canopy along the top
    LV = ramp('10283c 163a48 225258' if n else '2c6c40 3f8848 68ac50')
    for x in range(-4, W+8, 11):
        r = 9+a.r.random()*4; e = abs(x-120)/120; a.leaf(x, -4+e*e*14, r, LV)
    # mossy log and mushrooms
    a.rect(98, 60, 30, 8, BK[0]); a.rect(98, 60, 30, 5, BK[1]); a.rect(100, 59, 26, 2, hx('2c6458' if n else '88c454')); a.rect(104, 61, 5, 1, hx('2c6458' if n else '88c454'))
    a.ell(128, 64, 3, 4, BK[2]); a.ell(128, 64, 1.6, 2.4, BK[1]); a.rect(97, 68, 33, 1, G[3])
    cap, dot, stem = ramp('58d8d0 d8fff4 9cc8d8' if n else 'e05848 ffffff f8ecd0')
    for x, y, k in ((110, 59, 1), (118, 59, .8), (222, 74, 2), (231, 78, 1.5), (134, 72, 1.2), (12, 74, 1.8), (20, 79, 1.2), (213, 108, 1.6)):
        if n: a.ell(x, y, 5*k, 1.6*k, hx('2f7a74'))
        a.rect(x-k*.7, y-3*k, 1.6*k, 3*k, stem); a.ell(x, y-3*k, 3.2*k, 2.4*k, cap, ymax=int(y-2.2*k)); a.px(x-k, y-4*k, dot); a.px(x+k, y-3.6*k, dot)
    # ferns
    fd, fl = ramp('10343c 38807a' if n else '2c6c3c 84c858')
    for x, y, k in ((226, 60, 9), (238, 106, 14), (150, 74, 6), (114, 108, 9), (4, 60, 9), (190, 110, 9), (92, 52, 5)):
        for t in (-2.7, -2.2, -1.75, -1.35, -.9, -.4):
            for i in range(int(k*1.3)): q = i/k; xx = x+math.cos(t)*i; yy = y+math.sin(t)*i*.9+5*q*q*(k/9); w = max(1, (1-q*.7)*k*.28); a.rect(xx, yy, 1, w, fl if i % 2 else fd)
    if n:
        for _ in range(24): a.px(a.r.randrange(W), a.r.randint(14, 100), hx('b8f8d8'))
    return a

def volcano(n):
    a = Art(44)
    a.sky(ramp('1a1030 2c1640 48204c 6c2c4c' if n else '7c4a68 b0606c dc8064 f4ac70'), 30)
    if n: a.stars(28, 14, ramp('c8a8d0 8c6ca0'))
    sm = ramp('38284c 4c345c' if n else '886070 a47880')
    for i, (x, y, r) in enumerate(((128, 5, 5), (135, 1, 7), (146, -2, 9), (160, -3, 9))): a.ell(x, y, r, r*.7, sm[0]); a.ell(x-1, y-1, r*.75, r*.45, sm[1])
    a.below(a.noise(24, (3, .05), (2, .13)), hx('401c44' if n else 'a45c60'))
    M = ramp('1c1230 301c40 482850' if n else '58384c 7c4c54 a0645c'); LV = ramp('d8401c ff7c20 ffd050' if n else 'dc4820 ff8428 ffd860')
    a.poly([(76, 32), (104, 16), (117, 7), (137, 7), (150, 17), (184, 32)], M[0]); a.poly([(76, 32), (104, 16), (117, 7), (126, 7), (120, 18), (124, 32)], M[1]); a.poly([(92, 25), (106, 16), (117, 7), (119, 8), (110, 18), (100, 27)], M[2])
    a.ell(127, 8, 10, 2, LV[0]); a.ell(127, 8, 8, 1.2, LV[2])
    for pts in ([(124, 8), (122, 14), (126, 19), (121, 25), (124, 32)], [(132, 8), (136, 15), (134, 20), (142, 26), (143, 32)]):
        for p, q in zip(pts, pts[1:]): a.line(*p, *q, LV[0], 3); a.line(p[0]+1, p[1], q[0]+1, q[1], LV[1])
    G = ramp('382440 32203a 2c1c34 26182e' if n else '74505a 6a4852 60404a 563844')
    a.ground(31, G)
    # lava river across the middle, glowing bank
    for y in range(31, H):
        t = (y-31)/81; c = 133-22*math.sin(t*4.2)+t*46; w = 1.5+t*13; j = a.r.randint(-1, 1)
        a.rect(c-w-2, y, 2*w+5, 1, M[0]); a.rect(c-w+j, y, 2*w, 1, LV[0]); a.rect(c-w*.7+j, y, 1.4*w, 1, LV[1])
        if (y//3) % 3: a.rect(c-w*.35+3*math.sin(y*.9), y, max(1, w*.5), 1, LV[2])
    for i in range(9):
        y = a.r.randint(56, 108); t = (y-31)/81; c = 133-22*math.sin(t*4.2)+t*46; a.ell(c+a.r.uniform(-.5, .5)*t*20, y, 2+t*3, 1+t, M[0])
    L, LE = ramp('583860 2c1c34' if n else '9c7068 563844')
    for p in a.spots(): a.clearing(*p, L, LE)
    for _ in range(17):       # glowing cracks
        x, y = a.r.randrange(W), a.r.randint(38, 106)
        if not a.free(x, y, 1.25) or abs(x-140) < 34: continue
        for k in range(a.r.randint(2, 4)): q = x+a.r.randint(3, 8); v = y+a.r.randint(-2, 3); a.line(x, y, q, v, LV[0]); a.px((x+q)//2, (y+v)//2, LV[1]); x, y = q, v
    a.dashes(60, 36, hx('1e1226' if n else '4c303c')); a.dashes(40, 36, hx('4c3054' if n else '886068'))
    K = ramp('1a1026 38244a 5c3c68 1e1226' if n else '44303c 6c4c54 98706c 4c303c')
    for x, y, w, h in ((206, 45, 17, 19), (222, 51, 21, 26), (48, 50, 12, 12), (30, 58, 20, 22), (12, 66, 20, 17), (104, 56, 9, 7), (228, 88, 18, 13), (112, 82, 10, 7), (196, 58, 8, 6)): a.rock(x, y, w, h, K)
    for _ in range(34): a.px(a.r.randrange(50, 210), a.r.randint(2, 74), a.r.choice(LV[1:]))
    return a

def mountain(n):
    a = Art(55)
    a.sky(ramp('121a40 1a2650 263664 364a7c' if n else '4c9ce0 70b4ea 98ccf0 c4e4f4'), 30)
    if n: a.stars(70, 20, ramp('ffffff 9db4e0 6d86bc')); a.moon(74, 9, 5, hx('f6f0cf'), hx('d9d0a6'))
    else: a.cloud(62, 8, .6, hx('ffffff'), hx('d6e8f6'))
    def peak(x, y, w, h, c, sn):
        L, R = x-w*.55, x+w*.5; a.poly([(L, y), (x-w*.2, y-h*.55), (x, y-h), (x+w*.16, y-h*.62), (R, y)], c[0]); a.poly([(L, y), (x-w*.2, y-h*.55), (x, y-h), (x+w*.04, y-h*.5), (x-w*.06, y)], c[1])
        a.poly([(x-w*.17, y-h*.6), (x, y-h), (x+w*.13, y-h*.66), (x+w*.06, y-h*.58), (x+.5, y-h*.72), (x-w*.05, y-h*.52), (x-w*.09, y-h*.66)], sn[1]); a.poly([(x-w*.17, y-h*.6), (x, y-h), (x+w*.02, y-h*.72), (x-w*.05, y-h*.52), (x-w*.09, y-h*.66)], sn[0])
    sn = ramp('c4d0ec 8898c4' if n else 'ffffff c4d8ec')
    f = ramp('2c3e6c 384c7c' if n else '84a8c8 9cbcd4'); m = ramp('222e56 32426e' if n else '6480a0 88a4b8')
    peak(92, 30, 60, 18, f, sn); peak(170, 30, 64, 20, f, sn); peak(212, 30, 60, 16, f, sn); peak(36, 30, 60, 18, f, sn)
    peak(130, 31, 72, 30, m, sn)
    P = ramp('14283c 1c3a4a 2a5058 1a1e34' if n else '2f6850 40805c 64a070 5c4438')
    a.below(a.noise(28, (1.5, .05), (1, .12)), P[0])
    for x in range(-2, W+4, 6): a.pine(x+a.r.randint(-1, 1), 32+a.r.randint(-1, 1), a.r.randint(7, 11), P)
    G = ramp('4c5272 464c6c 3e4464 363c5a' if n else 'c4b08c b8a480 ac9674 9e8868')
    a.ground(31, G)
    # a turquoise tarn mid field
    w1, w2, sh = ramp('28507c 5c88b0 343a56' if n else '48b0c4 a4e4e4 8c7858')
    a.ell(112, 62, 29, 7.5, sh); a.ell(112, 61, 28, 6.6, w1); 
    for x, y, w in ((96, 58, 14), (112, 60, 18), (100, 63, 10), (118, 64, 9)): a.rect(x, y, w, 1, w2)
    L, LE = ramp('666c8e 3e4464' if n else 'e0d0a8 a08a68')
    for p in a.spots(): a.clearing(*p, L, LE)
    a.dashes(80, 35, hx('323854' if n else '907a5c')); a.dashes(50, 35, hx('5c6284' if n else 'd8c8a0'))
    a.tufts(34, 44, *(ramp('1c3a4a 34605c') if n else ramp('5c8448 90b45c')), tall=3, avoid=(w1, w2, sh))
    K = ramp('2a304c 4c5478 747ca0 323854' if n else '70706c a0a098 d0d0c4 907a5c')
    for x, y, w, h in ((212, 48, 22, 17), (229, 56, 24, 26), (34, 52, 15, 12), (18, 62, 24, 24), (84, 68, 8, 5), (142, 66, 9, 6), (224, 96, 20, 13), (120, 104, 10, 6)): a.rock(x, y, w, h, K)
    for i, (w, h) in enumerate(((11, 5), (8, 4), (6, 4), (4, 3))): a.ell(206, 74-i*4, w/2, h/2, K[0]); a.ell(205.4, 73.5-i*4, w/2-.8, h/2-.6, K[1+(i % 2)])
    a.pine(238, 82, 40, P); a.pine(4, 86, 40, P)
    return a

def snow(n):
    a = Art(66)
    a.sky(ramp('161c48 1e2858 2c386c 3e4c84' if n else '88c4ec a4d4f0 c0e2f4 dceef6'), 30)
    if n: a.stars(60, 20, ramp('ffffff a4b8e4 7c90c4')); a.moon(88, 9, 6, hx('f4f4e0'), hx('d0d4cc'))
    a.below(a.noise(22, (4, .04), (1.5, .11)), hx('4c5c94' if n else 'b4d0e8')); a.below(a.noise(27, (2, .05), (1, .13)), hx('6474a8' if n else 'd0e4f2'))
    P = ramp('1c2c50 28406a 3c5a84 2c2440' if n else '2c6068 3f7c7c 5c9c94 6c4c3c'); S = hx('a8b8e0' if n else 'ffffff')
    for x, y, h in ((60, 31, 13), (69, 32, 17), (79, 31, 12), (150, 31, 12), (188, 32, 15), (197, 33, 18), (208, 33, 14)): a.pine(x, y, h, P, S)
    # cabin
    lg = ramp('3c2c48 54405c' if n else '7c5038 a0704c'); x, y = 112, 32
    a.rect(x, y-10, 24, 10, lg[1]); 
    for i in (2, 5, 8): a.rect(x, y-10+i, 24, 1, lg[0])
    a.rect(x+17, y-22, 4, 7, lg[0]); a.rect(x+16, y-23, 6, 2, S); a.poly([(x-4, y-9), (x+4, y-18), (x+20, y-18), (x+28, y-9)], hx('8090c4' if n else 'd4e4f2')); a.poly([(x-3, y-11), (x+4, y-18), (x+20, y-18), (x+24, y-14), (x+8, y-13)], S)
    wn = hx('ffd868' if n else 'fce8a0'); a.rect(x+3, y-7, 5, 4, wn); a.rect(x+5, y-7, 1, 4, lg[0]); a.rect(x+16, y-7, 5, 4, wn); a.rect(x+18, y-7, 1, 4, lg[0]); a.rect(x+10, y-7, 4, 7, lg[0])
    for i, (dx, dy, r) in enumerate(((20, -26, 2), (23, -30, 2.6), (28, -33, 3.2))): a.ell(x+dx, y+dy, r, r*.7, hx('6c7cb0' if n else 'f4f8fc'))
    G = ramp('8c9ccc 8494c6 7a8abe 7080b4' if n else 'f8fcff eef6fc e4f0fa d8e8f6')
    a.ground(32, G)
    if n: a.poly([(114, 33), (121, 33), (112, 42), (98, 42)], hx('c4b8b0'))
    # frozen pond
    ic = ramp('4c70a8 6c94c4 a8c8e8 6070a8' if n else '94d0e8 b8e4f2 f0fcff b0cce4')
    a.ell(112, 63, 33, 8.5, ic[3]); a.ell(112, 62, 31, 7.4, ic[0]); a.ell(108, 61, 25, 5, ic[1])
    for p, q in (((92, 60), (112, 64)), ((100, 65), (108, 58)), ((118, 58), (134, 62)), ((112, 64), (122, 67))): a.line(*p, *q, ic[2])
    L, LE = ramp('b0bee4 6c7cb0' if n else 'ffffff c0d8ee')
    for p in a.spots(): a.clearing(*p, L, LE)
    a.dashes(70, 36, hx('6474a8' if n else 'c4daee')); a.dashes(40, 36, hx('a4b4dc' if n else 'ffffff'))
    # footprints from the cabin
    for i in range(12): t = i/11; a.rect(150+34*math.sin(t*2.4)+(i % 2)*4, 48+t*56, 2+t*2, 1+t, hx('6474a8' if n else 'b4cee8'))
    # snowman
    sm = ramp('8898c8 b8c4e8' if n else 'c4d8ec ffffff')
    a.ell(210, 74, 9, 2, hx('6474a8' if n else 'b4cee8'))
    for y, r in ((68, 7), (58, 5.2), (50, 3.8)): a.ell(210, y, r, r*.95, sm[0]); a.ell(209.2, y-.7, r-1, r*.95-1, sm[1])
    ink = hx('202440' if n else '30344c'); a.px(208, 49, ink); a.px(211, 49, ink); a.rect(210, 51, 3, 1, hx('f08c3c')); a.rect(206, 53, 8, 2, hx('9c4468' if n else 'd84c54')); a.rect(212, 54, 2, 5, hx('9c4468' if n else 'd84c54'))
    a.rect(206, 45, 8, 1, ink); a.rect(207, 41, 6, 4, ink); a.line(204, 58, 199, 54, lg[0]); a.line(215, 58, 220, 53, lg[0])
    a.pine(236, 66, 40, P, S); a.pine(20, 64, 36, P, S); a.pine(34, 58, 25, P, S); a.pine(2, 78, 44, P, S)
    for _ in range(60): x, y = a.r.randrange(W), a.r.randrange(104); a.rect(x, y, 1+(y > 60), 1+(y > 60), hx('e4ecff' if n else 'ffffff'))
    return a

SCENES = [('meadow', meadow), ('beach', beach), ('forest', forest), ('volcano', volcano), ('mountain', mountain), ('snow', snow)]
if __name__ == '__main__':
    for nm, f in SCENES:
        for n in (0, 1):
            a = f(n); a.save(nm+('-night' if n else ''))
            c = a.a.astype(int); d = (c[:, 1:] != c[:, :-1]).any(2).sum()+H
            print(nm, 'night' if n else 'day', 'runs', d, 'colours', len(np.unique(a.a.reshape(-1, 3), axis=0)))
