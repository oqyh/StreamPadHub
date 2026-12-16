"""Rebuild just the Discord action icons with Python 3 and Inkscape 1.2+.
The checked-in PNGs are ready to package. Normal plugin builds skip this tool.
Copyright (c) 2026 GoldKingZ.
"""
from pathlib import Path
from subprocess import run

OUTPUT = Path(__file__).resolve().parents[1] / "Discord" / "images"
# Foreground and top-left tint. The lower corner stays dark in every state.
GREEN = "#55ebb0", "#203d3d"
RED = "#ff6884", "#45283e"
PURPLE = "#ab9aff", "#343552"
GREY = "#a1acbd", "#333846"

MIC = '''
<rect x="66" y="32" width="28" height="49" rx="14"/>
<path d="M49 68a31 30 0 0 0 62 0 M80 99v14 M66 113h28"/>'''
HEADPHONES = '''
<path d="M44 95V70a36 36 0 1 1 72 0v25"/>
<rect x="44" y="70" width="18" height="35" rx="5"/>
<rect x="98" y="70" width="18" height="35" rx="5"/>'''
CAMERA = '''
<rect x="39" y="48" width="55" height="52" rx="6"/>
<path d="M94 65l27-17v52L94 83"/>'''
SCREEN = '''
<rect x="37" y="40" width="86" height="56" rx="8"/>
<path d="M80 96v15 M61 111h38"/>'''
SHARE = SCREEN + '''<path d="M80 82V55 M66 69l14-14 14 14"/>'''
HANDSET = '''
<path d="M35 86Q37 66 80 66T125 86v9q0 5-6 5h-14q-6 0-6-6v-9q-19-6-38 0v9q0 6-6 6H41q-6 0-6-5Z"/>'''
RINGING = '<path d="M80 48V34M59 53l-8-12M101 53l8-12" stroke="#55ebb0"/>'
LINK = '''
<path d="M71 59l14-14a21 21 0 1 1 30 30l-14 14
         M89 89l-14 14a21 21 0 1 1-30-30l14-14 M65 89l30-30"/>'''
SLASH = '''
<path d="M40 34L120 114" stroke="#20202e" stroke-width="17"/>
<path d="M40 34L120 114" stroke-width="8"/>'''
UNAVAILABLE = '''
<circle cx="111" cy="96" r="22" stroke-width="5" stroke="#1c1e2a" fill="#b2bdcd"/>
<path d="M111 87v10 M111 105v.1" stroke="#1c1e2a" stroke-width="6"/>'''

ICONS = {
    "connect": (PURPLE, LINK),
    "mic-on": (GREEN, MIC),
    "mic-off": (RED, MIC + SLASH),
    "deafen-on": (RED, HEADPHONES + SLASH),
    "deafen-off": (GREEN, HEADPHONES),
    "camera-on": (GREEN, CAMERA),
    "camera-off": (RED, CAMERA + SLASH),
    "camera-na": (GREY, CAMERA + UNAVAILABLE),
    "share-on": (GREEN, SHARE),
    "share-off": (RED, SCREEN + SLASH),
    "share-na": (GREY, SHARE + UNAVAILABLE),
    "disconnect-on": (RED, HANDSET + RINGING),
    "disconnect-off": (PURPLE, HANDSET + SLASH),
    "disconnect-na": (GREY, HANDSET + UNAVAILABLE),
}


def svg(colors, glyph):
    ink, tint = colors
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="160" height="160" viewBox="0 0 160 160">
    <defs>
      <linearGradient id="bg" x2="1" y2="1">
        <stop stop-color="{tint}"/><stop offset="1" stop-color="#131622"/>
      </linearGradient>
    </defs>
    <rect x="5" y="5" width="150" height="150" rx="32" fill="url(#bg)"
          stroke="{ink}" stroke-opacity=".76" stroke-width="3"/>
    <g fill="none" stroke="{ink}" stroke-width="7.5" stroke-linejoin="round" stroke-linecap="round">
      {glyph}
      <path d="M65 134h30" stroke-width="5"/>
    </g>
    </svg>'''


if __name__ == "__main__":
    for name, (colors, glyph) in ICONS.items():
        result = run(["inkscape", "--pipe", "--export-type=png", "--export-filename=-"],
                     input=svg(colors, glyph).encode(), capture_output=True, check=True)
        if not result.stdout.startswith(b"\x89PNG\r\n\x1a\n"):
            raise RuntimeError(result.stderr.decode(errors="replace"))
        (OUTPUT / f"{name}.png").write_bytes(result.stdout)
