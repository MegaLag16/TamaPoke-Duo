#!/usr/bin/env python3
"""Original scenes for the three training games, 240x234 (drawn 2x, whole screen), day and night.
Nothing traced or downloaded.  python3 tools/draw_training.py [outdir], then tools/gen_training.py
The game uses the three in USED. The other six are finished alternates: name one there, and in
gen_training.py, to swap it in."""
USED = ['dojo', 'range', 'stadium']
import sys, os, math, random
import numpy as np
from PIL import Image
import draw_backs as D
from draw_backs import hx, ramp, W
H = 234
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'training')
class Art(D.Art):
    def __init__(s, seed): D.H = H; s.a = np.zeros((H, W, 3), np.uint8); s.r = random.Random(seed)
    def ell(s, cx, cy, rx, ry, c, ymax=H, ymin=0): D.Art.ell(s, cx, cy, rx, ry, c, ymax, ymin)
    def spots(s): return [(-99, -99, 1, 1)]
    def box(s, x0, y0, x1, y1, c): s.rect(x0, y0, x1-x0, y1-y0, c)
    def clip(s, x0, y0, x1, y1, f):          # draw f(), keep only what falls inside the box
        b = s.a.copy(); f(); n = s.a.copy(); s.a[:] = b; s.a[y0:y1, x0:x1] = n[y0:y1, x0:x1]
P = lambda n, night, day: ramp(night if n else day)
SKYD, SKYN = '8fd0f4 a4daf7 bae5f9 cfeefa e0f5fa', '0e1630 141e40 1c2a54 283a68 364c7c'
def starry(a, k, y): a.stars(k, y, ramp('ffffff b4c4ec 7488bc'))

def floorboards(a, y0, c, vx=120):          # planks running away from the viewer
    a.box(0, y0, W, H, c[1])
    for i in range(-16, 17):
        for y in range(y0, H):
            t = (y-y0+14)/(H-y0+14); x = vx+i*34*t; w = 34*t
            if i % 2: a.rect(x, y, w, 1, c[2])
    for i in range(-16, 17):
        for y in range(y0, H): a.rect(vx+i*34*(y-y0+14)/(H-y0+14), y, 1, 1, c[0])
    a.box(0, y0, W, y0+2, c[0])

