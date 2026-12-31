#!/usr/bin/env python3
"""Draws the figures of README.md into docs/images/ (python3 docs/readme_figures.py), with the formulas that the game uses.

The drawing code is that of the other Easy on the Eyes ports."""
import math
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'images')
BG, INK, MUTED, GRID = '#191919', '#f2f2f0', '#a8a7a2', '#303030'
SHOWN, SECOND, GAME = '#338ced', '#00a888', '#d28e05'
FONT = 'font-family="Inter,-apple-system,Segoe UI,Helvetica,Arial,sans-serif"'


class Sheet:
    def __init__(self, wide, high, title, below, alt):
        self.out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" role="img" aria-label="%s" %s><title>%s</title>'
                    '<rect width="%d" height="%d" rx="12" fill="%s"/>' % (wide, high, alt, FONT, alt, wide, high, BG)]
        self.text(28, 38, title, 20, INK, weight=600)
        self.text(28, 62, below)

    def text(self, x, y, text, size=14, colour=MUTED, anchor='start', weight=400):
        self.out.append('<text x="%.1f" y="%.1f" font-size="%s" fill="%s" text-anchor="%s" font-weight="%d">%s</text>'
                        % (x, y, size, colour, anchor, weight, text))

    def line(self, x0, y0, x1, y1, colour=GRID, width=1, dashes=''):
        self.out.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="%s"%s/>'
                        % (x0, y0, x1, y1, colour, width, ' stroke-dasharray="%s"' % dashes if dashes else ''))

    def path(self, points, colour, width=3, steps=False):
        if steps:
            stairs = [points[0]]
            for a, b in zip(points, points[1:]):
                stairs += [(b[0], a[1]), b]
            points = stairs
        self.out.append('<polyline points="%s" fill="none" stroke="%s" stroke-width="%s" stroke-linejoin="round" '
                        'stroke-linecap="round"/>' % (' '.join('%.1f,%.1f' % p for p in points), colour, width))

    def box(self, x, y, wide, high, colour, round_=0, opacity=1):
        self.out.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="%s" fill="%s" fill-opacity="%s"/>'
                        % (x, y, wide, high, round_, colour, opacity))

    def dot(self, x, y, colour, size=4):
        self.out.append('<circle cx="%.1f" cy="%.1f" r="%s" fill="%s"/>' % (x, y, size, colour))

    def key(self, x, y, items):
        for colour, text in items:
            self.line(x, y - 5, x + 22, y - 5, colour, 3)
            self.text(x + 30, y, text, 14, INK)
            x += 50 + len(text) * 7.6

    def save(self, name):
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, name), 'w') as f:
            f.write('\n'.join(self.out) + '\n</svg>\n')


def axes(sheet, x, y, wide, high, across, up, x_name, y_name, x_most, y_most):
    for value, text in up:
        at = y + high - high * value / y_most
        sheet.line(x, at, x + wide, at)
        sheet.text(x - 10, at + 5, text, 13, anchor='end')
    for value, text in across:
        sheet.text(x + wide * value / x_most, y + high + 22, text, 13, anchor='middle')
    sheet.text(x + wide / 2, y + high + 46, x_name, 13, anchor='middle')
    sheet.text(x, y - 12, y_name, 13)


def eased(places, weights):
    """What is shown (native/som/src/eyes/even.c): the weighted middle of the last places, the newest first."""
    kept = [places[0]] * len(weights)
    out = []
    for place in places:
        kept = [place] + kept[:-1]
        out.append(sum(w * p for w, p in zip(weights, kept)) / sum(weights))
    return out


def peak(turn):
    return list(range(1, turn + 1)) + list(range(turn - 1, 0, -1))


GENTLE, SOFT = peak(8), peak(16)            # 15 and 31 steps


def places_of(speeds):
    at, out = 0, []
    for speed in speeds:
        at += speed
        out.append(at)
    return out


def speeds_of(places):
    return [b - a for a, b in zip([places[0]] + places, places)]


# ---- half a pixel
s = Sheet(920, 392, 'Half a pixel at a time', 'Walking for five game steps. A 240 Hz screen shows four pictures in each of them.',
          'Chart: the original stands for four refreshes and then jumps two whole pixels, this version goes half a pixel in every refresh')
x, y, wide, high, most = 78, 136, 800, 180, 20
axes(s, x, y, wide, high, [(n, str(n)) for n in range(0, 21, 4)], [(n, str(n)) for n in range(0, 11, 2)], 'pictures on the screen (1/240 second each)',
     'how far the ground has moved, in pixels', most, 10.8)
