"""Scale the baseline 150 percent theme, retaining single pixel edges."""
from pathlib import Path
import re
import sys

scale = int(sys.argv[1])
assert scale in (100, 125, 150, 200)
def px(match):
    n = int(match[1])
    return f"{max(1, round(n * scale / 150)) if n else 0}px"

css = Path('data/tascam-gtk.css').read_text(encoding="utf-8")
Path(f"data/style-{scale}.css").write_text(re.sub(r"(?<![\d.])(\d+)px", px, css), encoding="utf-8")

