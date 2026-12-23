# SPDX-License-Identifier: GPL-3.0-only
"""Momentum-Felucca front panel diagram: python tools/gen_panel_svg.py MAIN.png docs/front-panel.svg (MAIN.png: a
320x240 screenshot of the MAIN page, e.g. test/host ui_shot "play w1200 shot:main.ppm" converted to PNG)."""
import base64, sys

PNG = base64.b64encode(open(sys.argv[1], 'rb').read()).decode()
OUT = sys.argv[2]

W, H = 1500, 1200
PX, PY, PW, PH = 300, 150, 900, 625          # the panel
BLUE, BLUE_D, INK = '#1f5fbf', '#174a96', '#ffffff'
BG, TXT, DIM = '#14171c', '#e9ecf1', '#9aa3b2'
C = {'TL': '#ffffff', 'TR': '#84a6f7', 'BL': '#ffa500', 'BR': '#ffff00'}
FONT = "font-family='Helvetica Neue, Arial, sans-serif'"

o = []
a = o.append


def esc(s):
    return s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')


def text(x, y, s, size=14, fill=TXT, weight='normal', anchor='start', extra=''):
    a(f"<text x='{x}' y='{y}' font-size='{size}' fill='{fill}' font-weight='{weight}' text-anchor='{anchor}' {extra}>{esc(s)}</text>")


def P(x, y):                                   # panel coords -> canvas
    return PX + x, PY + y


a(f"<svg xmlns='http://www.w3.org/2000/svg' width='{W}' height='{H}' viewBox='0 0 {W} {H}' {FONT}>")
a(f"<rect width='{W}' height='{H}' fill='{BG}'/>")
text(PX, 60, 'Momentum-Felucca: front panel', 30, TXT, 'bold')
text(PX, 92, 'Felucca 1.8.6 on Momentum: what every control does in the new firmware (the original Momentum panel print differs).', 15, DIM)

# ---- the panel
a(f"<rect x='{PX}' y='{PY}' width='{PW}' height='{PH}' rx='42' fill='{BLUE}' stroke='{BLUE_D}' stroke-width='4'/>")
for sx, sy in [(28, 28), (872, 52), (28, 300), (872, 440), (28, 597), (872, 597), (432, 462)]:
    x, y = P(sx, sy)
    a(f"<circle cx='{x}' cy='{y}' r='8' fill='#0d2240'/><path d='M{x-5} {y}h10M{x} {y-5}v10' stroke='#5a6b85' stroke-width='2'/>")

# connectors along the top edge (unchanged)
for lx, s in [(100, 'USB Power'), (215, 'USB Host'), (395, 'Audio'), (640, 'MIDI In'), (770, 'MIDI Out')]:
    x, y = P(lx, 36)
    text(x, y, s, 15, INK, 'bold', 'middle')
x, y = P(335, 0)
a(f"<rect x='{x}' y='{y-4}' width='26' height='70' rx='3' fill='#0d1420'/><rect x='{x+6}' y='{y+40}' width='14' height='18' rx='2' fill='#c9a33a'/>")

# logo
x, y = P(560, 60)
a(f"<rect x='{x}' y='{y}' width='118' height='26' fill='none' stroke='{INK}' stroke-width='2'/>")
text(x + 59, y + 19, 'ELECTRO', 17, INK, 'normal', 'middle', "letter-spacing='1'")
a(f"<rect x='{x+118}' y='{y}' width='148' height='26' fill='{INK}'/>")
text(x + 192, y + 19, 'TECHNIQUE', 17, BLUE, 'normal', 'middle', "letter-spacing='1'")
text(x + 266, y + 60, 'MOMENTUM', 34, INK, 'normal', 'end', "letter-spacing='3'")
text(x + 266, y + 84, 'FELUCCA', 15, INK, 'bold', 'end', "letter-spacing='5' opacity='0.85'")

# display with the MAIN page
dx, dy = P(292, 162)
a(f"<rect x='{dx}' y='{dy}' width='276' height='214' rx='10' fill='#05070a' stroke='#0a0f18' stroke-width='3'/>")
a(f"<image x='{dx+10}' y='{dy+11}' width='256' height='192' href='data:image/png;base64,{PNG}'/>")

# encoders, ringed in the colour of their screen corner
ENC = {'TL': (190, 180), 'BL': (190, 360), 'TR': (705, 222), 'BR': (705, 398)}
for k, (ex, ey) in ENC.items():
    x, y = P(ex, ey)
    a(f"<circle cx='{x}' cy='{y}' r='60' fill='none' stroke='{C[k]}' stroke-width='4' stroke-dasharray='{'none'}' opacity='0.95'/>")
    a(f"<circle cx='{x}' cy='{y}' r='50' fill='#101317'/><circle cx='{x-4}' cy='{y-6}' r='34' fill='#262b33'/>")
    a(f"<circle cx='{x-4}' cy='{y-6}' r='34' fill='none' stroke='#3a414c' stroke-width='2'/>")
    text(x - 4, y, k, 15, C[k], 'bold', 'middle')

