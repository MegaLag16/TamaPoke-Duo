#!/usr/bin/env python3
"""Original main-screen scenes, 240x156 (drawn 2x, from the top of the screen to the bars).
Modes: 0 day, 1 night, 2 dawn, 3 dusk. Dawn and dusk are recolours of day: same shapes,
so all three can share one picture in flash.  python3 tools/draw_home.py [outdir], then tools/gen_home.py"""
import sys, os, math, random
import numpy as np
import draw_backs as D   # the shared drawing helpers
from draw_backs import hx, ramp, W
from PIL import Image
H = D.H = 156
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'home')
HZ = 108                         # where the near ground starts; the pet stands at about y 152
SKY = {0: '8fd0f4 a4daf7 bae5f9 cfeefa e0f5fa', 1: '0e1630 141e40 1c2a54 283a68 364c7c',
       2: 'f0b4c8 f6c2c4 fad0c0 fcdebe feecc8', 3: 'f0a47c f6b482 fac48c fcd498 fee4b0'}
SUN = {0: ('fff0a8', 'ffe078'), 2: ('fffbe0', 'ffe0a0'), 3: ('fffbd8', 'ffc868')}
class Art(D.Art):
    m = 0
    def __init__(s, seed, mode): D.H = H; s.a = np.zeros((H, W, 3), np.uint8); s.r = random.Random(seed); s.m = mode
    def ell(s, cx, cy, rx, ry, c, ymax=156, ymin=0): D.Art.ell(s, cx, cy, rx, ry, c, ymax, ymin)
    def spots(s): return [(118, 150, 66, 7)]
    def heaven(s, sun=(182, 66), bottom=HZ):
        s.sky(ramp(SKY[s.m]), bottom)
        if s.m == 1:
            for _ in range(85): x, y = s.r.randrange(W), s.r.randrange(78); c = s.r.choice(ramp('ffffff b4c4ec 7488bc')); 21 < y < 56 and 40 < x < 200 or s.px(x, y, c)   # keep the name readable
            s.moon(sun[0], sun[1]-2, 9, hx('f6f0cf'), hx('d9d0a6'))
        else: a, b = SUN[s.m]; s.ell(*sun, 11, 11, hx(b)); s.ell(*sun, 9, 9, hx(a))
        s.skya = s.a.copy()
    def finish(s):
        if s.m in (2, 3):        # warm the land, leave the sky alone
            land = (s.a != s.skya).any(2) | (s.mask if hasattr(s, 'mask') else False)
            t = np.array([[1.04, .88, .90], [1.05, .82, .74]][s.m-2]); add = np.array([[10, 0, 14], [10, 0, 6]][s.m-2])
            s.a = np.where(land[..., None], np.clip(s.a*t+add, 0, 255), s.a).astype(np.uint8)
        return s
P_ = lambda n, night, day: ramp(night if n else day)