at = lambda n, v: (x + wide * n / most, y + high - high * v / 10.8)
s.path([at(n * 4, n * 2) for n in range(6)], GAME, 2.5, True)
s.path([at(n, n / 2) for n in range(21)], SHOWN, 2)
for n in range(21):
    s.dot(*at(n, n / 2), SHOWN)
s.key(28, 92, [(GAME, '60 pictures a second'), (SHOWN, '240 pictures a second')])
s.save('half-pixel.svg')

# ---- the stairs: 2 2 2 2 0 0 0 0, shown over 8 steps
s = Sheet(920, 392, 'The stairs of the Water Palace', 'Speed on the way down, in pixels per game step: along the floor, 48 steps of stairs, and on along the floor.',
          'Chart: on stairs the original walks four steps and stands four steps, here the speed is an even one pixel per step')
speeds = [2] * 20 + [2, 2, 2, 2, 0, 0, 0, 0] * 6 + [2] * 20
shown = speeds_of(eased([p - 200 for p in places_of([2] * 100 + speeds)], [1] * 8))[100:]
x, y, wide, high, most = 78, 136, 800, 180, len(speeds) - 1
axes(s, x, y, wide, high, [(n, str(n)) for n in range(0, most + 1, 10)], [(n, str(n)) for n in (0, 1, 2)], 'game steps (60 a second)',
     'pixels per step', most, 2.16)
at = lambda n, v: (x + wide * n / most, y + high - high * v / 2.16)
s.box(at(20, 0)[0], y, at(68, 0)[0] - at(20, 0)[0], high, '#ffffff', 0, .05)
s.path([at(n, v) for n, v in enumerate(speeds)], GAME, 2.5, True)
s.path([at(n, v) for n, v in enumerate(shown)], SHOWN)
s.key(28, 92, [(GAME, 'the original'), (SHOWN, 'here')])
s.save('stairs.svg')

# ---- the camera
s = Sheet(920, 404, 'The camera starts and stops gently', 'Speed of the map on the screen, in pixels per game step. Calculated with the game’s own formula.',
          'Charts: the original camera is at full speed in one step, Gentle and Soft ramp up and down')
for number, (name, full) in enumerate((('Walking', 2), ('Running', 3))):
    x, y, wide, high, most = 78 + number * 440, 140, 370, 190, 100
    speeds = [0] * 6 + [full] * 50 + [0] * 45
    axes(s, x, y, wide, high, [(n, str(n)) for n in range(0, 101, 20)], [(v, str(v)) for v in range(full + 1)],
         'game steps (60 a second)', 'pixels per step', most, full * 1.08)
    at = lambda n, v: (x + wide * n / most, y + high - high * v / (full * 1.08))
    s.path([at(n, v) for n, v in enumerate(speeds)], GAME, 2.5, True)
    for weights, colour in ((SOFT, SECOND), (GENTLE, SHOWN)):
        shown = eased(places_of(speeds), weights)
        s.path([at(n, v) for n, v in enumerate(speeds_of(shown))], colour)
        behind = max(a - b for a, b in zip(places_of(speeds), shown))
        change = max(abs(b - a) for a, b in zip(speeds_of(shown), speeds_of(shown)[1:]))
        print(name, len(weights), 'steps: behind by %.0f, biggest change %.2f' % (behind, change))
    s.text(x + wide, y - 12, name, 15, INK, 'end', 600)
s.key(28, 96, [(GAME, 'Instant (the original)'), (SHOWN, 'Gentle'), (SECOND, 'Soft')])
s.save('gentle-camera.svg')

# ---- diagonals (eyes/even.c, even_slant: 11 of 16 dots each way in 8 steps)
s = Sheet(920, 262, 'Walking diagonally', 'How far the leader really goes in one game step, in pixels.',
          'Bars: straight on 2.00, diagonally in the original 2.83, diagonally here 1.94')
for n, (name, value, colour) in enumerate((('Straight on', 2, MUTED), ('Diagonally, original', 2 * 2 ** .5, GAME), ('Diagonally, Even', 11 / 8 * 2 ** .5, SHOWN))):
    top = 92 + n * 52
    s.text(28, top + 24, name, 15, INK)
    s.box(210, top, value * 200, 34, colour, 5)
    s.text(210 + max(value, 2) * 200 + 12, top + 23, '%.2f' % value, 16, INK, weight=600)
s.line(610, 82, 610, 236, INK, 1.5, '6 5')
s.save('diagonals.svg')

# ---- the white flicker (eyes/calm.c): the ground white in every other step; here a third of the way lighter, slowly
s = Sheet(920, 376, 'The white flicker, and its calm form', 'How far the ground goes towards white while the game flickers for one second.',
          'Chart: the original switches the ground to full white and back in every other step, Calm brightens it slowly by a third and lets it go')
