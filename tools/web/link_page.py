#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Make the playable edition the guide's primary action after a successful build."""
import sys
from pathlib import Path

page = Path(sys.argv[1])
text = page.read_text()
start = text.find('<section class="hero">')
if start < 0:
    raise SystemExit('Guide layout changed: missing hero')
end = text.find('</section>', start)
marker = '<div class="buttons">'
position = text.find(marker, start, end)
if position < 0:
    raise SystemExit('Guide layout changed: missing hero buttons')
if 'id="play-browser"' not in text[start:end]:
    position += len(marker)
    text = text[:position] + '<a id="play-browser" href="play/">Play in your browser <span aria-hidden="true">↗</span></a>' + text[position:]
    position = text.find(marker, start)
    text = text[:position] + '<p class="browser-note">Play it now with touch, your keyboard or MIDI. No installation required.</p>' + text[position:]
page.write_text(text)
