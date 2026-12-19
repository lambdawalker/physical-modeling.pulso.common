#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Add a browser entry to the generated guide only after the web build succeeds."""
import sys
from pathlib import Path
page=Path(sys.argv[1]);text=page.read_text()
marker='<main id="main">'
if marker not in text:raise SystemExit('Guide layout changed: missing main element')
text=text.replace(marker,marker+'\n<section class="resources"><div class="links"><a href="play/">Play in your browser ↗</a></div></section>',1)
page.write_text(text)
