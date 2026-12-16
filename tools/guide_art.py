"""Rebuild the offline UI animations for Discord and VoiceMeeter.

Run with Python 3.10+ and Pillow 10+ (python tools/guide_art.py).
Uses Inter regular/bold and DejaVu Sans Mono, with DejaVu Sans as fallback.
These are optional developer tools. The packages include the finished GIFs.

Only control labels, sample inputs and indicators belong on the canvas.
Keep all instructions and copy values in the plugin's localized Help data.
"""
from functools import lru_cache
from math import cos, sin, pi
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
W, H, SCALE = 864, 304, 2
FRAMES, MS = 55, 80
BG, FIELD, PANEL, EDGE = '#191a22', '#171820', '#292b37', '#424553'
INK, MUTED, BLUE, GREEN, GOLD = '#f7f8ff', '#aeb4c5', '#5865f2', '#59dbab', '#ffc16c'


@lru_cache(None)
def font(size, face):
    family = {'regular': 'Inter_400Regular.ttf', 'bold': 'Inter_700Bold.ttf',
              'mono': 'DejaVuSansMono.ttf'}[face]
    try:
        return ImageFont.truetype(family, size * SCALE)
    except OSError:
        return ImageFont.truetype('DejaVuSans-Bold.ttf' if face == 'bold' else 'DejaVuSans.ttf',
                                  size * SCALE)


def pixels(*values):
    return tuple(round(n * SCALE) for n in values)


def ease(t):
    t = max(0, min(1, t))
    return t * t * (3 - 2 * t)


