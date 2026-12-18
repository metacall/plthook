#!/usr/bin/env python3
"""Draws the figures of README.md as SVG.

Usage: python3 images/figures.py [OUTPUT_DIRECTORY]   (default: the directory of this script)

Every box and arrow is placed at fixed coordinates, and every arrow is made of
horizontal and vertical segments that end with a horizontal one of at least
24 pixels, so it enters its box straight from behind its head.
"""
import os
import sys

CW, LH, PAD, FS = 7.8, 16, 8, 13       # char width, line height, padding, font size (monospace)
GREEN, BLUE, RED, INK = "#00a000", "#0040ff", "#e00000", "#222"
TOP = 40                               # the top of the objects; their titles are above it
CALL = 4                               # the line "    foo_func();" of a body


class Svg:
    def __init__(self):
        self.items = []

    def text(self, x, y, s, color=INK):
        s = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        self.items.append('<text x="%.1f" y="%.1f" fill="%s" xml:space="preserve">%s</text>' % (x, y, color, s))

    def rect(self, x, y, w, h, color=INK):
        self.items.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="#fff" stroke="%s" '
                          'stroke-width="1.2"/>' % (x, y, w, h, color))

    def line(self, x1, y1, x2, y2):
        self.items.append('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="2"/>'
                          % (x1, y1, x2, y2, INK))

    def arrow(self, points, color, head=True):
        """A line through points; with head=False it only joins another arrow."""
        pts = " ".join("%.1f,%.1f" % p for p in points)
        self.items.append('<polyline points="%s" fill="none" stroke="%s" stroke-width="2" stroke-linejoin="miter" '
                          'stroke-linecap="butt"%s/>'
                          % (pts, color, ' marker-end="url(#a%s)"' % color[1:] if head else ""))

    def render(self, w, h):
        markers = "".join(
            '<marker id="a%s" viewBox="0 0 10 10" refX="10" refY="5" markerUnits="userSpaceOnUse" '
            'markerWidth="10" markerHeight="9" orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="%s"/></marker>'
            % (c[1:], c) for c in (GREEN, BLUE, RED))
        return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" '
                'font-family="DejaVu Sans Mono, Menlo, Consolas, monospace" font-size="%d">\n'
                '<defs>%s</defs>\n<rect width="100%%" height="100%%" fill="#fff"/>\n%s\n</svg>\n'
                % (w, h, w, h, FS, markers, "\n".join(self.items)))


class Code:
    """A box of code; line(i) is the y of the middle of its i-th line."""
    def __init__(self, svg, x, y, lines, red=()):
        self.x, self.y = x, y
        self.w = max(len(l) for l in lines) * CW + 2 * PAD
        self.h = len(lines) * LH + 2 * PAD
        svg.rect(x, y, self.w, self.h)
        for i, l in enumerate(lines):
            svg.text(x + PAD, y + PAD + LH * (i + 1) - 4, l, RED if i in red else INK)

    def line(self, i):
        return self.y + PAD + LH * (i + 0.5)

    @property
    def right(self):
        return self.x + self.w


def code(addr, body, before=()):
    """The lines of a box: "program code:", the lines before the function, its address and its body."""
    return ["program code:"] + list(before) + [" %s:" % addr] + ["  " + l for l in body]


def body(f, call="foo_func"):
    return ["%s() {" % f, "  ...", "  %s();" % call, "  ...", "}"]


class Plt:
    """The table of PLT entries; row(i) is the y of the middle of its i-th entry."""
    def __init__(self, svg, x, y, rows):
        self.x, self.y = x, y
        self.w = 19 * CW
        svg.text(x, y + LH - 4, "PLT Entries")
        svg.text(x + 2 * CW, y + 2 * LH - 4, "name")
        svg.text(x + 11 * CW, y + 2 * LH - 4, "address")
        for i, (name, addr, color) in enumerate(rows):
            top = y + 2 * LH + 3 + i * (LH + 4)
            svg.line(x, top, x + self.w, top)
            svg.text(x + CW * 0.3, top + LH - 2, name)
            svg.text(x + 10.5 * CW, top + LH - 2, addr, color)
        bottom = y + 2 * LH + 3 + len(rows) * (LH + 4)
        svg.line(x, bottom, x + self.w, bottom)

    def row(self, i):
        return self.y + 2 * LH + 3 + i * (LH + 4) + (LH + 4) / 2

    @property
    def right(self):
        return self.x + self.w


def cluster(svg, x, w, h, title):
    tw = len(title) * CW + 2 * 5
    svg.rect(x, TOP - 20, tw, 20)
    svg.text(x + 5, TOP - 6, title)
    svg.rect(x, TOP, w, h)