def dojo(n):
    a = Art(1)
    def view():
        a.sky(P(n, SKYN, SKYD), 130)
        if n: starry(a, 60, 90); a.moon(76, 62, 9, hx('f6f0cf'), hx('d9d0a6'))
        else: a.ell(76, 62, 10, 10, hx('fff0a8')); a.cloud(140, 58, .9, hx('ffffff'), hx('e4f2fa'))
        f, m, sn = P(n, '2c3e6c 384c7c', '9cbcd8 b4d0e2'), P(n, '222e56 32426e', '7090b0 94b0c4'), P(n, 'c4d0ec 8898c4', 'ffffff cfe0ee')
        for x, y, w, h, c in ((60, 118, 90, 40, f), (188, 118, 100, 48, f), (124, 120, 120, 74, m)):
            L, R = x-w*.55, x+w*.5; a.poly([(L, y), (x-w*.2, y-h*.55), (x, y-h), (x+w*.16, y-h*.62), (R, y)], c[0]); a.poly([(L, y), (x-w*.2, y-h*.55), (x, y-h), (x+w*.04, y-h*.5), (x-w*.06, y)], c[1])
            a.poly([(x-w*.13, y-h*.68), (x, y-h), (x+w*.11, y-h*.72), (x+w*.04, y-h*.64), (x-.5, y-h*.76), (x-w*.06, y-h*.6)], sn[0])
        p = P(n, '14283c 1c3a4a 2a5058 1a1e34', '4c8468 5c9874 7cb488 5c4438')
        for x in range(46, 200, 8): a.pine(x+a.r.randint(-2, 2), 124, a.r.randint(12, 22), p)
        a.box(40, 120, 200, 134, hx('24463e' if n else '88c078'))
        tk = hx('2c2440' if n else '6c4c40'); bl = P(n, '7c5078 a07098', 'f0a0b8 fcc4d4')      # blossom branch
        a.line(196, 66, 160, 52, tk, 3); a.line(176, 57, 162, 68, tk, 2)
        for x, y, r in ((160, 51, 7), (170, 48, 7), (182, 52, 8), (161, 69, 6), (192, 58, 8)): a.ell(x, y, r, r*.7, bl[0]); a.ell(x-1, y-2, r*.7, r*.4, bl[1])
        for _ in range(10): a.rect(a.r.randint(142, 192), a.r.randint(72, 118), 2, 1, bl[1])
    a.clip(44, 28, 196, 134, view)
    wd = P(n, '2c2238 443450 5c4868', '6c4430 94603c b88050'); pp = P(n, '4c5078 5c6088', 'f4ead0 fff8e4')
    for x0 in (0, 196):      # paper screens
        a.box(x0, 28, x0+44, 134, pp[0])
        for x in range(x0+2, x0+44, 11): a.box(x, 28, x+10, 132, pp[1] if (x//11) % 2 else pp[0])
        for x in range(x0, x0+45, 11): a.box(x, 28, x+1, 134, wd[1])
        for y in range(48, 134, 20): a.box(x0, y, x0+44, y+1, wd[1])
    for x in (40, 194): a.box(x, 20, x+7, 135, wd[1]); a.box(x, 20, x+2, 135, wd[2]); a.box(x+6, 20, x+7, 135, wd[0])
    a.box(0, 0, W, 20, wd[0])
    for x in range(6, W, 18): a.box(x, 0, x+6, 18, wd[1])
    a.box(0, 18, W, 29, wd[1]); a.box(0, 18, W, 20, wd[2]); a.box(0, 27, W, 29, wd[0])
    for x in (62, 178):      # paper lanterns
        if n: a.ell(x, 46, 15, 17, hx('4c4470'))
        r = P(n, 'e88848 ffc070 ffe8a8', 'd84c40 f07058 ffa888'); a.box(x, 29, x+1, 36, wd[0]); a.ell(x, 46, 9, 10, r[0]); a.ell(x-1, 45, 7, 8.5, r[1]); a.ell(x-2, 44, 3, 6, r[2]); a.box(x-4, 35, x+5, 37, wd[0]); a.box(x-4, 55, x+5, 57, wd[0]); a.box(x, 57, x+1, 62, r[0])
        for y in (41, 46, 51): a.rect(x-8, y, 16, 1, r[0])
    floorboards(a, 134, P(n, '40324c 54445c 5c4c64', 'c8925c e0b478 e8c088'))
    m = P(n, '3c5058 4c646c', '7c9c64 98b478')               # mats at the sides
    a.poly([(0, 170), (34, 162), (20, 200), (0, 214)], m[0]); a.poly([(0, 173), (30, 165), (17, 197), (0, 210)], m[1]); a.poly([(240, 170), (206, 162), (220, 200), (240, 214)], m[0]); a.poly([(240, 173), (210, 165), (223, 197), (240, 210)], m[1])
    return a

def gym(n):
    a = Art(2)
    b = P(n, '3c2c44 4c3850 54405a', 'b87058 cc8468 d8947a'); a.box(0, 0, W, 160, b[0])
    for r in range(0, 160, 6):
        for x in range(-12, W, 14): a.box(x+(r//6 % 2)*7, r, x+(r//6 % 2)*7+13, r+5, b[1] if a.r.random() < .85 else b[2])
    def view():
        a.sky(P(n, SKYN, SKYD), 90)
        for x, w, h in ((44, 18, 30), (62, 14, 44), (78, 20, 26), (98, 16, 38), (116, 22, 30), (138, 14, 46), (154, 20, 32), (176, 22, 40)):
            a.box(x, 88-h, x+w, 90, hx(('1c2444', '243054')[x//2 % 2] if n else ('a0b8cc', 'b0c6d8')[x//2 % 2]))
            for yy in range(92-h, 88, 5):
                for xx in range(x+2, x+w-2, 4):
                    if a.r.random() < .55: a.rect(xx, yy, 2, 2, hx('ffd878' if n else 'd4e4ee'))
    a.clip(48, 36, 192, 88, view); fr = P(n, '2c2838 48445c', '4c5464 7c8898')
    for x in (46, 94, 142, 190): a.box(x, 34, x+4, 90, fr[0])
    for y in (34, 60, 87): a.box(46, y, 194, y+(2 if y == 60 else 4), fr[0])
    a.box(44, 91, 196, 94, fr[1])
    # posters: a flexed arm and a bolt
    pw = P(n, '606488 484c70', 'fff4d8 e0d0b0')
    for x, y in ((14, 78), (200, 78)): a.box(x, y, x+26, y+36, pw[1]); a.box(x+1, y+1, x+25, y+34, pw[0])
    o = hx('c08848' if n else 'e8603c')
    a.box(20, 94, 34, 97, hx('48445c'))
    for x in (17, 34): a.box(x, 87, x+3, 104, o); a.box(x+(3 if x > 20 else -2), 90, x+(5 if x > 20 else 0), 101, o)
    a.box(19, 107, 35, 109, hx('48445c'))
    bl = hx('c0a848' if n else 'f0c030'); a.poly([(216, 82), (205, 98), (212, 98), (208, 110), (222, 93), (214, 93)], bl)
    # ceiling pipe the bag hangs from
    a.box(0, 0, W, 14, fr[0]); a.box(0, 20, W, 28, fr[1]); a.box(0, 21, W, 23, hx('706c88' if n else 'b0bcc8')); a.box(0, 27, W, 28, fr[0])
    for x in (30, 208): a.box(x, 14, x+4, 28, fr[0])
    for x in (70, 170):
        a.box(x, 14, x+1, 30, fr[0])
        if n: a.poly([(x-9, 38), (x+10, 38), (x+20, 58), (x-19, 58)], hx('6c5c58'))
        a.poly([(x-3, 29), (x+4, 29), (x+10, 38), (x-9, 38)], hx('48806c' if n else '4c9c80')); a.box(x-6, 38, x+7, 40, hx('ffe8a0'))
    # floor mats
    f = P(n, '282c44 30365040'[:6]+' 303650 384060', '8898b0 98a8bc a8b6c8'); a.box(0, 158, W, H, f[1]); a.box(0, 156, W, 160, fr[0])
    for i in range(-8, 9):
        for y in range(160, H): t = (y-140)/(H-140); a.rect(120+i*56*t, y, 1, 1, f[0])
    for y in (172, 190, 214): a.box(0, y, W, y+1, f[0])
    for x in range(52, 188, 34): a.box(x, 124, x+33, 156, hx('343c5c' if n else 'c8d4e0')); a.box(x, 124, x+33, 126, hx('485078' if n else 'e4ecf4')); a.box(x+32, 124, x+33, 156, hx('282e48' if n else 'a4b4c4'))   # wall pads
    # dumbbell rack, kettlebells, plates
    k, kl = P(n, '1c1c2c 40405c', '343848 6c7488'); re, bu = P(n, '803c50 3c4c84', 'd84c50 3c78c8')
    a.box(196, 122, 238, 124, fr[1]); a.box(196, 140, 238, 142, fr[1]); a.box(198, 118, 201, 162, fr[0]); a.box(234, 118, 237, 162, fr[0])
    for y, c in ((117, re), (135, bu)):
        for x in (203, 218): a.box(x, y, x+4, y+6, c); a.box(x+4, y+2, x+8, y+4, kl); a.box(x+8, y, x+12, y+6, c)
    for x, c in ((14, k), (32, re)): a.ell(x, 158, 8, 7, c); a.ell(x-2, 155, 3, 2, kl); a.box(x-5, 145, x+6, 147, c); a.box(x-5, 145, x-3, 153, c); a.box(x+4, 145, x+6, 153, c)
    a.ell(24, 128, 13, 13, k); a.ell(24, 128, 10, 10, kl); a.ell(24, 128, 9, 9, k); a.ell(24, 128, 3, 3, kl)
    return a

def torch(a, x, y, s=1):
    a.poly([(x-3*s, y), (x+3*s, y), (x+1.5*s, y+18*s), (x-1.5*s, y+18*s)], hx('6c4430')); a.box(x-4*s, y-1, x+4*s, y+3, hx('302838'))
    a.poly([(x-5*s, y), (x-4*s, y-8*s), (x-1*s, y-6*s), (x, y-17*s), (x+4*s, y-9*s), (x+5*s, y)], hx('f06c24')); a.poly([(x-3*s, y), (x-1*s, y-8*s), (x+1*s, y-10*s), (x+3*s, y)], hx('ffb038')); a.ell(x, y-3*s, 1.6*s, 3*s, hx('fff0a0'))

def cave(n):
    a = Art(3)
    w = P(n, '2c2838 383244 443c50 544a60', '4c3c40 5c484a 705a58 8c7268'); a.box(0, 0, W, H, w[1])
    for x, y, r in ((44, 84, 62), (196, 84, 62)):        # torch light on the wall, in steps
        a.ell(x, y, r, r*.9, w[2]); a.ell(x, y, r*.62, r*.58, w[3])
    for _ in range(46):
        x, y = a.r.randrange(W), a.r.randint(30, 150); q = tuple(a.a[y, x]); c = w[0] if q == w[1] else w[1] if q == w[2] else w[2]
        a.poly([(x, y), (x+a.r.randint(6, 14), y-3), (x+a.r.randint(8, 16), y+2), (x+3, y+3)], c)
    def view():
        a.sky(P(n, SKYN, SKYD), 130)
        if n: starry(a, 60, 120); a.moon(134, 66, 7, hx('f6f0cf'), hx('d9d0a6'))
        else: a.cloud(100, 66, .8, hx('ffffff'), hx('e4f2fa'))
        a.below(a.noise(100, (6, .06), (2, .2)), hx('24405c' if n else '8cc098')); a.below(a.noise(112, (3, .08)), hx('1c3448' if n else '68a878'))
    b = a.a.copy(); view(); v = a.a.copy(); a.a[:] = b           # cave mouth
    for edge in (1, 0):
        for y in range(44, 128):
            t = (y-44)/84; k = 46*math.sin(min(1, t*1.25+.12)*1.57)+2.5*math.sin(y*.55)+1.5*math.sin(y*1.3)
            x0, x1 = int(120-k), int(120+k)
            if edge: a.rect(x0-4, y-3, x1-x0+8, 4, w[0])
            else: a.a[y, x0:x1] = v[y, x0:x1]
    # stalactites and a timber beam
    for x in range(-4, W, 13):
        h = a.r.randint(14, 40)*(1.1 if abs(x-120) > 60 else .7); a.poly([(x, 0), (x+14, 0), (x+8, h)], w[0]); a.poly([(x+1, 0), (x+6, 0), (x+7, h*.8)], w[2])
    bm = P(n, '30222c 4c3638 644a44', '54341f 80522f a06c40'); a.box(26, 21, 214, 29, bm[1]); a.box(26, 21, 214, 23, bm[2]); a.box(26, 27, 214, 29, bm[0])
    for x in (30, 202): a.box(x, 21, x+8, 158, bm[1]); a.box(x, 29, x+2, 158, bm[2]); a.box(x+7, 29, x+8, 158, bm[0]); a.box(x-2, 20, x+10, 31, bm[0])
    fl = P(n, '302a3c 3c3448 463e54', '5c4a48 74605a 846e64'); a.below(a.noise(131, (2, .05), (1.5, .14)), fl[0]); a.below(a.noise(136, (2, .06), (1, .2)), fl[1]); a.ell(120, 200, 96, 34, fl[2])
    a.dashes(60, 142, fl[0]); torch(a, 52, 84, 1.2); torch(a, 188, 84, 1.2)
    K = P(n, '1e1a28 4c4458 685c74 28222f', '3c2e30 7c645c a48c7c 4c3c3c')
    for x, y, ww, h in ((16, 168, 40, 36), (40, 178, 24, 18), (222, 170, 42, 40), (198, 180, 24, 17), (20, 206, 28, 18), (224, 208, 26, 16)): a.rock(x, y, ww, h, K)
    c = P(n, '3080a8 58c0dc b4f4fc', '3890b4 68ccdc c4f8fc')
    for x, y, h in ((4, 140, 20), (12, 144, 14), (236, 134, 22), (228, 142, 13)): a.poly([(x-4, y), (x-3, y-h*.6), (x, y-h), (x+4, y-h*.55), (x+4, y)], c[0]); a.poly([(x-4, y), (x-3, y-h*.6), (x, y-h), (x, y)], c[1]); a.rect(x-2, y-h*.6, 1, h*.4, c[2])
    return a

def bolt(a, pts, c, g):
    for p, q in zip(pts, pts[1:]): a.line(p[0]-1, p[1], q[0]-1, q[1], g, 5)
    for p, q in zip(pts, pts[1:]): a.line(*p, *q, c, 2)

def plant(n):
    a = Art(4)
    w = P(n, '161a2c 1e2438 262e46', '2c3448 384258 445068'); a.box(0, 0, W, H, w[1])
    for x in range(0, W, 30): a.box(x, 0, x+1, 170, w[0]); a.box(x+1, 0, x+2, 170, w[2])
    for y in (30, 158): a.box(0, y, W, y+1, w[0])
    s = P(n, '141830 1c2240 262e54 343e6c', '3c4868 4c5a7c 5c6c90 7080a4')
    def view():
        a.sky(s, 150)
        for x, y, k in ((50, 58, 1.5), (110, 50, 1.7), (150, 62, 1.5), (84, 74, 1.3)): a.cloud(x, y, k, s[1], s[0])
        bolt(a, [(142, 62), (134, 80), (143, 86), (131, 108), (139, 112), (130, 134)], hx('fffbd0'), hx('8088b0' if n else 'a8b0d0')); bolt(a, [(134, 98), (122, 108), (118, 122)], hx('fff0a0'), hx('5c6490' if n else '8c98bc'))
        for x, h in ((66, 26), (96, 32), (168, 30)):      # pylons outside
            c = hx('0c1020' if n else '2c3448'); a.line(x-6, 144, x, 144-h, c); a.line(x+6, 144, x, 144-h, c); a.line(x-9, 150-h, x+9, 150-h, c); a.line(x-7, 157-h, x+7, 157-h, c); a.line(x-4, 134, x+5, 140, c)
        a.box(0, 142, W, 150, hx('0c1020' if n else '2c3448'))
    a.clip(56, 44, 184, 146, view); fr = P(n, '0e1220 3c4664', '1c2234 64708c')
    for x in (54, 96, 140, 182): a.box(x, 42, x+3, 148, fr[0])
    for y in (42, 94, 145): a.box(54, y, 185, y+3, fr[0])
    a.box(52, 40, 187, 42, fr[1]); a.box(52, 148, 187, 150, fr[1])
    # coils
    cu, cl, cd = P(n, '9c6038 c88850 5c3830', 'b87040 e8a460 744838'); bs = P(n, '2c3450 465074', '46506c 707c98')
    for x in (24, 216):
        a.box(x-16, 150, x+17, 186, bs[0]); a.box(x-16, 150, x+17, 153, bs[1]); a.box(x-6, 72, x+7, 150, cd)
        for y in range(78, 150, 6): a.ell(x, y, 11, 3, cu); a.rect(x-8, y-1, 9, 1, cl)
        a.ell(x, 68, 16, 7, bs[0]); a.ell(x, 66, 15, 5.5, bs[1]); a.ell(x-4, 64, 7, 2, hx('a8b4d0' if n else 'd0d8e8'))
        d = 1 if x < 120 else -1; bolt(a, [(x+d*14, 64), (x+d*22, 56), (x+d*20, 50), (x+d*30, 40)], hx('d8f4ff'), hx('4870a8'))
        a.ell(x, 169, 9, 9, fr[0]); a.ell(x, 169, 7.5, 7.5, hx('c8d0dc' if n else 'f0f4f8')); a.line(x, 169, x+4, 164, hx('d84c40'), 2)
    # pipes
    for y, c in ((8, bs), (18, bs)): a.box(0, y, W, y+6, c[0]); a.box(0, y+1, W, y+2, c[1])
    for x in (50, 188): a.box(x, 5, x+5, 27, bs[1])
    # floor: plates and hazard stripe
    f = P(n, '181c2e 242b42 2e3650', '343d54 465068 566078'); a.box(0, 186, W, H, f[1]); a.box(0, 184, W, 192, hx('1c1c24'))
    for x in range(-8, W, 14): a.poly([(x, 192), (x+7, 184), (x+14, 184), (x+7, 192)], hx('b89430' if n else 'e8bc38'))
    for i in range(-8, 9):
        for y in range(193, H): t = (y-160)/(H-160); a.rect(120+i*52*t, y, 1, 1, f[0])
    a.box(0, 209, W, 210, f[0])
    return a

def range_(n):
    a = Art(5); a.sky(P(n, SKYN, SKYD), 140)
    if n: starry(a, 110, 110); a.moon(180, 54, 10, hx('f6f0cf'), hx('d9d0a6'))
    else: a.ell(180, 54, 12, 12, hx('ffe078')); a.ell(180, 54, 10, 10, hx('fff0a8')); a.cloud(46, 62, 1.1, hx('ffffff'), hx('e4f2fa')); a.cloud(128, 84, .8, hx('ffffff'), hx('e4f2fa'))
    a.below(a.noise(116, (6, .03), (2, .08)), hx('24406a' if n else '9cccc4')); a.below(a.noise(130, (5, .025), (1.5, .07)), hx('1f4a58' if n else '88cc90'))
    T = P(n, '12383e 1c5248 2f7058 2c2a3c', '3c8c50 54b060 84cc6c 6d4a32')
    for x, r in ((8, 10), (22, 8), (218, 9), (234, 11), (92, 5), (101, 6)): a.leaf(x, 136, r, T)
    G = P(n, '1f6450 1c5a4a 195044 16463e', '84cc68 74c05c 66b452 58a84a'); a.ground(142, G)
    for i in (-3, -1, 1, 3): a.poly([(120+i*12, 143), (120+i*12+12, 143), (120+i*46+46, H), (120+i*46, H)], hx('226a54' if n else '90d474'))   # mown lanes
    F, FD = P(n, '66708e 444c6c', 'f0dcb4 b08c5c')
    for x in range(4, W, 20): a.box(x, 132, x+3, 146, F); a.box(x+3, 133, x+4, 146, FD)
    for y in (135, 140): a.box(0, y, W, y+2, F); a.box(0, y+2, W, y+3, FD)
    fc = P(n, 'a84c5c 4c68a8 b89848 7c549c', 'e85048 4088d8 f8c838 9c60c8')
    for i, (x, y, h) in enumerate(((26, 176, 86), (50, 160, 62), (190, 160, 62), (214, 176, 86))):
        a.box(x, y-h, x+2, y, F); a.box(x+2, y-h, x+3, y, FD); a.ell(x+1, y-h-1, 2, 2, fc[2]); d = 1 if x > 120 else 1
        a.poly([(x+3, y-h+1), (x+20, y-h+4), (x+14, y-h+8), (x+20, y-h+13), (x+3, y-h+14)], fc[i])
    hay = P(n, '5c5458 7c7068 988878', 'c89838 e8bc50 fcdc80')
    def bale(x, y, r): a.ell(x+3, y+r*.86, r*1.5, 3, G[3]); a.box(x, y-r, x+r*1.3, y+r, hay[0]); a.ell(x+r*1.3, y, r*.6, r, hay[0]); a.ell(x, y, r*.95, r, hay[1]); a.ell(x, y, r*.7, r*.74, hay[2]); a.ell(x, y, r*.5, r*.54, hay[1]); a.ell(x, y, r*.24, r*.26, hay[2])
    bale(24, 184, 13); bale(196, 180, 12); bale(222, 192, 14); bale(48, 196, 12)
    a.tufts(60, 160, *P(n, '123c38 2f7a5e', '4c9840 a4e078'), tall=5, avoid=tuple(hay))
    return a

def rooftop(n):
    a = Art(6); a.sky(P(n, '100e2c 1a1640 2a1e58 442a6c 6c3c7c', '4c3c7c 7c4c8c b4648c e48c84 f8b888'), 160)
    starry(a, 90 if n else 26, 100 if n else 50); 
    if n: a.moon(150, 62, 10, hx('f6f0cf'), hx('d9d0a6'))
    else: a.ell(150, 128, 17, 17, hx('ffd890'))
    far, mid = P(n, '2c2458 1c1840', '8c5484 5c3c70'); lit = P(n, 'ffd878 f49cb0 8cd8f0', 'ffe0a0 f8b0a8 b0d8e8')
    for x in range(-4, W, 15): h = a.r.randint(24, 58); a.box(x, 168-h, x+14, 170, far)
    for x, w, h in ((-2, 30, 82), (30, 20, 60), (52, 24, 44), (78, 18, 58), (98, 26, 38), (126, 18, 50), (146, 22, 36), (170, 20, 60), (192, 22, 48), (214, 30, 86)):
        a.box(x, 172-h, x+w, 174, mid)
        for y in range(176-h, 168, 7):
            for q in range(x+3, x+w-3, 6):
                if a.r.random() < (.5 if n else .28): a.rect(q, y, 3, 3, a.r.choices(lit, (6, 1, 1))[0])
    for x, y in ((86, 114), (181, 112)): a.box(x, y-14, x+1, y, mid); a.rect(x-1, y-15, 3, 2, hx('ff5060'))
    # neon signs at the edges
    def neon(x0, y0, x1, y1, c, g): a.box(x0-1, y0-1, x1+1, y1+1, g); a.box(x0, y0, x1, y1, hx('140f24')); a.box(x0+2, y0+2, x1-2, y0+3, c); a.box(x0+2, y1-3, x1-2, y1-2, c); a.box(x0+2, y0+2, x0+3, y1-2, c); a.box(x1-3, y0+2, x1-2, y1-2, c)
    pk, cy, ye = ramp('ff5ca8 50e8f0 ffe050')
    neon(8, 98, 30, 134, pk, hx('6c2c5c')); a.poly([(21, 103), (13, 117), (19, 117), (16, 129), (26, 113), (20, 113)], ye)
    neon(208, 96, 234, 130, cy, hx('24607c')); a.ell(221, 113, 8, 8, pk); a.ell(221, 113, 6, 6, hx('140f24')); a.box(213, 112, 230, 114, pk); a.ell(221, 113, 2.4, 2.4, ye)
    neon(34, 118, 52, 134, ye, hx('6c5c2c')); a.box(38, 125, 48, 127, cy); a.ell(43, 128, 5, 3, cy); a.line(44, 124, 48, 120, cy)
    # water tower
    tw = P(n, '241c38 3c3050 54446c', '58384c 7c5464 a07884'); a.box(186, 122, 208, 146, tw[1]); a.box(186, 122, 191, 146, tw[2]); a.box(203, 122, 208, 146, tw[0]); a.poly([(183, 122), (197, 111), (211, 122)], tw[0]); a.box(186, 130, 208, 131, tw[0]); a.box(186, 139, 208, 140, tw[0])
    for x in (187, 196, 205): a.box(x, 146, x+2, 176, tw[0])
    # roof
    r = P(n, '1c1a30 2a2742 363252', '54405c 6c5470 80657f'); a.box(0, 174, W, H, r[1]); a.box(0, 170, W, 180, r[2]); a.box(0, 170, W, 172, hx('544c78' if n else 'a88898')); a.box(0, 179, W, 182, r[0])
    for y in (194, 212): a.box(0, y, W, y+1, r[0])
    for i in range(-7, 8):
        for y in range(182, H): t = (y-150)/(H-150); a.rect(120+i*60*t, y, 1, 1, r[0])
    a.box(28, 176, 56, 200, tw[1]); a.box(28, 176, 56, 179, tw[2]); a.ell(42, 189, 9, 8, tw[0])
    for k in (0, 1.05, 2.1): a.line(42-7*math.cos(k), 189-6*math.sin(k), 42+7*math.cos(k), 189+6*math.sin(k), tw[2])
    a.poly([(66, 184), (92, 184), (84, 192), (52, 192)], hx('5c2c5c' if n else 'b4688c'))        # neon in a puddle
    a.rect(64, 187, 18, 1, pk); a.rect(70, 189, 10, 1, cy)
    return a

def stadium(n):
    a = Art(7); a.sky(P(n, SKYN, SKYD), 110)
    if n: starry(a, 60, 60)
    else: a.cloud(62, 56, .9, hx('ffffff'), hx('e4f2fa')); a.cloud(150, 48, .8, hx('ffffff'), hx('e4f2fa'))
    st = P(n, '2c3454 343e62 3c4870', '90a4c0 a4b6ce b6c6da')
    bend = lambda x, k: k*((x-120)/120)**2
    a.below([82-bend(x, 26) for x in range(W)], hx('48547c' if n else 'dce6f0')); a.below([86-bend(x, 26) for x in range(W)], st[0])
    cr = P(n, '5c4860 485c80 6c6450 586478 6c5054', 'c8908c 8ca4cc d0c08c b8c4d4 c89cb0')
    cr = [tuple(int(u*.6+v*.4) for u, v in zip(q, st[0])) for q in cr]
    for k in range(9):
        a.below([90+k*7.4-bend(x, 26-k*2.6) for x in range(W)], st[k % 2])
        for x in range(-2+(k % 2)*3, W, 6):
            if a.r.random() < .9: y = 89+k*7.4-bend(x, 26-k*2.6); c = a.r.choice(cr); a.rect(x, y, 4, 4, c); a.rect(x+1, y-3, 2, 3, hx('7c6c78' if n else 'ecd0b4'))
    bn = P(n, 'a04858 3c60a0 b09040', 'e05850 4488d0 f0c040')
    a.below([154-bend(x, 3) for x in range(W)], hx('28304c' if n else '5c6c8c')); a.below([156-bend(x, 3) for x in range(W)], hx('d0d4e4' if n else 'ffffff'))
    for i, x in enumerate(range(2, W, 40)): a.box(x, 158, x+36, 165, bn[i % 3]); a.box(x+12, 160, x+24, 163, hx('d0d4e4' if n else 'ffffff'))
    G = P(n, '2c7058 347c60', '68bc58 78cc64'); a.box(0, 168, W, H, G[0]); a.box(0, 166, W, 168, hx('1c2840' if n else '3c7c44'))
    for i in range(-7, 8, 2): a.poly([(120+i*17, 168), (120+(i+1)*17, 168), (120+(i+1)*36, H), (120+i*36, H)], G[1])
    ln = hx('b0d8c8' if n else 'ffffff')
    a.ell(120, 199, 66, 22, ln); a.ell(120, 199, 63, 20, hx('a04858' if n else 'ec7468')); a.ell(120, 199, 63, 20, hx('c4ccd8' if n else 'f8f8f8'), ymin=199); a.box(54, 197, 186, 201, ln if n else hx('3c4454')); a.ell(120, 199, 15, 6, hx('3c4454')); a.ell(120, 199, 11, 4, hx('e0e4ec' if n else 'ffffff'))
    a.box(0, 197, 54, 199, ln); a.box(186, 197, W, 199, ln)
    for x in (34, 206):        # floodlights
        m = P(n, '3c4668', '8090a8')[0]; a.box(x-1, 48, x+2, 80, m); a.box(x-13, 36, x+14, 50, m)
        if n: a.ell(x, 43, 22, 15, hx('48587c')); a.box(x-13, 36, x+14, 50, m)
        for q in range(x-11, x+12, 8):
            for y in (38, 44): a.rect(q, y, 6, 4, hx('fffce0' if n else 'e8f0f8'))
    return a

def palm(a, x0, y0, x1, y1, n, k=1):
    TK = P(n, '3c3450 54486c', '8c5c38 b8804c'); LF = P(n, '16404a 22605c 3c8470', '2c8048 44a850 8cd05c'); L = int(y0-y1)
    for i in range(L): t = i/L; x = x0+(x1-x0)*t**1.6; w = (7-3*t)*k; a.rect(x-w/2, y0-i, w, 1, TK[1] if i % 6 else TK[0]); a.rect(x+w/2-1, y0-i, 1, 1, TK[0])
    for ang, ln in ((3.35, 27), (2.75, 26), (3.95, 21), (-.05, 28), (.45, 26), (-.75, 22), (2.2, 19), (1.0, 19)):
        for i in range(int(ln*k)):
            t = i/ln/k; x = x1+math.cos(ang)*i; y = y1+math.sin(ang)*i+10*t*t*k; w = 5.4*k*math.sin(math.pi*min(1, t*.85+.12)); a.rect(x, y-w*.5, 1, w*.5+1, LF[2] if t < .75 else LF[1]); a.rect(x, y+1, 1, w, LF[0] if i % 3 == 0 else LF[1])
    a.ell(x1-2, y1+4, 2.5, 2.5, TK[0]); a.ell(x1+3, y1+5, 2.5, 2.5, TK[0])

def beachcourt(n):
    a = Art(8); a.sky(P(n, SKYN, SKYD), 128)
    if n: starry(a, 110, 118); a.moon(172, 92, 10, hx('f6f0cf'), hx('d9d0a6'))
    else: a.ell(172, 92, 12, 12, hx('ffe078')); a.ell(172, 92, 10, 10, hx('fff0a8')); a.cloud(64, 88, 1, hx('ffffff'), hx('e4f2fa'))
    S = P(n, '1c3c74 20487e 28588c', '4ca0dc 58b4e4 74cce8')
    for i, c in enumerate(S): a.box(0, 124+i*9, W, 170, c)
    for _ in range(46): a.rect(a.r.randrange(W), a.r.randint(126, 148), a.r.randint(4, 14), 1, hx('3c70a0' if n else 'a4e4f2'))
    pass
    a.poly([(0, 126), (0, 116), (18, 112), (40, 117), (60, 126)], hx('24385a' if n else '7cb48c'))
    d = P(n, '9094b2 868cac 7a80a4 7076 9c'.replace('7076 9c', '70769c'), 'fcecc0 f8e2ac f2d898 ecce88'); sh = a.noise(152, (2.5, .03), (1, .09))
    a.below([v-4 for v in sh], hx('3c74a0' if n else 'a0e4ec')); a.below([v-1.6 for v in sh], hx('c4d4ec' if n else 'ffffff')); a.below([v+.8 for v in sh], d[3]); a.below([v+3 for v in sh], d[0])
    for k in (1, 2, 3): a.below(a.noise(156+k*17, (1.5, .05), (1, .15)), d[k])
    a.dashes(50, 164, hx('646a92' if n else 'e0c07c'))
    # court lines and a low net behind the play
    ln = hx('c8ccdc' if n else 'ffffff'); a.poly([(48, 172), (192, 172), (222, 216), (18, 216)], ln); a.poly([(51, 174), (189, 174), (217, 213), (23, 213)], d[1])
    pl, nt = P(n, '6c5068 a8acc8', 'c87048 f4f8fc')
    for x in (38, 200): a.box(x, 136, x+3, 176, pl); a.box(x, 136, x+1, 176, nt)
    for x in range(41, 200, 6): a.box(x, 142, x+1, 160, nt)
    for y in (142, 148, 154, 159): a.box(41, y, 200, y+1, nt)
    a.box(41, 141, 200, 144, hx('b86878' if n else 'f07060'))
    # parasol, ball rack towel
    u = P(n, '904c68 b8bcd0', 'ec5c50 ffffff'); a.box(23, 150, 25, 186, pl)
    for i in range(6): a.poly([(24, 140), (2+i*7.5, 160), (9.5+i*7.5, 160)], u[i % 2])
    a.poly([(4, 188), (34, 184), (40, 192), (8, 197)], hx('4c7098' if n else '5cc0c8')); a.poly([(12, 187), (18, 186), (24, 194), (18, 195)], u[1])
    palm(a, 236, 206, 216, 100, n, 1); 
    return a

def clearing(n):
    a = Art(9); a.sky(P(n, '1a3048 20405a 28506a 306074', 'd4f0d0 c4e8bc b4e0a8 a4d898'), 170)
    if n: a.moon(120, 82, 9, hx('d8e4d0'), hx('b0c4b4')); starry(a, 30, 70)
    else:
        for x in (86, 118, 150, 176):
            for y in range(40, 170): a.rect(x-(y-40)*.35, y, 12, 1, hx('def6d0'))
    c = P(n, '2a5068 234660 1c3a50', 'a0d49c 84c488 68b070')
    for k, (w, xs, y) in enumerate(((5, (58, 72, 88, 104, 136, 152, 168, 184), 158), (9, (46, 78, 164, 196), 164))):
        for x in xs:
            q = w*a.r.uniform(.8, 1.2)
            for yy in range(24, y): f = max(0, yy-y+9)**2*.05; a.rect(x-q/2-f, yy, q+2*f, 1, c[k])
        a.below(a.noise(150+k*8, (2, .1), (1.5, .3)), c[k])
    BK = P(n, '141c34 243050 34466a', '5c4030 80583c a87c54'); G = P(n, '1c4c50 194448 163c42 12343a', '84c46c 74b85c 66ac52 589e48'); a.ground(168, G); a.ell(120, 199, 84, 17, hx('2a605c' if n else 'a4dc80')); 
    for x, w in ((18, 26), (222, 28)):
        for yy in range(0, 184): f = max(0, yy-164)**2*.05; a.rect(x-w/2-f, yy, w+2*f, 1, BK[0]); a.rect(x-w/2-f+1, yy, w*.65+f, 1, BK[1]); a.rect(x-w/2-f+3, yy, w*.2, 1, BK[2])
        for _ in range(14): a.rect(x-w/2+a.r.random()*w*.8, a.r.randint(20, 160), 1, a.r.randint(5, 14), BK[0])
        for i in range(16): a.rect(x-w/2-6+i*2.6, 182-a.r.randint(0, 4), 3, 4, hx('2c6458' if n else '88c454'))
    LV = [P(n, '10283c 163a48 225258', '3c8048 58a050 84c060'), P(n, '3c2c40 5c4048 805848', 'c86830 e88c3c fcb858')]
    pts = []
    for x in range(-6, W+10, 9):
        low = -2+(abs(x-120)/120)**1.7*52; y = low
        while y > -12: pts.append((y+a.r.uniform(-3, 3), x+a.r.uniform(-4, 4))); y -= 10
    for y, x in sorted(pts): a.leaf(x, y, a.r.uniform(7, 12), LV[a.r.random() < .28])
    for _ in range(26):         # falling leaves
        x, y = a.r.randint(28, 212), a.r.randint(44, 178); q = a.r.choice(LV[1][1:]) if a.r.random() < .75 else LV[0][2]; a.rect(x, y, 3, 1, q); a.rect(x+1, y+1, 3, 1, q)
    for _ in range(46): x, y = a.r.randrange(W), a.r.randint(176, 230); q = a.r.choice(LV[1]); a.rect(x, y, 4, 1, q); a.rect(x+1, y-1, 2, 1, q)
    cap, dot, stem = P(n, '58d8d0 d8fff4 9cc8d8', 'e05848 ffffff f8ecd0')
    for x, y, k in ((40, 188, 1.8), (50, 193, 1.2), (200, 190, 1.5), (192, 186, 1.1)): a.rect(x-k*.7, y-3*k, 1.6*k, 3*k, stem); a.ell(x, y-3*k, 3.2*k, 2.4*k, cap, ymax=int(y-2.2*k)); a.rect(x-k*1.3, y-4*k, 1.5, 1.5, dot)
    st = P(n, '2c3450 4c5878', '7c8478 a4ac9c')
    if n:
        for _ in range(26): a.px(a.r.randrange(30, 210), a.r.randint(90, 215), hx('d8f8a8'))
    return a

SCENES = [('dojo', dojo), ('gym', gym), ('cave', cave), ('plant', plant), ('range', range_), ('rooftop', rooftop), ('stadium', stadium), ('beachcourt', beachcourt), ('clearing', clearing)]
if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for nm, f in SCENES:
        if nm not in USED: continue
        for n in (0, 1):
            a = f(n); Image.fromarray(a.a).save(os.path.join(OUT, nm+('-night' if n else '-day')+'.png')); print(nm, n, 'colours', len(np.unique(a.a.reshape(-1, 3), axis=0)))