class Canvas:
    def __init__(self, t):
        self.t = t
        self.img = Image.new('RGB', (W*SCALE, H*SCALE), BG)
        self.d = ImageDraw.Draw(self.img, 'RGBA')

    def box(self, x, y, w, h, color=PANEL, rad=9, edge=None, width=1):
        self.d.rounded_rectangle(pixels(x, y, x+w, y+h), rad*SCALE, color, edge, width*SCALE)

    def dot(self, x, y, r, color):
        self.d.ellipse(pixels(x-r, y-r, x+r, y+r), color)

    def line(self, points, color, width=2):
        self.d.line([pixels(x, y) for x, y in points], color, width*SCALE, joint='curve')

    def text(self, x, y, s, size=23, color=INK, face='bold', anchor='lm'):
        f = font(size, face)
        loc = pixels(x, y)
        left, top, right, bottom = self.d.textbbox(loc, s, font=f, anchor=anchor)
        assert 0 <= left < right <= W*SCALE and 0 <= top < bottom <= H*SCALE, s
        self.d.text(loc, s, color, font=f, anchor=anchor)
        return right / SCALE

    def button(self, x, y, w, label, color=BLUE):
        self.box(x, y, w, 54, color, 10)
        self.text(x+w/2, y+26, label, 22, FIELD if color == GOLD else INK, 'bold', 'mm')

    def highlight(self, x, y, w, h):
        self.box(x-5, y-5, w+10, h+10, None, 14, (255, 193, 108, 190), 3)

    def hand(self, start, end, *, click=True, at=.52):
        # Use a complete ease-in/out cycle. The point stays just inside
        # the control's edge so its label remains legible.
        t = self.t
        move = ease((t-at+.30)/.24) * (1-ease((t-at-.30)/.17))
        x, y = [a+(b-a)*move for a, b in zip(start, end)]
        y -= 9*sin(move*pi)
        phase = (t-at)/.20
        if click and 0 <= phase <= 1:
            r = 8+23*ease(phase)
            self.d.ellipse(pixels(x-r, y-r, x+r, y+r), None,
                           (255, 193, 108, round(235*(1-phase))), 3*SCALE)
        self.dot(x, y, 17+3*cos(4*pi*t), (255, 193, 108, 60))
        scale = .84 if click and 0 <= phase < .32 else 1.
        path = [(0, 0), (2, 31), (10, 24), (18, 39), (26, 34), (18, 20), (30, 19), (0, 0)]
        def poly(dy):
            return [pixels(x+u*scale, y+v*scale+dy) for u, v in path]
        self.d.polygon(poly(3), (0, 0, 0, 95))
        self.d.polygon(poly(0), GOLD, '#18161c', width=2*SCALE)

    def typing(self, x, y, value, start=0, end=.33, *, size=24, prefix='', face='mono'):
        part = value[:round(len(value)*ease((self.t-start)/(end-start)))]
        if self.t > .95:
            part = ''
        edge = self.text(x, y, prefix+part, size, INK, face) if part or prefix else x
        if self.t < end or (self.t*5)%1 < .50:
            self.line([(edge+2,y-14),(edge+2,y+14)], GOLD)

    def mask(self, x, y, count=18):
        for i in range(count):
            self.dot(x+15*i, y, 4, INK)

    def logo(self, x, y, color):
        for i in range(4):
            self.box(x+23*(i%2), y+23*(i//2), 19, 19, color, 4)

    def user(self, x, y, color):
        self.dot(x, y-10, 11, color)
        self.box(x-20, y+6, 40, 15, color, 8)

    def copy(self, x, y):
        for a,b in [(0,0),(-6,6)]:
            self.box(x+a,y+b,17,21,FIELD,4,MUTED,2)


def discord(c, step):
    if step == 1:
        c.text(42,66,'Applications',29)
        c.button(578,39,246,'New Application')
        c.highlight(578,39,246,54)
        for i,tint in enumerate(('#434767','#374758','#393c4e')):
            x=40+268*i
            c.box(x,125,247,139,PANEL,13,EDGE)
            c.box(x+18,143,65,64,tint,13)
            for j,h in enumerate([17,33,25,12]):
                c.box(x+30+j*12,175-h/2,6,h,'#a7b4ea',3)
            c.box(x+18,227,120,12,EDGE,6)
            for j in range(3):
                c.dot(x+197+11*j,157,3,MUTED)
        c.hand((482,151),(792,83))
    elif step == 2:
        c.box(110,23,644,258,PANEL,17,EDGE)
        c.text(147,62,'Name')
        c.box(147,87,570,57,FIELD,9,'#8792ff',2)
        c.typing(167,115,'Stream Pad',face='regular')
        checked = .37 <= c.t < .95
        c.box(147,174,25,25,BLUE if checked else FIELD,5,BLUE if checked else MUTED,2)
        if checked:
            c.line([(152,185),(158,192),(167,180)],INK,3)
        c.box(187,175,246,9,'#585d72',4)
        c.box(187,193,180,8,EDGE,4)
        c.button(546,198,171,'Create',BLUE if checked else '#474e8e')
        c.highlight(546,198,171,54)
        c.hand((165,193),(688,240),at=.61)
    elif step <= 6:
        c.box(0,0,263,H,'#22232c',0)
        c.line([(262,0),(262,H)],EDGE,1)
        c.logo(27,21,'#95a5ff')
        c.text(84,41,'Stream Pad',20)
        c.line([(23,81),(238,81)],EDGE,1)
        for i,label in enumerate(('General Information','Installation','OAuth2')):
            y=98+61*i
            selected=i==(0 if step==6 else 2)
            if selected:
                c.box(15,y,231,49,'#404457',9)
            c.text(28,y+24,label,19,INK if selected else MUTED,'regular')
        if step==3:
            c.text(304,68,'Client ID')
            c.box(304,94,515,62,FIELD,9,EDGE)
            c.mask(328,125)
            c.copy(775,111)
            c.box(304,196,194,15,EDGE,6)
            c.box(304,228,410,13,'#353846',6)
            c.highlight(15,220,231,49)
            c.hand((368,164),(184,247))
        elif step==4:
            c.text(304,66,'Redirects',26)
            c.box(304,104,471,11,EDGE,6)
            c.box(304,127,323,11,'#363948',6)
            c.button(304,185,203,'Add Redirect')
            c.highlight(304,185,203,54)
            c.hand((642,145),(485,226))
        elif step==5:
            c.text(304,60,'Redirects',26)
            c.box(304,93,515,60,FIELD,9,'#8792ff',2)
            c.typing(325,123,'http://localhost')
            c.button(592,200,227,'Save Changes','#16834f')
            c.highlight(592,200,227,54)
            c.hand((501,141),(791,242),at=.60)
        else:
            c.text(304,68,'Application ID',26)
            c.mask(310,124)
            c.button(304,184,132,'Copy')
            c.highlight(304,184,132,54)
            if .54 < c.t < .91:
                c.line([(466,213),(475,222),(492,201)],GREEN,4)
            c.hand((590,165),(418,225))
    elif step==7:
        c.box(73,21,718,262,PANEL,15,EDGE)
        c.text(111,62,'Application ID',23)
        c.box(111,96,642,60,FIELD,9,GOLD,2)
        c.mask(138,126,18 if .17 < c.t < .95 else 0)
        c.button(111,194,311,'Save ID',EDGE)
        c.button(442,194,311,'Connect',GOLD)
        c.highlight(442,194,311,54)
        c.hand((290,135),(699,230))
    else:
        c.box(142,17,580,270,PANEL,18,EDGE)
        c.dot(328,97,48,'#464051')
        c.logo(307,76,GOLD)
        for i in range(5):
            c.dot(393+i*19,97,4,MUTED)
        c.dot(536,97,48,BLUE)
        c.user(536,97,INK)
        c.line([(176,174),(688,174)],EDGE,1)
        c.button(186,202,186,'Cancel',EDGE)
        c.button(461,202,217,'Authorize')
        c.highlight(461,202,217,54)
        c.hand((440,141),(645,240))


def mixer(c, step, gain, command):
    # Four strips, with input 3 highlighted. The fader and routing
    # button stay unchanged on hover while the API value appears above.
    c.box(12,12,840,55,'#12141c',10,EDGE)
    visible=step==3 or step==2 and .46 < c.t < .94
    c.text(34,39,'API:',23,GREEN,'mono')
    if visible:
        c.text(117,39,command,25,INK,'mono')
    else:
        c.box(118,33,150,12,EDGE,6)
    if step==3:
        c.highlight(15,14,834,51)
    for i in range(4):
        x=13+i*212
        selected=i==2
        c.box(x,83,201,208,'#303846' if selected else PANEL,12,'#657185' if selected else EDGE)
        c.text(x+100,109,f'Stereo Input {i+1}',20,INK if selected else MUTED,'bold','mm')
        c.line([(x+16,131),(x+185,131)],EDGE,1)
        for k in range(2):
            for j in range(13):
                power=5+i+2*sin(6*pi*c.t+i+k)
                c.box(x+15+10*k,267-j*9,7,6,GREEN if j < power else '#171d26',2)
        for j in range(11):
            c.line([(x+53,151+j*10),(x+61+(4 if j%5==0 else 0),151+j*10)],MUTED,1)
        c.box(x+89,147,6,110,FIELD,3)
        y=[202,176,187,215][i]
        c.box(x+73,y-18,38,40,'#10101c',5)
        c.box(x+73,y-20,38,39,'#d0d5e2',5)
        c.line([(x+74,y),(x+110,y)],FIELD,3)
        c.text(x+89,272,'0.0 dB',15,MUTED,'bold','mm')
        for j in range(3):
            c.box(x+129,144+46*j,55,36,FIELD if j else GREEN,7)
            c.text(x+156,162+46*j,f'A{j+1}',18,INK if j else FIELD,'bold','mm')
        if selected:
            if step==1:
                c.highlight(x+10,92,181,34)
            elif step==2:
                control = (x+73,y-20,38,40) if gain else (x+129,190,55,36)
                c.highlight(*control)
    target=(544,199) if gain else (612,217)
    if step==1:
        c.hand((701,223),(607,121),click=False)
    elif step==2:
        c.hand((705,131),target,click=False)
    else:
        # Retain the hovering cursor in the mixer. The live readout above
        # is highlighted instead of suggesting that users click it.
        c.hand(target,target,click=False)


def voicemeeter(c, step, gain):
    key='.Gain' if gain else '.A2'
    first='Strip[2]'+key
    second='Strip[3]'+key
    command=first+' = '+('0.00;' if gain else '0;')
    if step<=3:
        mixer(c,step,gain,command)
        return
    c.box(40,22,784,260,PANEL,16,EDGE)
    prefix=first if gain else first+' = 1'
    suffix=';'+second+('' if gain else ' = 1;')
    pair=prefix+suffix
    if step==6 and c.t > .52:
        c.box(88,62,688,72,FIELD,9,EDGE)
        c.text(111,98,pair,24,INK,'mono')
        c.button(88,186,688,'Apply settings',GOLD)
        c.highlight(88,186,688,54)
        c.hand((733,197),(567,220),at=.80)
        return
    c.text(88,63,'API parameter',23)
    c.box(88,97,688,63,FIELD,9,GOLD if step!=6 else EDGE,2)
    if step==4:
        c.typing(108,128,command,end=.59)
        c.highlight(88,97,688,63)
        c.hand((563,196),(708,144),click=False)
    elif step==5:
        c.typing(108,128,suffix,prefix=prefix,end=.58)
        c.highlight(88,97,688,63)
        c.hand((657,204),(115+len(prefix)*14.5,145),click=False)
    else:
        c.text(108,128,pair,24,INK,'mono')
    c.button(549,193,227,'Fill fields',GOLD)
    if step==6:
        c.highlight(549,193,227,54)
        c.hand((704,153),(742,232),at=.28)


def frame(kind,step,t):
    canvas=Canvas(t)
    if kind=='room':
        discord(canvas,step)
    else:
        voicemeeter(canvas,step,kind=='gain')
    return canvas.img.resize((W,H),Image.Resampling.LANCZOS)


def palette(kind,count):
    # Keep colors fixed across all animation frames, so static UI is cheap
    # to encode and labels never flicker as the pointer moves.
    atlas=Image.new('RGB',(W*2,H*count))
    for n in range(count):
        for col,t in enumerate((.10,.70)):
            atlas.paste(frame(kind,n+1,t),(col*W,n*H))
    return atlas.quantize(256,method=Image.Quantize.MEDIANCUT)


def save(path,frames):
    frames[0].save(path,save_all=True,append_images=frames[1:],duration=MS,
                   loop=0,disposal=1,optimize=True)
    print(path.name, path.stat().st_size, flush=True)


def main():
    for kind,folder,count in [('room','Discord',8),('api','VoiceMeeter',6),('gain','VoiceMeeter',6)]:
        dest=ROOT/folder/'images'
        colors=palette(kind,count)
        full=[]
        for step in range(1,count+1):
            # Start with the complete example visible for reduced-motion users.
            start = 0 if step==6 and kind!='room' else 36
            frames=[frame(kind,step,((i+start)%FRAMES)/FRAMES).quantize(
                palette=colors,dither=Image.Dither.NONE) for i in range(FRAMES)]
            save(dest/f'{kind}-step-{step}.gif',frames)
            full.extend(frames)
        save(dest/f'{kind}-guide.gif',full)


if __name__=='__main__':
    main()
