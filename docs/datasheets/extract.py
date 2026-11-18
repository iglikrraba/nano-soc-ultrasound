#!/usr/bin/env python3
"""Regenerate the datasheet corpus from the vendor PDFs.

The PDFs are never committed. They live in the shared, gitignored folder
(``--pdf-dir``) and this script turns them into greppable Markdown:

    docs/datasheets/cyclone-v-trm/*.md            one file per TRM chapter
    docs/datasheets/cyclone-v-trm/registers.tsv   register map, sorted by address
    docs/datasheets/de0-nano-soc-manual/*.md      one file per manual chapter

Every chapter file carries a provenance header (source PDF, PDF page range,
printed page range, revision) and one ``<!-- p.N-M (pdf X) -->`` marker per
page, so a claim can be cited as ``chapter file + printed page``. Citations use
printed page numbers, which is what the vendor document itself prints.

Usage:
    python3 docs/datasheets/extract.py                # both documents
    python3 docs/datasheets/extract.py --only trm
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
DEFAULT_PDF_DIR = Path("/media/igli/externaldrive/nano-soc-ultrasound/data/pdfs")
CORPUS = REPO / "docs" / "datasheets"

# ---------------------------------------------------------------- documents


@dataclass
class Doc:
    pdf: str                  # file name inside --pdf-dir
    out_dir: str              # directory name inside docs/datasheets
    revision: str             # what to print in the provenance header
    # How the printed page number is derived from the extracted page header.
    #   "n-m"  -> header carries "12-32"; printed page == that token
    #   "footer" -> the footer prints the page ("DE0-Nano-SoC  20  www.terasic.com")
    printed: str
    # True when chapter 1 is a revision log that belongs in the front-matter
    # file; the remaining files are then numbered by TRM chapter minus one.
    fold_chapter_one: bool = False
    # Chapters whose register address maps go into registers.tsv.
    register_chapters: tuple[int, ...] = ()


TRM = Doc(
    pdf="cv_5v4.pdf",
    out_dir="cyclone-v-trm",
    revision="5v4 (2020.02.28, Quartus Prime 20.1)",
    printed="n-m",
    fold_chapter_one=True,
    # 4 rstmgr, 6 sysmgr, 9 HPS-FPGA bridges, 10 Cortex-A9/GIC, 12 sdram,
    # 13 on-chip memory, 18 emac. Chapter 3 is included because HPS clocks
    # (sdmmc_clk, emac clocks, SDRAM clock group) are clock-manager registers.
    register_chapters=(3, 4, 6, 9, 10, 12, 13, 18),
)

DE0 = Doc(
    pdf="DE0-Nano-SoC_User_manual.pdf",
    out_dir="de0-nano-soc-manual",
    revision="v1.8, rev.D0 board, 2019-11-07",
    printed="footer",
)

DOCS = {"trm": TRM, "de0": DE0}

TOC_CHAPTER = re.compile(r"^Chapter\s+(\d+)\s+(.+?)\.{3,}\s*(\d+)\s*$")


def extract_text(pdf: Path) -> list[str]:
    """Whole PDF as a list of pages (index 0 == pdf page 1)."""
    out = subprocess.run(
        ["pdftotext", "-layout", str(pdf), "-"],
        check=True, capture_output=True, text=True,
    ).stdout
    pages = out.split("\f")
    if pages and not pages[-1].strip():
        pages.pop()
    return pages


def outline(pdf: Path) -> list[tuple[int, str]]:
    """Top-level bookmarks as (pdf page, title). Empty for Word documents."""
    from pypdf import PdfReader

    reader = PdfReader(str(pdf))
    chapters: list[tuple[int, str]] = []

    def walk(items):
        for item in items:
            if isinstance(item, list):
                continue
            try:
                page = reader.get_destination_page_number(item) + 1
            except Exception:                                  # dangling dest
                continue
            chapters.append((page, item.title.strip()))

    walk(reader.outline)
    return chapters


def toc_chapters(pages: list[str]) -> list[tuple[int, str]]:
    """Fallback for PDFs without bookmarks: parse "Chapter N ... page" lines."""
    chapters: list[tuple[int, str]] = []
    for text in pages[:8]:
        for line in text.splitlines():
            m = TOC_CHAPTER.match(line.strip())
            if m:
                chapters.append((int(m.group(3)), f"{m.group(1)}. {m.group(2).strip()}"))
    return chapters


def slugify(title: str) -> str:
    title = re.sub(r"^Chapter\s+\d+\s*", "", title)          # "Chapter 3 ..."
    title = re.sub(r"^\d+\.\s*", "", title)                 # "12. SDRAM Controller"
    title = title.replace("®", "").replace("™", "")
    title = re.sub(r"^\d+(st|nd|rd|th)\s+", "", title, flags=re.I)
    slug = re.sub(r"[^a-zA-Z0-9]+", "-", title).strip("-").lower()
    return re.sub(r"-{2,}", "-", slug)


def printed_page(doc: Doc, text: str, pdf_page: int,
                 expect: int | None = None) -> str | None:
    """Printed page of one PDF page, read from its own running header.

    Two header layouts occur: right-aligned ("  4-26  permodrst   2020.02.28")
    and left-aligned with the date first ("cv_5v4 / 2020.02.28  permodrst  4-26").
    """
    if doc.printed == "footer":
        tail = [ln for ln in text.splitlines() if ln.strip()][-3:]
        for line in tail:
            m = re.search(r"DE0-Nano-SoC\s+(\d{1,3})\s+www\.terasic\.com", line)
            if m:
                return str(int(m.group(1)))
        return None
    head = [ln for ln in text.splitlines() if ln.strip()][:4]
    for line in head:
        for m in re.finditer(r"(?<![\w.-])(\d{1,2})-(\d{1,3})(?![\w.-])", line):
            chapter = int(m.group(1))
            if not 1 <= chapter <= 30:
                continue
            if expect is not None and chapter != expect:
                continue
            return f"{chapter}-{int(m.group(2))}"
    # Chapter cover pages carry the chapter number but print no page number.
    return None


def heading(doc: Doc, text: str) -> str | None:
    """Register name printed in the page header ("permodrst", "ctrlcfg")."""
    head = [ln for ln in text.splitlines() if ln.strip()][:4]
    for line in head:
        clean = line.replace("cv_5v4", " ")
        clean = re.sub(r"\d{4}-\d{2}-\d{2}", " ", clean)
        clean = re.sub(r"(?<![\w.-])\d{1,2}-\d{1,3}(?![\w.-])", " ", clean)
        clean = re.sub(r"\b(Subscribe|Send Feedback|Altera Corporation)\b", " ", clean)
        clean = " ".join(clean.split())
        if clean:
            return clean
    return None


def body(doc: Doc, pages: list[str], start: int, end: int,
         expect: int | None = None) -> tuple[str, str, str]:
    """Chapter body with page markers, plus first/last printed page seen."""
    chunks: list[str] = []
    first = last = "?"
    for pdf_page in range(start, end + 1):
        text = pages[pdf_page - 1]
        pp = printed_page(doc, text, pdf_page, expect)
        if pp:
            first = pp if first == "?" else first
            last = pp
        marker = (f"<!-- p.{pp} (pdf {pdf_page}) -->" if pp
                  else f"<!-- no printed page (pdf {pdf_page}) -->")
        chunks.append(marker)
        chunks.append(text.rstrip("\n"))
    return "\n".join(chunks).rstrip() + "\n", first, last


def write_chapters(doc: Doc, pdf: Path, pages: list[str]) -> dict[int, Path]:
    out_dir = CORPUS / doc.out_dir
    out_dir.mkdir(parents=True, exist_ok=True)
    for stale in out_dir.glob("*.md"):
        stale.unlink()

    chapters = outline(pdf) or toc_chapters(pages)
    if not chapters:
        sys.exit(f"{pdf.name}: no bookmark outline and no chapter list in TOC")
    chapters.sort()
    written: dict[int, Path] = {}

    for idx, (start, title) in enumerate(chapters):
        end = chapters[idx + 1][0] - 1 if idx + 1 < len(chapters) else len(pages)
        m = re.match(r"(?:Chapter\s+)?(\d+)", title)
        if m:
            number = int(m.group(1))
        else:
            # appendices: "A. Booting and Configuration" -> 31
            a = re.match(r"([A-Z])\.\s", title)
            if not a or title.strip() == "Contents":
                print(f"  skipping outline entry without a number: {title!r}")
                continue
            number = 30 + ord(a.group(1)) - ord("A") + 1
        # "1. Revision History" is folded into the front matter file.
        text, first, last = body(doc, pages, start, end, number)
        if doc.printed == "n-m" and number and first != f"{number}-1":
            # A chapter cover prints no page number; it is always page N-1.
            first = f"{number}-1" if printed_page(doc, pages[start - 1], start) is None else first
        header = (
            f"<!-- source: {doc.pdf} | pdf pages {start}-{end} | "
            f"printed pages {first} to {last} | revision {doc.revision} -->\n"
            f"<!-- cite as: chapter file + printed page, never the PDF page -->\n\n"
            f"# {title}\n\n"
        )
        if doc.fold_chapter_one and number == 1:
            path = out_dir / "00-front-matter.md"
            text = body(doc, pages, 1, end, 1)[0]
            header = (
                f"<!-- source: {doc.pdf} | pdf pages 1-{end} | "
                f"printed pages 1-1 to {last} | revision {doc.revision} -->\n"
                f"<!-- front matter: cover + table of contents + chapter 1 revision log -->\n"
                f"<!-- cite as: chapter file + printed page, never the PDF page -->\n\n"
                f"# Front matter, contents and revision history\n\n"
            )
            path.write_text(header + text, encoding="utf-8")
            continue
        index = number - 1 if doc.fold_chapter_one else number
        path = out_dir / f"{index:02d}-{slugify(title)}.md"
        path.write_text(header + text, encoding="utf-8")
        written[number] = path

    print(f"{doc.out_dir}: {len(written) + 1} chapter files from {pdf.name}")
    return written


# ---------------------------------------------------------------- registers

# "               Base Address: 0xFFD05000"
BASE = re.compile(r"Base Address:\s*(0x[0-9A-Fa-f]{8})")
# "        Module Instance                  Base Address          Register Address"
# "  rstmgr                        0xFFD05000                    0xFFD0501C"
INSTANCE = re.compile(
    r"^\s*(\w+)\s+(0x[0-9A-Fa-f]{8})\s+(0x[0-9A-Fa-f]{8})\s*$", re.M)
TWOC_ROW = re.compile(r"^\s*([A-Za-z]\w{2,})\s+(?:.*?)\s+(0x[0-9A-Fa-f]{8})\s*$", re.M)
# "ctrl on page 3-26" / "MAC_Configuration on     0x0" / "dramaddrw on page 12-"
NAME_ON = re.compile(r"^\s{0,24}([A-Za-z_][A-Za-z0-9_]*)\s+on\b(.*)$")
# the offset/width/access columns of a row
COLS = re.compile(r"(0x[0-9A-Fa-f]{1,8})\s+(\d{1,2})\s+(RW|RO|WO|R/W|W1C)\b")
COLS_TAIL = re.compile(r"^\s*(?:\d{1,3}\s+)?(0x[0-9A-Fa-f]{1,8})\s+(\d{1,2})\s+"
                       r"(RW|RO|WO|R/W|W1C)\b")
# "EMAC0        Ethernet MAC 0        0xFF700000        8 KB"
ADDR_ROW = re.compile(
    r"^\s{0,14}([A-Z0-9_]{3,})\s+(.+?)\s+(0x[0-9A-Fa-f]{8})\s+"
    r"(\d+\s*(?:KB|MB|GB))\s*$")
# "GIC          This address space is    0xFFFEC100             0xFFFEC1FF"
RANGE_ROW = re.compile(
    r"^\s{0,20}(\S[^0-9]{0,60}?)\s{2,}(.*?)\s{2,}"
    r"(0x[0-9A-Fa-f]{8})\s{2,}(0x[0-9A-Fa-f]{8})\s*$")


def chapter_pages(pages: list[str], chapters: dict[int, Path],
                  numbers: tuple[int, ...]) -> dict[int, list[tuple[int, str]]]:
    """{chapter number: [(pdf page, text)]} for the chapters we care about."""
    chapter_of_page: dict[int, int] = {}
    for number, path in chapters.items():
        head = path.read_text(encoding="utf-8").splitlines()[0]
        m = re.search(r"pdf pages (\d+)-(\d+)", head)
        if m:
            for p in range(int(m.group(1)), int(m.group(2)) + 1):
                chapter_of_page[p] = number
    out: dict[int, list[tuple[int, str]]] = {}
    for number in numbers:
        if number in chapters:
            out[number] = [(i + 1, t) for i, t in enumerate(pages)
                           if chapter_of_page.get(i + 1) == number]
    return out


def parse_registers(doc: Doc, pages: list[str], chapters: dict[int, Path]) -> int:
    """Extract the "<register> on page N-M <offset> ..." address-map tables."""
    rows: list[tuple[int, str, str, str, str]] = []
    seen: set[tuple[int, str]] = set()
    unresolved = 0

    for number, cpages in chapter_pages(
            pages, chapters, doc.register_chapters).items():

        # Pass 1: modules and their base addresses in this chapter. Two
        # spellings exist: "Base Address: 0xFFD05000" above a summary table,
        # and a "Module Instance | Base Address" table listing several
        # instances of one register file (EMAC0/EMAC1).
        per_register: dict[int, str] = {}                 # base -> instance
        for _pdf_page, text in cpages:
            for m in INSTANCE.finditer(text):
                per_register.setdefault(int(m.group(2), 16), m.group(1))
        chapter_bases = sorted(set(per_register.items()))
        fallback = chapter_bases[0] if len(chapter_bases) == 1 else None

        # Pass 2: walk the summary tables, tracking the base in force.
        bases: list[tuple[str | None, int]] = []
        for pdf_page, text in cpages:
            lines = text.splitlines()
            i = 0
            while i < len(lines):
                line = lines[i]
                b = BASE.search(line)
                if b:
                    bases = [(None, int(b.group(1), 16))]
                    i += 1
                    continue
                if re.search(r"Module Instance\s+Base Address", line):
                    found, j = [], i + 1
                    while j < len(lines):
                        t = TWOC_ROW.match(lines[j])
                        if not t:
                            break
                        found.append((t.group(1), int(t.group(2), 16)))
                        j += 1
                    if found:
                        bases = found
                        i = j
                        continue

                parsed = parse_row(lines, i)
                if not parsed:
                    i += 1
                    continue
                short, ppage, offset = parsed
                active = bases or ([fallback] if fallback else [])
                if not active:
                    unresolved += 1
                for inst, base in active:
                    inst = inst or per_register.get(base)
                    addr = base + offset
                    name = f"{inst}.{short}" if inst else short
                    if (addr, name) not in seen:
                        seen.add((addr, name))
                        rows.append((addr, name, chapters[number].name,
                                     ppage, str(pdf_page)))
                i += 1

        # Pass 3: registers that only appear as a "Module Instance | Base
        # Address | Register Address" block, headed by the register name.
        for pdf_page, text in cpages:
            title = heading(doc, text)
            if not title or " " in title:
                continue
            for m in INSTANCE.finditer(text):
                inst, addr = m.group(1), int(m.group(3), 16)
                name = f"{inst}.{title}"
                if (addr, name) in seen:
                    continue
                pp = printed_page(doc, text, pdf_page, number)
                if pp is None:
                    continue
                seen.add((addr, name))
                rows.append((addr, name, chapters[number].name, pp, str(pdf_page)))

    if unresolved:
        print(f"  warning: {unresolved} address-map rows had no base address")

    rows.sort(key=lambda r: (r[0], r[1]))
    out = CORPUS / doc.out_dir / "registers.tsv"
    with out.open("w", encoding="utf-8") as fh:
        fh.write("# name\taddress\tchapter\tprinted-page\tpdf-page\n")
        fh.write("# generated by docs/datasheets/extract.py - do not hand-edit\n")
        for addr, name, chapter, pp, pdf_page in rows:
            fh.write(f"{name}\t0x{addr:08X}\t{chapter}\t{pp}\t{pdf_page}\n")
    print(f"{out.relative_to(REPO)}: {len(rows)} rows")
    return len(rows)


def parse_row(lines: list[str], i: int) -> tuple[str, str, int] | None:
    """One address-map row: name, printed page ("12-45"), byte offset.

    Three layouts occur in cv_5v4, and they wrap differently:

      ctrlcfg on page 12-        0x5000  32  RW  0x0  Controller Configuration
      45
      dramaddrw on page 12-
      53                         0x502C  32  RW  0x0  DRAM Address Widths
      MAC_Configuration on       0x0     32  RW  0x0  Register 0 (MAC Conf...
      page 18-137
    """
    m = NAME_ON.match(lines[i])
    if not m:
        return None
    name, rest = m.group(1), m.group(2)
    nxt = lines[i + 1] if i + 1 < len(lines) else ""

    page: str | None = None
    pm = re.search(r"(\d{1,2})-(\d{1,3})", rest)
    if pm:
        page = f"{int(pm.group(1))}-{int(pm.group(2))}"

    cols = COLS.search(rest)
    if cols is not None and page is None:
        # "ctrlcfg on page 12-   0x5000  32  RW  0x0  ..." + "45" on the next line
        open_ch = re.search(r"(\d{1,2})-\s*$", rest[: COLS.search(rest).start()][-24:])
        if open_ch:
            tail = re.match(r"^\s*(\d{1,3})\b", nxt)
            if tail and int(tail.group(1)) < 1000:
                page = f"{int(open_ch.group(1))}-{int(tail.group(1))}"
    if cols is None:
        # Columns may be on the following line, with the page digits first.
        cm = COLS_TAIL.search(nxt)
        if cm is None:
            return None
        offset = int(cm.group(1), 16)
        if page is None:
            tail = re.match(r"^\s*(\d{1,3})\b", nxt)
            if tail and pm is None:
                chapter_no = re.search(r"on page (\d{1,2})-\s*$", rest)
                if chapter_no:
                    page = f"{int(chapter_no.group(1))}-{int(tail.group(1))}"
    else:
        offset = int(cols.group(1), 16)

    if page is None:
        pm = re.search(r"(\d{1,2})-(\d{1,3})", nxt)
        if pm:
            page = f"{int(pm.group(1))}-{int(pm.group(2))}"
    if page is None:
        return None
    if offset > 0x10000000:
        return None
    return name, page, offset


def parse_address_map(doc: Doc, pages: list[str],
                      chapters: dict[int, Path]) -> int:
    """Address ranges that registers.tsv cannot hold: peripheral and MPU windows.

    Two layouts, both in the "Address Map" sections:

      EMAC0        Ethernet MAC 0        0xFF700000        8 KB            (ch 2)
      GIC          ...allocated for...   0xFFFEC100    0xFFFEC1FF         (ch 10)
      OCRAM                              0xFFFF0000    0xFFFFFFFF         (ch 13)
    """
    rows: list[tuple[int, str, str, str, str, str]] = []
    seen: set[tuple[str, int]] = set()
    for number, cpages in chapter_pages(pages, chapters, (2, 10, 13)).items():
        for pdf_page, text in cpages:
            lines = text.splitlines()
            for i, line in enumerate(lines):
                paged = printed_page(doc, text, pdf_page, number) or "?"
                m = ADDR_ROW.match(line)
                if m:
                    name, desc = m.group(1), m.group(2).strip()
                    begin = int(m.group(3), 16)
                    size = parse_size(m.group(4))
                    end = begin + size - 1
                    for nxt in lines[i + 1:i + 4]:
                        col = m.start(2)
                        if len(nxt) <= col or nxt[:col].strip():
                            break
                        desc += " " + nxt.strip()
                else:
                    r = RANGE_ROW.match(line)
                    if not r:
                        continue
                    name, desc = r.group(1).strip(), r.group(2).strip()
                    begin, end = int(r.group(3), 16), int(r.group(4), 16)
                    # a hyphenated cell wraps: "Interrupt Distrib\u2010" + "utor"
                    while name.endswith(("-", "\u2010", "\u2011")):
                        tail = re.match(r"^\s*(\S+)", lines[i + 1]) if i + 1 < len(lines) else None
                        if not tail:
                            break
                        i += 1
                        name = name[:-1] + tail.group(1)
                        lines[i] = " " * len(lines[i])
                    if end < begin:                      # TRM typo, skip the row
                        continue
                    if name.lower() == "reserved":
                        continue
                if (name, begin) in seen:
                    continue
                seen.add((name, begin))
                rows.append((begin, name, f"0x{end:08X}", chapters[number].name,
                             paged, desc, str(pdf_page)))
    rows.sort(key=lambda r: (r[0], r[1]))
    out = CORPUS / doc.out_dir / "address-map.tsv"
    with out.open("w", encoding="utf-8") as fh:
        fh.write("# module\tstart\tend\tchapter\tprinted-page\tdescription/pdf-page\n")
        fh.write("# generated by docs/datasheets/extract.py - do not hand-edit\n")
        for begin, name, end, chapter, pp, desc, pdf_page in rows:
            fh.write(f"{name}\t0x{begin:08X}\t{end}\t{chapter}\t{pp}\t{desc} (pdf {pdf_page})\n")
    print(f"{out.relative_to(REPO)}: {len(rows)} rows")
    return len(rows)


def parse_size(text: str) -> int:
    value, unit = text.split()
    scale = {"KB": 1024, "MB": 1024 ** 2, "GB": 1024 ** 3}[unit]
    return int(value) * scale


# ---------------------------------------------------------------- main


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--pdf-dir", type=Path, default=DEFAULT_PDF_DIR)
    ap.add_argument("--only", choices=sorted(DOCS), action="append")
    args = ap.parse_args()

    for key, doc in DOCS.items():
        if args.only and key not in args.only:
            continue
        pdf = args.pdf_dir / doc.pdf
        if not pdf.exists():
            sys.exit(f"missing PDF: {pdf}")
        pages = extract_text(pdf)
        chapters = write_chapters(doc, pdf, pages)
        if doc.register_chapters:
            parse_registers(doc, pages, chapters)
            parse_address_map(doc, pages, chapters)


if __name__ == "__main__":
    main()
