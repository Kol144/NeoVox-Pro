"""Build the two offline PDF editions from the checked-in Markdown and editor captures."""
from __future__ import annotations

from html import escape
from pathlib import Path
import re
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.utils import ImageReader
from reportlab.pdfgen.canvas import Canvas
from reportlab.platypus import Paragraph, Table, TableStyle

DOC = Path(__file__).resolve().parents[1] / "Documentation"
VERSION = re.search(r"project\(NeoVoxPro VERSION ([\d.]+)", (DOC.parent / "CMakeLists.txt").read_text())[1]
W, H = A4
LEFT = 42
WIDTH = W - 2*LEFT
INK = "#122434"
SUB = "#436070"
BRIGHT = "#4CE3C6"
BODY = "#273D4C"
ACCENT = "#006D65"
TINT = "#E6F7F4"
FONT = "Helvetica"


def p(text, size=10.6, leading=14.9, color=BODY, bold=False):
    # Only the small, deliberately restricted Markdown subset used in the manuals.
    content = escape(text)
    content = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", content)
    content = re.sub(r"\x60(.+?)\x60", r'<font name="Courier" size="9.4">\1</font>', content)
    content = content.replace("→", " &gt; ")
    return Paragraph(content, ParagraphStyle(
        "text", fontName=FONT+("-Bold" if bold else ""), fontSize=size, leading=leading,
        textColor=colors.HexColor(color), spaceBefore=0, spaceAfter=0, splitLongWords=True))


def letter(c, x, y, text, size, color, bold=False):
    c.setFillColor(colors.HexColor(color))
    c.setFont(FONT+("-Bold" if bold else ""), size)
    c.drawString(x, y, text)


def rect(c, x, y, w, h, color, r=0):
    c.setFillColor(colors.HexColor(color))
    c.roundRect(x, y, w, h, r, stroke=0, fill=1)


def chrome(c, title, page, pages, language):
    rect(c, 0, H-63, W, 63, "#0C1824")
    for i, size in enumerate((10, 25, 16, 29, 13)):
        rect(c, LEFT+i*5, H-32-size/2, 2.8, size, BRIGHT if i < 3 else "#76B2FF", 1.4)
    letter(c, LEFT+32, H-38, "NeoVox", 18, "#FFFFFF", True)
    rect(c, LEFT+106, H-42, 34, 20, "#113B42", 4)
    letter(c, LEFT+112, H-35.2, "PRO", 9.8, BRIGHT, True)
    right = f"{title}    /    {language}"
    letter(c, W-LEFT-c.stringWidth(right, FONT, 10), H-35.5, right, 10, "#D1DFE9")
    rect(c, LEFT, 46, WIDTH, .8, "#DCE6E8")
    letter(c, LEFT, 26, f"NeoVox Pro   /   {VERSION}    ·    VST3    ·    Windows x64", 9, SUB)
    letter(c, W-LEFT-38, 26, f"{page:02}  /  {pages:02}", 9, ACCENT, True)
    for i in range(pages):
        dx = WIDTH / pages
        rect(c, LEFT+i*dx, 45, dx-3, 2.2, ACCENT if i+1 == page else "#DCE6E8")


def grid(rows):
    n = len(rows[0])
    if n not in (2, 3, 4, 5) or any(len(row) != n for row in rows):
        raise ValueError(f"Bad table {rows[0]}")
    parts = {2: (.285, .715), 3: (.32, .16, .52),
             4: (.22, .26, .26, .26), 5: (.23, .18, .18, .20, .21)}[n]
    cells = [[p(val, 9.6, 12.6, "#FFFFFF" if i == 0 else INK if j == 0 else BODY, i == 0 or j == 0)
              for j, val in enumerate(row)] for i, row in enumerate(rows)]
    table = Table(cells, [WIDTH*f for f in parts])
    table.setStyle(TableStyle([
        ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.HexColor("#F1F6F8"), colors.white]),
        ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor(INK)),
        ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
        ("LINEBELOW", (0, -1), (-1, -1), .6, colors.HexColor("#BDD0D7")),
        ("TOPPADDING", (0, 0), (-1, -1), 5.3), ("BOTTOMPADDING", (0, 0), (-1, -1), 5.3),
        ("LEFTPADDING", (0, 0), (-1, -1), 8), ("RIGHTPADDING", (0, 0), (-1, -1), 6)]))
    return table