def meadow(m):
    n = m == 1; a = Art(3, m); a.heaven()
    far, mid, near = P_(n, '24406a 1f4a58 1d5a50', '94c8c4 80c890 6cbc62')
    a.below(a.noise(82, (5, .03), (2, .08)), far); h = a.noise(93, (5, .024), (1.5, .06)); a.below(h, mid)
    T = P_(n, '12383e 1c5248 2f7058 2c2a3c', '2f7d46 46a052 78c860 6d4a32')
    for x, y, r in ((20, 92, 6), (30, 93, 8), (42, 94, 6), (112, 96, 4), (120, 97, 5), (222, 95, 7), (234, 95, 8)): a.leaf(x, y, r, T)
    # windmill
    x, y = 70, 106; body, bs, roof, sail = P_(n, '9aa6c0 6d7aa0 6b3f5c c8d2ea', 'fbf3e0 d8c8ac c85a48 ffffff')
    a.poly([(x-9, y), (x-6, y-27), (x+7, y-27), (x+10, y)], body); a.poly([(x+3, y), (x+2, y-27), (x+7, y-27), (x+10, y)], bs)
    a.poly([(x-8, y-26), (x-4, y-33), (x+5, y-33), (x+9, y-26)], roof); a.rect(x-2, y-8, 5, 8, roof); a.rect(x-1, y-18, 3, 4, hx('ffd978' if n else '6c9cc0'))
    for t in (.45, 2.02, 3.59, 5.16):
        c, s = math.cos(t), math.sin(t); a.line(x, y-28, x+c*21, y-28+s*21, bs, 2)
        for i in range(6, 21): a.line(x+c*i, y-28+s*i, x+c*i-s*4, y-28+s*i+c*4, sail if i % 5 else bs)
    a.ell(x+.5, y-28, 2, 2, roof)
    G = P_(n, '1f6450 1c5a4a 195044 16463e', '74c25a 68b851 5cac4a 509f45')
    a.ground(103, G)
    PT, PE = P_(n, '4c5a6c 3a4a5e', 'e2c98c c6a868')
    for y in range(104, H):
        t = (y-104)/(H-104); c = 72+46*t**.8+7*math.sin(t*5); w = 3+t*t*30; a.rect(c-w-1, y, 2*w+3, 1, PE); a.rect(c-w+a.r.randint(0, 1), y, 2*w-a.r.randint(0, 2), 1, PT)
    F, FD = P_(n, '66708e 444c6c', 'f0dcb4 b08c5c')
    for i in range(6):
        x = 152+i*16; y = 116+i*2.4; h = 11+i*1.2; a.rect(x, y-h, 3, h, F); a.rect(x+3, y-h+1, 1, h-1, FD)
        for q in (.35, .7): a.line(x+4, y-h*(1-q), x+15, y+2.4-(h+1.2)*(1-q), F, 1); a.line(x+4, y-h*(1-q)+1, x+15, y+3.4-(h+1.2)*(1-q), FD)
    a.tufts(110, 108, *P_(n, '123c38 2f7a5e', '3c8840 8ad468'), tall=5, m=1, avoid=(PT, PE))
    fl = P_(n, '7c88c8 b48cc8 c8c8e8', 'ffffff ffd84a f47c9c')
    for _ in range(60):
        x, y = a.r.randrange(W), a.r.randint(112, 154)
        if tuple(a.a[y, x]) in (PT, PE) or not a.free(x, y, .8): continue
        c = a.r.choice(fl); k = 1 if y < 130 else 2; a.rect(x-k, y, 2*k+1, k, c); a.rect(x, y-k, k, 3*k, c); a.rect(x, y, k, k, hx('8a6cc0' if n else 'f09a30'))
    if n:
        for _ in range(26): x, y = a.r.randrange(W), a.r.randint(88, 150); a.rect(x, y, 1, 1, hx('f4f59a')); a.px(x+1, y, hx('9cc870'))
    return a.finish()