# VOL buttons
def button(x, y, r=30):
    a(f"<circle cx='{x}' cy='{y}' r='{r+3}' fill='#0d2240'/><circle cx='{x}' cy='{y}' r='{r}' fill='#14181e'/>"
      f"<circle cx='{x-3}' cy='{y-4}' r='{r-9}' fill='#1d222a'/>")


def hold_box(cx, y, s, wmin=0):
    w = max(wmin, 9 * len(s) + 18)
    a(f"<rect x='{cx - w/2}' y='{y}' width='{w}' height='22' rx='4' fill='{INK}'/>")
    text(cx, y + 16, s, 14, BLUE, 'bold', 'middle')


ux, uy = P(818, 282)
lx, ly = P(818, 392)
button(ux, uy, 26)
button(lx, ly, 26)
text(ux, uy - 38, '▲', 16, INK, 'bold', 'middle')
text(lx, ly + 50, '▼', 16, INK, 'bold', 'middle')
text(ux, uy + 52, 'Track', 15, INK, 'bold', 'middle')
hold_box(ux, uy + 60, 'Volume')
kx = ux + 50
a(f"<path d='M{kx-8} {uy} h8 V{ly} h-8' fill='none' stroke='{INK}' stroke-width='2'/>")
text(kx + 16, (uy + ly) / 2, 'Kbd', 15, INK, 'bold', 'middle', f"transform='rotate(90 {kx+16} {(uy+ly)/2})'")

# B1..B8
TAP = ['Sound', 'LFO', 'Env', 'Scale', 'Voice', 'FX', 'Save', 'Play']
HOLD = ['Home', 'Arp', 'Seq', 'MIDI', 'Settings', 'Perform', 'Undo', 'Rec']
LED = ['r', 'r', 'r', 'r', 'r', 'r', 'r', 'g']
BX = [85 + i * 100 for i in range(8)]
for i, bx in enumerate(BX):
    x, y = P(bx, 0)
    ly_ = PY + 478
    a(f"<circle cx='{x}' cy='{ly_}' r='7' fill='#dfe6ee' stroke='#8a96a6' stroke-width='1.5'/>")
    text(x, PY + 506, TAP[i], 16, INK, 'bold', 'middle')
    button(x, PY + 542)
    hold_box(x, PY + 580, HOLD[i], 62)
    text(x, PY + PH + 22, f'B{i+1}', 12, '#bcd0ee', 'normal', 'middle')
x = PX + (BX[1] + BX[2]) / 2
text(x, PY + 547, 'Stop', 14, INK, 'bold', 'middle')

# ---- callouts
def callout(bx, by, bw, title, col, lines, target, anchor):
    h = 34 + 21 * len(lines) + 8
    a(f"<rect x='{bx}' y='{by}' width='{bw}' height='{h}' rx='8' fill='#1d2128' stroke='{col}' stroke-width='1.5'/>")
    text(bx + 14, by + 25, title, 16, col, 'bold')
    for j, s in enumerate(lines):
        text(bx + 14, by + 50 + 21 * j, s, 14, TXT)
    tx, ty = target
    ax, ay = anchor
    a(f"<path d='M{ax} {ay} L{tx} {ty}' stroke='{col}' stroke-width='1.5' fill='none'/><circle cx='{tx}' cy='{ty}' r='4' fill='{col}'/>")


def enc_edge(k, dx_, dy_):
    x, y = P(*ENC[k])
    n = (dx_ ** 2 + dy_ ** 2) ** 0.5
    return x + 60 * dx_ / n, y + 60 * dy_ / n


callout(18, 200, 262, 'TL encoder', C['TL'],
        ['MAIN: Track · push = mute', 'STEP: cursor · push = step on/off',
         'STEP: hold push = LOCK (p-locks)', 'Lists: select a row', 'Name: move the cursor'],
        enc_edge('TL', -1, -0.15), (280, 290))
callout(18, 450, 262, 'BL encoder', C['BL'],
        ['MAIN: Engine · push = EDIT 1', 'STEP: push = tie (drums: hit)',
         'Name: category · push = cancel', 'Dialogs: push = no'],
        enc_edge('BL', -1, 0.25), (280, 540))
