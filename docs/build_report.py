"""Build Report.pdf and the Mermaid-source class diagram image from Report.md."""
from pathlib import Path
import html
import re
import subprocess
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import letter
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib.units import inch
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, Preformatted, Image as RLImage, PageBreak, KeepTogether

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
FENCE = chr(96) * 3


def render_diagram():
    source = DOCS / "engine-class-diagram.mmd"
    output = DOCS / "engine-class-diagram.png"
    subprocess.run(
        ["npx", "--yes", "@mermaid-js/mermaid-cli", "-i", str(source), "-o", str(output),
         "-b", "white", "--scale", "1.25"],
        check=True,
        cwd=ROOT,
    )


def inline(text):
    text = html.escape(text, quote=False)
    code_tokens = []
    tick = chr(96)
    def save_code(match):
        code_tokens.append(match.group(1))
        return f"@@CODE{len(code_tokens)-1}@@"
    text = re.sub(tick + r"(.+?)" + tick, save_code, text)
    text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"\*([^\s*](?:[^*]*[^\s*])?)\*", r"<i>\1</i>", text)
    for index, code in enumerate(code_tokens):
        text = text.replace(f"@@CODE{index}@@", '<font name="Courier">' + html.escape(code, quote=False) + "</font>")
    return text


def build_pdf():
    base = getSampleStyleSheet()
    base.add(ParagraphStyle(name="Cover", parent=base["Title"], fontName="Helvetica-Bold",
                            fontSize=22, leading=27, textColor=colors.HexColor("#153252"),
                            alignment=TA_CENTER, spaceAfter=12))
    base.add(ParagraphStyle(name="SubtitleX", parent=base["Normal"], fontSize=10.5, leading=15,
                            alignment=TA_CENTER, textColor=colors.HexColor("#40516d"), spaceAfter=4))
    base.add(ParagraphStyle(name="H1X", parent=base["Heading1"], fontSize=16, leading=19.25,
                            textColor=colors.HexColor("#153252"), spaceBefore=8.25, spaceAfter=6.25, keepWithNext=True))
    base.add(ParagraphStyle(name="H2X", parent=base["Heading2"], fontSize=12, leading=14.25,
                            textColor=colors.HexColor("#24527a"), spaceBefore=6.5, spaceAfter=3.25, keepWithNext=True))
    base.add(ParagraphStyle(name="BodyX", parent=base["BodyText"], fontSize=9.8, leading=12.4, spaceAfter=4.5))
    base.add(ParagraphStyle(name="TableX", parent=base["BodyText"], fontSize=8.0, leading=9.7, spaceAfter=0))
    base.add(ParagraphStyle(name="TableHeadX", parent=base["TableX"], fontName="Helvetica-Bold", textColor=colors.white))
    base.add(ParagraphStyle(name="CodeX", fontName="Courier", fontSize=7.7, leading=10,
                            leftIndent=8, rightIndent=6, backColor=colors.HexColor("#f2f5f8"),
                            borderColor=colors.HexColor("#d6dfe8"), borderWidth=.4,
                            borderPadding=5, spaceBefore=3, spaceAfter=6))
    story = []
    lines = (DOCS / "Report.md").read_text(encoding="utf-8").splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith(FENCE):
            preceding_label = lines[i-1].strip() if i > 0 else ""
            i += 1
            block = []
            while i < len(lines) and not lines[i].startswith(FENCE):
                block.append(lines[i]); i += 1
            i += 1
            code_flow = Preformatted("\n".join(block), base["CodeX"], maxLineLength=96)
            if preceding_label.startswith("Current vertex shader") or preceding_label.startswith("Current fragment shader"):
                heading_flow = story.pop()
                story.append(KeepTogether([heading_flow, code_flow]))
            else:
                story.append(KeepTogether([code_flow]))
            continue
        if line.startswith("!["):
            match = re.match(r"!\[[^]]*\]\(([^)]+)\)", line)
            if match:
                graphic = RLImage(str((DOCS / match.group(1)).resolve()))
                graphic._restrictSize(7.4*inch, 5.7*inch)
                graphic.hAlign = "CENTER"
                story.extend([graphic, Spacer(1, 6)])
            i += 1
            continue
        if line.startswith("|"):
            table_lines = []
            while i < len(lines) and lines[i].startswith("|"):
                table_lines.append(lines[i]); i += 1
            rows = []
            for table_line in table_lines:
                cells = [cell.strip() for cell in table_line.strip().strip("|").split("|")]
                if all(re.fullmatch(r":?-{3,}:?", cell.replace(" ", "")) for cell in cells):
                    continue
                rows.append(cells)
            if rows:
                count = max(len(row) for row in rows)
                data = []
                for ri, row in enumerate(rows):
                    row += [""] * (count - len(row))
                    style = base["TableHeadX"] if ri == 0 else base["TableX"]
                    data.append([Paragraph(inline(cell), style) for cell in row])
                usable = 7.4*inch
                if count == 2: widths = [1.55*inch, usable-1.55*inch]
                elif count == 3: widths = [1.25*inch, 2.1*inch, usable-3.35*inch]
                elif count == 4: widths = [1.15*inch, 2.05*inch, 1.35*inch, usable-4.55*inch]
                else: widths = [usable/count]*count
                table = Table(data, colWidths=widths, repeatRows=1, splitByRow=1)
                table.setStyle(TableStyle([
                    ("BACKGROUND",(0,0),(-1,0),colors.HexColor("#24527a")),
                    ("GRID",(0,0),(-1,-1),.25,colors.HexColor("#cbd5df")),
                    ("VALIGN",(0,0),(-1,-1),"TOP"),
                    ("ROWBACKGROUNDS",(0,1),(-1,-1),[colors.white,colors.HexColor("#f5f8fb")]),
                    ("LEFTPADDING",(0,0),(-1,-1),4),("RIGHTPADDING",(0,0),(-1,-1),4),
                    ("TOPPADDING",(0,0),(-1,-1),3),("BOTTOMPADDING",(0,0),(-1,-1),3),
                ]))
                story.extend([table, Spacer(1, 6)])
            continue
        if not line.strip():
            i += 1; continue
        if line.startswith("# "):
            story.append(Paragraph(inline(line[2:]), base["Cover"])); i += 1; continue
        if line.startswith("## "):
            if re.match(r"## (2|4|5)\. ", line):
                story.append(PageBreak())
            story.append(Paragraph(inline(line[3:]), base["H1X"])); i += 1; continue
        if line.startswith("### "):
            story.append(Paragraph(inline(line[4:]), base["H2X"])); i += 1; continue
        if line.startswith("**") and line.endswith("**"):
            story.append(Paragraph(inline(line), base["SubtitleX"])); i += 1; continue
        if line.startswith("- "):
            story.append(Paragraph("- " + inline(line[2:]), base["BodyX"])); i += 1; continue
        number = re.match(r"^(\d+)\.\s+(.*)", line)
        if number:
            story.append(Paragraph(number.group(1) + ". " + inline(number.group(2)), base["BodyX"])); i += 1; continue
        paragraph = [line.strip()]
        i += 1
        while (i < len(lines) and lines[i].strip() and
               not lines[i].startswith(("#", "|", "- ", FENCE, "![")) and
               not re.match(r"^\d+\.\s+", lines[i])):
            paragraph.append(lines[i].strip()); i += 1
        story.append(Paragraph(inline(" ".join(paragraph)), base["BodyX"]))

    def footer(canvas, doc):
        canvas.saveState()
        canvas.setFont("Helvetica", 7)
        canvas.setFillColor(colors.HexColor("#687789"))
        canvas.drawString(.62*inch, .38*inch, "Xenon Clone | Project report")
        canvas.drawRightString(7.88*inch, .38*inch, str(doc.page))
        canvas.restoreState()

    pdf = SimpleDocTemplate(str(DOCS / "Report.pdf"), pagesize=letter, rightMargin=.58*inch,
                            leftMargin=.58*inch, topMargin=.55*inch, bottomMargin=.58*inch,
                            title="Xenon Clone - Project Report", author="Francisco")
    pdf.build(story, onFirstPage=footer, onLaterPages=footer)


if __name__ == "__main__":
    render_diagram()
    build_pdf()
    print("Created docs/engine-class-diagram.png and docs/Report.pdf")