def figure(n):
    """1: before hooking; 2: hooked; 3: the hook in libbar.so calls foo_func through
    its PLT entry; 4: the hook in the program calls foo_func through a pointer."""
    s = Svg()
    hook_addr = {1: None, 2: "0x??????", 3: "0x800600", 4: "0x400600"}[n]
    plt_foo = hook_addr or "0x603400"

    # the three objects, side by side; the one with the hook is taller
    cluster(s, 20, 335, 440 if n == 4 else 300, "program (0x400000)")
    cluster(s, 385, 190, 300, "libfoo.so (0x600000)")
    cluster(s, 600, 210, 430 if n == 3 else 300, "libbar.so (0x800000)")

    func1 = Code(s, 44, TOP + 20, code("0x400300", body("func1")))
    func2 = Code(s, 200, TOP + 20, code("0x400400", body("func2")))
    plt = Plt(s, 56, TOP + 190, [("bar_func", "0x800300", INK), ("foo_func", plt_foo, RED if hook_addr else INK)])
    foo = Code(s, 420, TOP + 20, code("0x603400", ["foo_func() {", "  ...", "}"]))
    some = Code(s, 420, TOP + 150, code("0x604500", body("some_func")))
    bar = Code(s, 636, TOP + 20, code("0x800300", body("bar_func")))
    bplt = Plt(s, 640, TOP + 210, [("foo_func", "0x603400", INK)])

    # relative addressing: the calls
    s.arrow([(func1.x, func1.line(CALL)), (32, func1.line(CALL)), (32, plt.row(1)), (plt.x - 1, plt.row(1))], GREEN)
    s.arrow([(func2.x, func2.line(CALL)), (188, func2.line(CALL)), (188, TOP + 172), (32, TOP + 172)], GREEN, head=False)
    # when two arrows point to the address of foo_func from the left, they are drawn apart
    gap = 5 if n in (1, 4) else 0
    s.arrow([(some.x, some.line(CALL)), (396, some.line(CALL)), (396, foo.line(1) + gap),
             (foo.x - 1, foo.line(1) + gap)], GREEN)
    s.arrow([(bar.x, bar.line(CALL)), (612, bar.line(CALL)), (612, bplt.row(0)), (bplt.x - 1, bplt.row(0))], GREEN)

    # absolute addressing: the addresses in the PLT entries
    s.arrow([(plt.right + 2, plt.row(0)), (364, plt.row(0)), (364, 12), (592, 12), (592, bar.line(1) - 4),
             (bar.x - 1, bar.line(1) - 4)], BLUE)
    if n == 1:
        s.arrow([(plt.right + 2, plt.row(1)), (372, plt.row(1)), (372, foo.line(1) - gap),
                 (foo.x - 1, foo.line(1) - gap)], BLUE)
    s.arrow([(bplt.right + 2, bplt.row(0)), (822, bplt.row(0)), (822, TOP + 275), (580, TOP + 275),
             (580, foo.line(1) + 4), (foo.right + 1, foo.line(1) + 4)], BLUE)

    if n == 1:
        for i, (c, label) in enumerate([(GREEN, "relative addressing"), (BLUE, "absolute addressing")]):
            y = TOP + 315 + i * 18
            s.arrow([(22, y), (62, y)], c)
            s.text(70, y + 4, label)
        height = TOP + 350
    elif n == 2:
        # the hook, somewhere: the PLT entry of the program points to it
        hook = Code(s, 420, TOP + 320, code("0x??????", ["hook_foo_func() {", "  ...", "}"]), red=(1,))
        s.arrow([(plt.right + 2, plt.row(1)), (372, plt.row(1)), (372, hook.line(1)), (hook.x - 1, hook.line(1))], RED)
        height = hook.y + hook.h + 10
    elif n == 3:
        # the hook in libbar.so calls foo_func through the PLT entry of libbar.so
        hook = Code(s, 636, TOP + 285, code("0x800600", body("hook_foo_func")), red=(1,))
        s.arrow([(plt.right + 2, plt.row(1)), (372, plt.row(1)), (372, hook.line(1)), (hook.x - 1, hook.line(1))], RED)
        s.arrow([(hook.x, hook.line(CALL)), (612, hook.line(CALL)), (612, bplt.row(0))], GREEN, head=False)
        height = TOP + 440
    else:
        # the hook in the program calls foo_func through a pointer to its address
        hook = Code(s, 56, TOP + 280, code("0x400600", body("hook_foo_func", "foo_func_addr"),
                                           before=["static void (*foo_func_addr)();"]), red=(2,))
        s.arrow([(plt.right + 2, plt.row(1)), (340, plt.row(1)), (340, hook.line(2)), (hook.right + 1, hook.line(2))], RED)
        s.arrow([(hook.right, hook.line(1)), (372, hook.line(1)), (372, foo.line(1) - gap),
                 (foo.x - 1, foo.line(1) - gap)], BLUE)
        s.arrow([(hook.x, hook.line(CALL + 1)), (32, hook.line(CALL + 1)), (32, hook.line(1)),
                 (hook.x - 1, hook.line(1))], GREEN)
        height = TOP + 450
    return s.render(840, int(height))


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
    for n in (1, 2, 3, 4):
        with open(os.path.join(out, "figure%d.svg" % n), "w") as f:
            f.write(figure(n))