flickers = [n for n in range(12, 72)]
x, y, wide, high, most = 78, 126, 800, 180, 180
axes(s, x, y, wide, high, [(n * 30, '%.1f s' % (n / 2)) for n in range(7)], [(v, '%d %%' % v) for v in (0, 50, 100)], 'time', 'towards white', most, 108)
at = lambda n, v: (x + wide * n / most, y + high - high * v / 108)
# (a band, not its thirty stripes: this page is for sensitive eyes)
s.box(*at(12, 100), at(72, 0)[0] - at(12, 0)[0], high * 100 / 108, GAME, 3, .3)
s.text(at(42, 0)[0], y + 38, 'on, off, on, off:', 14, INK, 'middle')
s.text(at(42, 0)[0], y + 58, '30 times a second', 14, INK, 'middle')
glow, calm = 0, []
for n in range(most + 1):
    glow = min(80, glow + 2) if n in flickers else max(0, glow - 1)
    calm.append(glow / 2.56)
s.path([at(n, v) for n, v in enumerate(calm)], SHOWN)
s.key(520, 38, [(GAME, 'the original'), (SHOWN, 'Calm')])
s.save('calm-flashes.svg')
print('the ground goes %.0f %% towards white' % max(calm))

# ---- the shaking (eyes/sway.c)
s = Sheet(920, 392, 'An earthquake', 'Where the ground is while it shakes for one second, in pixels.',
          'Chart: the original ground jumps two pixels and back 30 times a second, Gentle sways softly five times a second')
x, y, wide, high, most, low, top = 78, 136, 800, 180, 90, -2.3, 2.3
at = lambda n, v: (x + wide * n / most, y + high - high * (v - low) / (top - low))
for v in (-2, -1, 0, 1, 2):
    s.line(x, at(0, v)[1], x + wide, at(0, v)[1])
    s.text(x - 10, at(0, v)[1] + 5, str(v).replace('-', '−'), 13, anchor='end')
for n in range(0, most + 1, 15):
    s.text(at(n, 0)[0], y + high + 22, '%.2f s' % (n / 60), 13, anchor='middle')
s.text(x + wide / 2, y + high + 46, 'time', 13, anchor='middle')
s.box(*at(0, 2), at(60, 0)[0] - at(0, 0)[0], at(0, 0)[1] - at(0, 2)[1], GAME, 3, .3)
s.text(at(61.5, 0)[0], at(0, 2.0)[1], 'the original jumps between 0 and 2,', 14, INK)
s.text(at(61.5, 0)[0], at(0, 2.0)[1] + 20, '30 times a second', 14, INK)
strength, sway = 0, []
for n in range(most + 1):
    strength = min(256, strength + 32) if n < 60 else max(0, strength - 20)
    sway.append(math.sin((n + 1) % 12 * 2 * math.pi / 12) * 1.5 * strength / 256)
s.path([at(n, v) for n, v in enumerate(sway)], SHOWN)
s.key(28, 92, [(GAME, 'the original'), (SHOWN, 'Gentle')])
s.save('gentle-shaking.svg')

# ---- still softening (eyes/still.c)
s = Sheet(920, 376, 'Still softening: no snap when the picture stops', 'Walking for about a second, then standing still. Calculated with the game’s own formulas.',
          'Chart: the softening fades to zero while walking and comes back after stopping')
speeds = [0] * 12 + [2] * 64 + [0] * 42
x, y, wide, high, most = 78, 126, 800, 180, len(speeds) - 1
axes(s, x, y, wide, high, [(n * 18, '%.1f s' % (n * .3)) for n in range(7)], [(v, '%d %%' % v) for v in (0, 20, 40, 60)], 'time',
     'how much the picture is softened', most, 72)
across = lambda n: x + wide * n / most
s.box(across(12), y, across(76) - across(12), high, '#ffffff', 0, .05)
s.text((across(12) + across(76)) / 2, y + 24, 'walking', 14, INK, 'middle')
s.text(across(5), y + high - 14, 'still', 14, INK, 'middle')
s.text(across(107), y + high - 14, 'still', 14, INK, 'middle')
for strong, colour in ((.65, SECOND), (.4, SHOWN)):
    now, soft = 1.0, []
    for speed in speeds_of(eased(places_of(speeds), GENTLE)):
        whole, has = strong * .25 ** 2 / 2, speed ** 2 / 192
        wanted = 0 if has >= whole else 1 - has / whole
        now = max(now - 1 / 6, min(now + 1 / 6, wanted))
        soft.append(100 * strong * now)
    s.path([(across(n), y + high - high * v / 72) for n, v in enumerate(soft)], colour)
s.key(600, 38, [(SHOWN, 'Medium'), (SECOND, 'Strong')])
s.save('still-softening.svg')