def page(c, lines, index):
    title = lines[0].strip()
    if c.stringWidth(title, FONT+"-Bold", 23) > WIDTH-49:
        raise ValueError(f"Title too long {title}")
    key = f"page{index}"
    c.bookmarkPage(key)
    c.addOutlineEntry(title, key)
    y = H-112
    rect(c, LEFT, y-3, 34, 26, TINT, 5)
    letter(c, LEFT+8, y+5, f"{index:02}", 15, ACCENT, True)
    letter(c, LEFT+46, y, title, 23, INK, True)
    y -= 18
    lines = [t.strip() for t in lines[1:] if t.strip()]
    while lines:
        raw = lines.pop(0)
        x, width, gap = LEFT, WIDTH, 8
        if raw.startswith("!["):
            m = re.fullmatch(r"!\[(.+)\]\((Images/[\w-]+.png)\)", raw)
            if not m:
                raise ValueError(f"Unexpected image {raw}")
            img = ImageReader(str(DOC / m[2]))
            w, h = img.getSize()
            height = WIDTH*h/w
            y -= height+3
            c.drawImage(img, x, y, WIDTH, height)
            y -= 6
            block = p(m[1], 9.1, 12, SUB)
            gap = 10
        elif raw.startswith("|"):
            rows = [raw]
            while lines and lines[0].startswith("|"):
                rows.append(lines.pop(0))
            block = grid([[a.strip() for a in row[1:-1].split("|")] for row in rows
                          if not re.fullmatch(r"[-:| ]+", row)])
            gap = 12
        elif raw.startswith("### "):
            y -= 5
            block = p(raw[4:], 13.3, 16.7, ACCENT, True)
            gap = 5
        elif raw.startswith("> "):
            block = p(raw[2:], 10.1, 14.3, "#0C484B")
            x += 13
            width -= 26
            ht = block.wrap(width, H)[1]
            rect(c, LEFT, y-ht-18, WIDTH, ht+18, TINT, 5)
            rect(c, LEFT, y-ht-16, 2.7, ht+14, "#0EA88F", 1.3)
            y -= 8
            gap = 20
        elif raw.startswith("- "):
            rect(c, x+1, y-9, 4.5, 4.5, ACCENT, 1)
            block = p(raw[2:])
            x += 13
            width -= 13
            gap = 5
        else:
            block = p(raw)
        height = block.wrap(width, H)[1]
        y -= height
        block.drawOn(c, x, y)
        y -= gap
    if y+gap < 55:
        raise ValueError(f"{title} overflows page {index} by {55-y-gap:.1f} pt")
    return round(y+gap-55)


def build(language):
    base = DOC / f"Manual-{language}"
    text = base.with_suffix(".md").read_text(encoding="utf-8").strip()
    header, *pages = text.split("\n## ")
    title = header.strip().removeprefix("# ")
    tmp = base.with_suffix(".pdf.tmp")
    canvas = Canvas(str(tmp), pagesize=A4, invariant=True, pageCompression=True, lang=language.lower())
    canvas.setTitle(f"NeoVox Pro {VERSION} | {title}")
    canvas.setAuthor("NeoVox Pro")
    canvas.setCreator("NeoVox Pro")
    canvas.setSubject("VST3 | Windows x64")
    for i, body in enumerate(pages, 1):
        chrome(canvas, title, i, len(pages), language)
        gap = page(canvas, body.strip().splitlines(), i)
        print(f"{language} {i:02} · free space {gap:3} pt · {body.splitlines()[0]}")
        canvas.showPage()
    canvas.save()
    tmp.replace(base.with_suffix(".pdf"))


if __name__ == "__main__":
    for lang in ("ES", "EN"):
        build(lang)
