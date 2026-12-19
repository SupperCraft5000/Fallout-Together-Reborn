"""Führt die Sitemaps der deutschen und englischen Doku zu einer zusammen.

MkDocs baut zwei Seiten (/ und /en/), jede mit eigener sitemap.xml. Suchmaschinen schauen zuerst auf
/sitemap.xml, dort standen bisher nur die deutschen Seiten. Danach stehen dort beide Sprachen.

Aufruf nach beiden mkdocs-Builds (vom Repo-Wurzelordner): python -I Tools/docs/merge_sitemaps.py
"""
import gzip
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SITE = ROOT / "build" / "docs-site"
NS = "http://www.sitemaps.org/schemas/sitemap/0.9"


def main():
    ET.register_namespace("", NS)
    main_tree = ET.parse(SITE / "sitemap.xml")
    urlset = main_tree.getroot()
    known = {loc.text for loc in urlset.iter(f"{{{NS}}}loc")}
    added = 0
    for url in ET.parse(SITE / "en" / "sitemap.xml").getroot().findall(f"{{{NS}}}url"):
        loc = url.find(f"{{{NS}}}loc")
        if loc is not None and loc.text not in known:
            urlset.append(url)
            added += 1
    main_tree.write(SITE / "sitemap.xml", encoding="utf-8", xml_declaration=True)
    with gzip.open(SITE / "sitemap.xml.gz", "wb") as fh:
        fh.write((SITE / "sitemap.xml").read_bytes())
    print(f"{added} englische Seiten in die Sitemap übernommen")


main()