def beach(m):
    n = m == 1; a = Art(4, m); a.heaven()
    S = P_(n, '1c3c74 20487e 28588c', '2f8ccc 38a4d8 52bfe0')
    for i, c in enumerate(S): a.rect(0, 88+i*8, W, 60, c)
    for _ in range(46): y = a.r.randint(90, 110); a.rect(a.r.randrange(W), y, a.r.randint(4, 14), 1, hx('3c70a0' if n else '8fdcee'))
    for y in range(89, 108): w = 4+(y*7 % 6); a.rect(182-w+(y % 3), y, w*2, 1, hx('c8d0c0' if n else 'fff0b8')) if y % 2 else None
    R = P_(n, '1c2844 2b3b5c 40547a', '4d7a5c 6ea66a 9cc87c'); C = P_(n, '2c3454 48547c', 'a88a6c d0b48c')
    a.poly([(14, 96), (26, 88), (44, 82), (66, 82), (84, 90), (98, 96)], C[0]); a.poly([(20, 93), (44, 82), (54, 82), (48, 96), (18, 96)], C[1])
    a.poly([(24, 90), (42, 80), (68, 80), (86, 90), (68, 88), (46, 88)], R[1]); a.poly([(34, 86), (44, 80), (64, 80), (46, 83)], R[2]); a.rect(8, 96, 96, 1, hx('8ca8c8' if n else 'e8f8fc'))
    w1, w2, rd = P_(n, 'b8c0d8 8088ac 7c4460', 'fffaf0 d8d0c4 e0523c')
    if n: a.poly([(54, 58), (-14, 48), (-14, 66)], hx('2c3e74'))
    a.poly([(47, 82), (50, 62), (59, 62), (62, 82)], w1); a.poly([(56, 82), (55, 62), (59, 62), (62, 82)], w2)
    for y in (65, 75): a.rect(49 if y < 70 else 48, y, 12 if y < 70 else 14, 4, rd)
    a.rect(48, 60, 13, 2, hx('30364c')); a.rect(51, 55, 7, 5, hx('ffe88c' if n else '9adcec')); a.poly([(49, 55), (54, 51), (60, 55)], rd)
    a.poly([(150, 99), (150, 78), (138, 97)], w1); a.poly([(152, 98), (152, 82), (163, 97)], rd); a.poly([(134, 100), (168, 100), (162, 105), (140, 105)], hx('4a3c54' if n else '8c5438'))
    DD = P_(n, '8e92b0 8288a8 767ca0 6c7298', 'fbe6ae f6dc9c f0d08a e8c478'); sh = a.noise(114, (3, .03), (1.2, .08))
    a.below([v-5 for v in sh], hx('3c74a0' if n else '86dce4')); a.below([v-2 for v in sh], hx('c4d4ec' if n else 'ffffff')); a.below([v+.8 for v in sh], hx('5e648c' if n else 'd8b878')); a.below([v+3.5 for v in sh], DD[0])
    for k in (1, 2, 3): a.below(a.noise(118+k*9, (1.5, .05), (1, .15)), DD[k])
    a.dashes(50, 122, hx('646a92' if n else 'dcb468'), m=0.1); a.dashes(40, 122, hx('9ca0bc' if n else 'fff0c0'), m=.1)
    TK = P_(n, '3c3450 54486c', '8c5c38 b8804c'); LF = P_(n, '16404a 22605c 3c8470', '2c8048 44a850 8cd05c')
    for i in range(70): t = i/70; x = 232-20*t**1.6; y = 142-68*t; w = 7-3*t; a.rect(x-w/2, y, w, 2, TK[1] if i % 6 else TK[0]); a.rect(x+w/2-1, y, 1, 2, TK[0])
    for ang, ln in ((3.35, 27), (2.75, 26), (3.95, 21), (-.05, 28), (.45, 26), (-.75, 22), (2.2, 19), (1.0, 19)):
        for i in range(ln):
            t = i/ln; x = 212+math.cos(ang)*i; y = 74+math.sin(ang)*i+10*t*t; w = 5.4*math.sin(math.pi*min(1, t*.85+.12)); a.rect(x, y-w*.5, 1, w*.5+1, LF[2] if t < .75 else LF[1]); a.rect(x, y+1, 1, w, LF[0] if i % 3 == 0 else LF[1])
    a.ell(210, 78, 2.5, 2.5, TK[0]); a.ell(215, 79, 2.5, 2.5, TK[0])
    st = hx('a8688c' if n else 'f07c54')
    for x, y, q in ((46, 132, 4.5), (188, 140, 5)):
        for k in range(5): t = -1.57+k*1.257; a.line(x, y, x+math.cos(t)*q, y+math.sin(t)*q*.9, st, 2)
    for x, y in ((70, 125), (168, 127), (28, 142)): a.ell(x, y, 3, 2.2, w1); a.rect(x-1, y, 2, 1, rd); a.rect(x-3, y+2, 7, 1, hx('646a92' if n else 'dcb468'))
    # bucket and sandcastle
    a.rect(196, 121, 13, 8, DD[2] if n else hx('e0b868'))
    for x in (194, 200, 207): a.rect(x, 116, 4, 13, hx('9498b4' if n else 'eccb80')); a.rect(x+3, 116, 1, 13, hx('6c7298' if n else 'c89c50'))
    a.rect(201, 109, 1, 7, TK[0]); a.rect(202, 109, 5, 3, rd)
    return a.finish()