callout(1222, 150, 262, 'TR encoder', C['TR'],
        ['MAIN: Tempo · push = tap tempo', 'STEP: push = audition', 'Name: change the character'],
        enc_edge('TR', 1, -0.3), (1222, 230))
callout(1222, 380, 262, 'VOL ▲ / ▼ buttons', '#dfe6ee',
        ['Tap: select track 1-4', 'Hold: master volume',
         'Both together: Kbd. B1-B8 play', 'C D E F G A B C, ▲ ▼ = octave'],
        (ux + 30, ly - 12), (1222, 450))
callout(1222, 600, 262, 'BR encoder', C['BR'],
        ['MAIN: Sound · push = SOUNDS', 'STEP: push = accent', 'Lists: push = the action shown',
         'Dialogs, Name: push = yes / save'],
        enc_edge('BR', 0.6, 1), (1222, 640))

# ---- legend
LY = PY + PH + 62
a(f"<line x1='30' y1='{LY-12}' x2='{W-30}' y2='{LY-12}' stroke='#2b3039' stroke-width='1.5'/>")


def col(x, y, title, rows, w=440):
    text(x, y, title, 18, TXT, 'bold')
    yy = y + 30
    for r in rows:
        if isinstance(r, tuple):
            k, v = r
            text(x, yy, k, 14, '#ffd36b', 'bold')
            text(x + 78, yy, v, 14, TXT)
        else:
            text(x, yy, r, 14, TXT if not r.startswith('·') else DIM)
        yy += 22
    return yy


# key
x0 = 30
text(x0, LY + 14, 'Reading the panel', 18, TXT, 'bold')
y = LY + 46
text(x0, y + 15, 'Sound', 16, INK, 'bold')
text(x0 + 100, y + 15, 'tap: opens that group of pages', 14, TXT)
hold_box(x0 + 35, y + 30, 'Home', 62)
text(x0 + 100, y + 46, 'hold (half a second)', 14, TXT)
text(x0, y + 82, 'Stop  Kbd', 15, INK, 'bold')
text(x0 + 100, y + 82, 'press the two buttons together', 14, TXT)
rows = ['Tap the shown group\'s button again: its next page.',
        'Hold the shown group\'s hold button: back to MAIN.',
        'Encoders: turn = the value in the matching screen',
        'corner (ring colour). Push = default value, or the',
        'action shown. Faster turns take bigger steps.',
        'LEDs: red = tap group shown, green = hold group.',
        'B8: green playing, red armed, blinks in count-in.']
for j, r in enumerate(rows):
    text(x0, y + 116 + 22 * j, r, 14, DIM if j >= 2 else TXT)

col(520, LY + 14, 'Tap pages (red LED)', [
    ('Sound', 'Edit 1 · Edit 2 · Filter · engine pages'),
    ('LFO', 'LFO · LFO 2 · LFO Dest · Mod'),
    ('Env', 'Env · Env Dest'),
    ('Scale', 'Scale · Chord'),
    ('Voice', 'Voice 1 · Voice 2 · Voice 3'),
    ('FX', 'FX · Insert · Insert 2 · Slicer'),
    ('', 'Delay · Reverb · Chorus'),
    ('Save', 'Sounds · User · Project'),
    ('Play', 'play / stop'),
])
col(1010, LY + 14, 'Hold pages (green LED)', [
    ('Home', 'Main · Mixer · Clock · Song'),
    ('Arp', 'Arp · Arp 2'),
    ('Seq', 'Step · Detail · Pattern · Automation'),
    ('', 'Tools · Phrases'),
    ('MIDI', 'clock source, channels, MIDI out'),
    ('Settings', 'click, count-in, tune, USB level'),
    ('Perform', 'live FX: held buttons, encoders'),
    ('Undo', 'undo / redo the last edit'),
    ('Rec', 'arm recording on this track'),
])
text(1010, LY + 252, 'PERFORM: B1-B5, B7, B8 hold the effects; ▲ ▼ switch bank; B6 exits.', 13, DIM)
text(1010, LY + 272, 'A: Repeat 1/8, 1/16, 1/32, Reverse, LPF, HPF, Tape stop', 13, DIM)
text(1010, LY + 292, 'B: Freeze, Oct up, Oct down, Flanger, Phaser, Rev/Echo throw', 13, DIM)
text(1010, LY + 312, 'Encoders: Filter, Crush, Throw, Depth', 13, DIM)
text(30, H - 22, 'Felucca by Leo Kuroshita / Hügelton Instruments (GPL-3.0-only). Independent port; not supported by Hügelton.', 12, '#6c7686')

a('</svg>')
open(OUT, 'w', encoding='utf-8').write('\n'.join(o))
print('wrote', OUT)