def forest(m):
    n = m == 1; a = Art(5, m); a.heaven(sun=(150, 66))
    B = P_(n, '24445c 1c3c50 163242 12283a', 'a0d4a0 7cbc80 589c62 3f8450')
    LT = P_(n, '2c5068 24485c 1f4250 1a3a48', 'b4e0b0 90cc90 6cb072 54985e')
    r = a.r
    for k, (y, hh, st) in enumerate(((96, 26, 11), (102, 32, 15))):
        for x in range(-4, W+8, st): a.pine(x+r.randint(-3, 3), y+r.randint(0, 2), hh+r.randint(-7, 5)-(8 if 90 < x < 170 else 0), [B[k], LT[k], LT[k], B[k]])
        a.below([y-1]*W, B[k])
    for x, h in ((8, 58), (32, 48), (58, 38), (184, 42), (206, 52), (230, 60)): a.pine(x, 111, h, [B[2], B[2] if n else hx('4c9058'), LT[2], hx('2a2438' if n else '5c4434')])
    G = P_(n, '1c4c50 194448 163c42 12343a', '64a858 589c50 4c9048 428442'); a.ground(107, G)
    # brook with stepping stones
    w1, w2, bk = P_(n, '285a84 6ca0c8 123038', '58b8d8 c0ecf4 3c7c44')
    for y in range(107, H):
        t = (y-107)/49; c = 176+16*math.sin(t*3.4)+t*30; w = 3+t*13; a.rect(c-w-1, y, 2*w+3, 1, bk); a.rect(c-w, y, 2*w, 1, w1)
        if y % 3 == 0: a.rect(c-w*.6+r.randint(0, 4), y, w*.7, 1, w2)
    # treehouse on the big left tree
    BK = P_(n, '141c34 243050 34466a', '4a3428 6c4c38 94704c'); LV = P_(n, '10283c 163a48 225258', '2c6c40 3f8848 68ac50')
    x = 38
    for yy in range(62, 129): f = max(0, yy-112)**2*.05; a.rect(x-9-f, yy, 18+2*f, 1, BK[0]); a.rect(x-8-f, yy, 12+f, 1, BK[1]); a.rect(x-7-f, yy, 4, 1, BK[2])
    for xx, yy, rr in ((14, 74, 12), (62, 74, 12), (26, 66, 13), (50, 66, 13), (38, 61, 13)): a.leaf(xx, yy, rr, LV)
    wd = P_(n, '54405c 3c2c48', 'c89860 9c6c40'); a.rect(26, 80, 30, 17, wd[0])
    for yy in (84, 88, 92): a.rect(26, yy, 30, 1, wd[1])
    a.poly([(21, 81), (41, 70), (61, 81)], hx('5c3c5c' if n else 'd06848')); a.rect(21, 97, 40, 3, wd[1]); a.rect(31, 84, 7, 6, hx('ffd868' if n else 'bce4f0')); a.rect(34, 84, 1, 6, wd[1]); a.rect(44, 85, 7, 12, wd[1])
    a.rect(46, 100, 1, 27, wd[0]); a.rect(52, 100, 1, 27, wd[0])
    for yy in range(102, 127, 4): a.rect(46, yy, 7, 1, wd[0])
    a.dashes(70, 112, hx('143c40' if n else '3c7c40'), m=.3); a.dashes(40, 112, hx('286058' if n else '7cbc60'), m=.3)
    cap, dot, stem = P_(n, '58d8d0 d8fff4 9cc8d8', 'e05848 ffffff f8ecd0')
    for x, y, k in ((226, 122, 2.4), (236, 128, 1.7), (20, 140, 2.2), (30, 145, 1.5), (82, 124, 1.4), (132, 121, 1.2)):
        if n: a.ell(x, y, 5*k, 1.6*k, hx('2f7a74'))
        a.rect(x-k*.7, y-3*k, 1.6*k, 3*k, stem); a.ell(x, y-3*k, 3.2*k, 2.4*k, cap, ymax=int(y-2.2*k)); a.rect(x-k*1.3, y-4*k, 1.5, 1.5, dot); a.rect(x+k*.8, y-3.8*k, 1.5, 1.5, dot)
    fd, fl = P_(n, '10343c 38807a', '2c6c3c 84c858')
    for x, y, k in ((6, 126, 13), (96, 118, 6), (232, 152, 15), (62, 150, 9), (148, 128, 7)):
        for t in (-2.7, -2.2, -1.75, -1.35, -.9, -.4):
            for i in range(int(k*1.3)): q = i/k; a.rect(x+math.cos(t)*i, y+math.sin(t)*i*.9+5*q*q*(k/9), 1, max(1, (1-q*.7)*k*.28), fl if i % 2 else fd)
    if n:
        for _ in range(30): a.px(r.randrange(W), r.randint(76, 150), hx('b8f8d8'))
    return a.finish()

def volcano(m):
    n = m == 1; a = Art(6, m); a.heaven(sun=(60, 70))
    if not n: pass
    R = P_(n, '3c1c44 301838', 'b88884 a07078'); a.below(a.noise(92, (5, .04), (2, .11)), R[0]); a.below(a.noise(99, (3, .05), (2, .14)), R[1])
    M = P_(n, '1c1230 301c40 482850', '58384c 7c4c54 a0645c'); LV = P_(n, 'd8401c ff7c20 ffd050', 'dc4820 ff8428 ffd860')
    sm = P_(n, '38284c 4c345c', '9c8490 b8a0a8')
    for x, y, r in ((160, 64, 5), (167, 60, 6), (177, 57, 7), (190, 56, 7)): a.ell(x, y, r, r*.7, sm[0]); a.ell(x-1, y-1, r*.7, r*.42, sm[1])
    a.poly([(76, 112), (118, 92), (143, 70), (167, 70), (192, 92), (232, 112)], M[0]); a.poly([(76, 112), (118, 92), (143, 70), (155, 70), (146, 88), (150, 112)], M[1]); a.poly([(104, 100), (120, 91), (143, 70), (146, 71), (128, 93), (114, 103)], M[2])
    a.ell(155, 71, 12, 2.6, LV[0]); a.ell(155, 71, 9, 1.5, LV[2])
    for pts in ([(150, 71), (147, 80), (153, 88), (146, 98), (150, 109)], [(161, 71), (166, 82), (163, 90), (174, 100), (178, 110)]):
        for p, q in zip(pts, pts[1:]): a.line(*p, *q, LV[0], 4); a.line(p[0]+1, p[1], q[0]+1, q[1], LV[1], 2)
    G = P_(n, '382440 32203a 2c1c34 26182e', '86606a 78545c 6a4850 5c3e48'); a.ground(107, G)
    for y in range(107, H):
        t = (y-107)/49; c = 178+10*math.sin(t*5)+t*24; w = 3+t*14; j = a.r.randint(-1, 1); a.rect(c-w-2, y, 2*w+5, 1, M[0]); a.rect(c-w+j, y, 2*w, 1, LV[0]); a.rect(c-w*.7+j, y, 1.4*w, 1, LV[1])
        if (y//3) % 3: a.rect(c-w*.35+3*math.sin(y*.9), y, max(1, w*.5), 1, LV[2])
    for _ in range(14):
        x, y = a.r.randrange(150), a.r.randint(112, 150)
        for k in range(a.r.randint(2, 4)): q = x+a.r.randint(4, 9); v = y+a.r.randint(-2, 3); a.line(x, y, q, v, LV[0]); a.px((x+q)//2, (y+v)//2, LV[1]); x, y = q, v
    a.dashes(60, 112, hx('1e1226' if n else '543844'), m=.2); a.dashes(40, 112, hx('4c3054' if n else '9c7680'), m=.2)
    K = P_(n, '1a1026 38244a 5c3c68 1e1226', '44303c 6c4c54 98706c 4c303c')
    for x, y, w, h in ((46, 114, 17, 18), (28, 120, 28, 34), (8, 128, 26, 24), (66, 118, 11, 9), (226, 122, 24, 30), (238, 132, 20, 18), (158, 124, 10, 7), (24, 146, 18, 11)): a.rock(x, y, w, h, K)
    # steaming geyser pool
    a.ell(100, 121, 13, 3.4, K[0]); a.ell(100, 121, 11, 2.4, hx('3c8c9c' if n else '6cc8cc')); 
    for x, y, r in ((98, 115, 3), (101, 109, 3.6), (98, 103, 3)): a.ell(x, y, r, r*.8, sm[1])
    for _ in range(30): a.px(a.r.randrange(90, 230), a.r.randint(60, 130), a.r.choice(LV[1:]))
    return a.finish()

def mountain(m):
    n = m == 1; a = Art(7, m); a.heaven(sun=(196, 64))
    sn = P_(n, 'c4d0ec 8898c4', 'ffffff c4d8ec'); f = P_(n, '2c3e6c 384c7c', '8cb0cc a4c4d8'); md = P_(n, '222e56 32426e', '6480a0 88a4b8')
    def peak(x, y, w, h, c):
        L, R = x-w*.55, x+w*.5; a.poly([(L, y), (x-w*.2, y-h*.55), (x, y-h), (x+w*.16, y-h*.62), (R, y)], c[0]); a.poly([(L, y), (x-w*.2, y-h*.55), (x, y-h), (x+w*.04, y-h*.5), (x-w*.06, y)], c[1])
        a.poly([(x-w*.17, y-h*.6), (x, y-h), (x+w*.13, y-h*.66), (x+w*.06, y-h*.58), (x+.5, y-h*.72), (x-w*.05, y-h*.52), (x-w*.09, y-h*.66)], sn[1]); a.poly([(x-w*.17, y-h*.6), (x, y-h), (x+w*.02, y-h*.72), (x-w*.05, y-h*.52), (x-w*.09, y-h*.66)], sn[0])
    peak(24, 108, 90, 34, f); peak(214, 108, 96, 38, f); peak(130, 108, 90, 32, f); peak(78, 110, 116, 52, md); peak(166, 110, 84, 36, md)
    P = P_(n, '14283c 1c3a4a 2a5058 1a1e34', '2f6850 40805c 64a070 5c4438'); a.below(a.noise(105, (1.5, .05), (1, .12)), P[0])
    for x in range(-2, W+4, 8): a.pine(x+a.r.randint(-2, 2), 110+a.r.randint(-1, 1), a.r.randint(11, 17), P)
    G = P_(n, '3c5a60 365056 304650 2a3c48', '9cc070 90b464 84a85a 789c52'); a.ground(108, G)
    w1, w2, sh = P_(n, '28507c 5c88b0 263848', '48b0c4 a4e4e4 6c8c4c'); a.ell(46, 124, 38, 8, sh); a.ell(46, 123, 36, 7, w1)
    for x, y, w in ((24, 120, 18), (40, 123, 22), (28, 126, 14), (54, 120, 12), (56, 126, 10)): a.rect(x, y, w, 1, w2)
    # tent and campfire
    t1, t2, dk = P_(n, 'b86848 8c4844 30203c', 'f49848 d87038 5c3830'); x, y = 196, 128
    a.ell(x+4, y+1, 30, 3, G[3]); a.poly([(x-22, y), (x-4, y-25), (x+8, y)], t1); a.poly([(x-4, y-25), (x+18, y-22), (x+30, y-2), (x+8, y)], t2); a.poly([(x-10, y), (x-5, y-17), (x+1, y)], hx('ffd070') if n else dk); a.rect(x-5, y-28, 2, 4, dk)
    fx, fy = 160, 133
    if n: a.ell(fx, fy, 22, 5, hx('6c6450')); a.ell(fx, fy, 13, 3, hx('9c8054'))
    a.line(fx-6, fy, fx+6, fy-3, dk, 2); a.line(fx-6, fy-3, fx+6, fy, dk, 2); a.poly([(fx-5, fy-2), (fx-3, fy-9), (fx, fy-15), (fx+3, fy-8), (fx+6, fy-2)], hx('f07828')); a.poly([(fx-2, fy-2), (fx, fy-9), (fx+3, fy-2)], hx('ffd860'))
    a.dashes(60, 114, hx('283c44' if n else '6c9048'), m=.3)
    a.tufts(70, 114, *P_(n, '1c3a4a 4c7470', '54843c a8d070'), tall=4, m=.9, avoid=(w1, w2, sh, t1, t2, dk))
    K = P_(n, '2a304c 4c5478 747ca0 263848', '70706c a0a098 d0d0c4 6c8c4c')
    for x, y, w, h in ((88, 124, 13, 9), (14, 136, 24, 17), (232, 142, 24, 18), (76, 129, 8, 5)): a.rock(x, y, w, h, K)
    fl = P_(n, '7c88c8 b48cc8', 'ffffff b078d8')
    for _ in range(30):
        x, y = a.r.randrange(W), a.r.randint(134, 154)
        if a.free(x, y, .8): c = a.r.choice(fl); a.rect(x-1, y, 3, 1, c); a.rect(x, y-1, 1, 3, c)
    a.pine(236, 124, 46, P); a.pine(2, 118, 40, P)
    return a.finish()

def snow(m):
    n = m == 1; a = Art(8, m); a.heaven(sun=(150, 66))
    a.below(a.noise(86, (6, .035), (2, .1)), hx('4c5c94' if n else 'b8d4ea')); a.below(a.noise(98, (4, .045), (1.5, .12)), hx('6474a8' if n else 'd4e6f4'))
    P = P_(n, '1c2c50 28406a 3c5a84 2c2440', '2c6068 3f7c7c 5c9c94 6c4c3c'); S = hx('a8b8e0' if n else 'ffffff')
    for x, y, h in ((4, 106, 24), (22, 108, 30), (96, 106, 18), (108, 107, 23), (120, 106, 17), (168, 106, 20), (184, 108, 28), (202, 108, 34), (222, 110, 40)): a.pine(x, y, h, P, S)
    G = P_(n, '8c9ccc 8494c6 7a8abe 7080b4', 'f8fcff eef6fc e4f0fa d8e8f6'); a.ground(106, G)
    lg = P_(n, '3c2c48 54405c', '7c5038 a0704c'); x, y = 38, 116; a.ell(x+22, y, 32, 3, hx('6474a8' if n else 'c4daee')); a.rect(x, y-20, 44, 20, lg[1])
    for i in range(3, 20, 4): a.rect(x, y-20+i, 44, 1, lg[0])
    a.rect(x+31, y-44, 7, 12, lg[0]); a.rect(x+30, y-46, 9, 3, S); a.poly([(x-7, y-18), (x+7, y-36), (x+37, y-36), (x+51, y-18)], hx('8090c4' if n else 'd4e4f2')); a.poly([(x-6, y-21), (x+7, y-36), (x+37, y-36), (x+46, y-25), (x+34, y-23), (x+22, y-26), (x+10, y-23)], S)
    wn = hx('ffd868' if n else 'fce8a0')
    for q in (5, 31): a.rect(x+q, y-15, 9, 8, wn); a.rect(x+q+4, y-15, 1, 8, lg[0]); a.rect(x+q, y-11, 9, 1, lg[0]); a.rect(x+q-1, y-7, 11, 1, S)
    a.rect(x+18, y-14, 9, 14, lg[0]); a.px(x+25, y-7, wn)
    for dx, dy, r in ((36, -49, 3), (40, -54, 3.6), (46, -58, 4.4)): a.ell(x+dx, y+dy, r, r*.7, hx('6c7cb0' if n else 'f4f8fc'))
    if n: a.poly([(x+5, y), (x+14, y), (x+8, y+12), (x-8, y+12)], hx('c4b8b0')); a.poly([(x+31, y), (x+40, y), (x+52, y+12), (x+34, y+12)], hx('c4b8b0'))
    ic = P_(n, '4c70a8 6c94c4 a8c8e8 6070a8', '94d0e8 b8e4f2 f0fcff b0cce4'); a.ell(150, 122, 34, 7.5, ic[3]); a.ell(150, 121, 32, 6.4, ic[0]); a.ell(146, 120, 25, 4.4, ic[1])
    for p, q in (((130, 119), (150, 123)), ((138, 124), (146, 117)), ((156, 117), (172, 121))): a.line(*p, *q, ic[2])
    a.dashes(70, 112, hx('6474a8' if n else 'c4daee'), m=.3); a.dashes(40, 112, hx('a4b4dc' if n else 'ffffff'), m=.3)
    sm = P_(n, '8898c8 b8c4e8', 'c4d8ec ffffff'); cx = 206; a.ell(cx, 141, 14, 3, hx('6474a8' if n else 'b4cee8'))
    for y, r in ((132, 10), (117, 7.5), (106, 5.6)): a.ell(cx, y, r, r*.95, sm[0]); a.ell(cx-1.2, y-1, r-1.4, r*.95-1.4, sm[1])
    ink = hx('202440' if n else '30344c'); sc = hx('9c4468' if n else 'd84c54'); a.rect(cx-3, 104, 2, 2, ink); a.rect(cx+2, 104, 2, 2, ink); a.rect(cx, 107, 5, 1, hx('f08c3c')); a.rect(cx-6, 110, 12, 3, sc); a.rect(cx+3, 112, 3, 8, sc)
    a.rect(cx-7, 100, 14, 2, ink); a.rect(cx-5, 93, 10, 7, ink); a.rect(cx-5, 98, 10, 1, sc); a.line(cx-8, 117, cx-17, 110, lg[0], 2); a.line(cx+8, 117, cx+16, 109, lg[0], 2)
    for y in (115, 120): a.rect(cx-1, y, 2, 2, ink)
    a.pine(238, 134, 52, P, S); a.pine(6, 138, 50, P, S)
    return a.finish()

SCENES = [('meadow', meadow), ('beach', beach), ('forest', forest), ('volcano', volcano), ('mountain', mountain), ('snow', snow)]
TIMES = [('dawn', 2), ('day', 0), ('dusk', 3), ('night', 1)]
if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for nm, f in SCENES:
        for t, m in TIMES:
            a = f(m).a; Image.fromarray(a).save(os.path.join(OUT, nm+'-'+t+'.png')); c = a.astype(int)
            print(nm, t, 'runs', (c[:, 1:] != c[:, :-1]).any(2).sum()+H, 'colours', len(np.unique(a.reshape(-1, 3), axis=0)))
