"""Bereitet die Doku-Webseite (GitHub Pages) vor.

Kopiert die Markdown-Dateien in build/docs-src/de und build/docs-src/en und schreibt die Links um:
- Links auf Seiten derselben Sprache bleiben relativ (MkDocs macht daraus Seitenlinks).
- Links auf Seiten der anderen Sprache werden absolute Links auf die Webseite.
- Links auf alles andere im Repo (Code, Patches, LICENSE ...) zeigen auf GitHub.

Aufruf (vom Repo-Wurzelordner): python -I Tools/docs/prepare_site.py
Danach: mkdocs build -f Tools/docs/mkdocs.de.yml und mkdocs build -f Tools/docs/mkdocs.en.yml
"""
import posixpath
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build" / "docs-src"
SITE_URL = "https://suppercraft5000.github.io/Fallout-Together-Reborn/"
REPO_URL = "https://github.com/SupperCraft5000/Fallout-Together-Reborn/blob/dev/"

# Repo-Pfad -> (Sprache, Dateiname auf der Webseite)
PAGES = {"README.md": ("de", "index.md"), "README.en.md": ("en", "index.md")}
for name in ("AGENTS.md", "CONTRIBUTING.md", "CREDITS.md", "THIRD-PARTY.md"):
    PAGES[name] = ("de", name)
for f in sorted((ROOT / "docs").glob("*.md")):
    PAGES[f"docs/{f.name}"] = ("de", f.name)
for f in sorted((ROOT / "docs" / "en").glob("*.md")):
    PAGES[f"docs/en/{f.name}"] = ("en", f.name)

LINK = re.compile(r"(\]\()([^)\s]+)(\))")


def page_url(lang, name):
    base = SITE_URL + ("en/" if lang == "en" else "")
    return base if name == "index.md" else base + name[:-3] + "/"


def rewrite(source, lang, text):
    def fix(m):
        target = m.group(2)
        if re.match(r"^[a-z]+:", target) or target.startswith("#"):
            return m.group(0)
        path, _, anchor = target.partition("#")
        anchor = "#" + anchor if anchor else ""
        repo_path = posixpath.normpath(posixpath.join(posixpath.dirname(source), path))
        if repo_path in PAGES:
            target_lang, name = PAGES[repo_path]
            new = name + anchor if target_lang == lang else page_url(target_lang, name) + anchor
        elif repo_path.startswith(".."):
            return m.group(0)
        else:
            new = REPO_URL + repo_path + anchor
        return m.group(1) + new + m.group(3)

    return LINK.sub(fix, text)


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    for source, (lang, name) in PAGES.items():
        text = (ROOT / source).read_text(encoding="utf-8")
        dest = OUT / lang / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(rewrite(source, lang, text), encoding="utf-8", newline="\n")
    write_overrides()
    # Google Search Console verification for the URL prefix property, served at the site root
    for f in (ROOT / "Tools" / "docs").glob("google*.html"):
        shutil.copyfile(f, OUT / "de" / f.name)
    print(f"{len(PAGES)} Seiten nach {OUT}")


def write_overrides():
    """hreflang-Verweise zwischen deutscher und englischer Fassung derselben Seite, für Suchmaschinen."""
    names = {lang: {name for l, name in PAGES.values() if l == lang} for lang in ("de", "en")}
    lines = ['{% extends "base.html" %}', "{% block extrahead %}", "{{ super() }}",
             '<meta name="google-site-verification" content="J_a2rMbtU0HtiO8YUqgDOTFDVjhPGQ-gGzoBiKa2K4Y">']
    first = True
    for name in sorted(names["de"] & names["en"]):
        lines.append(("{% if " if first else "{% elif ") + f'page and page.file and page.file.src_uri == "{name}" %}}')
        first = False
        de, en = page_url("de", name), page_url("en", name)
        lines += [f'<link rel="alternate" hreflang="de" href="{de}">', f'<link rel="alternate" hreflang="en" href="{en}">',
                  f'<link rel="alternate" hreflang="x-default" href="{en}">']
    if not first:
        lines.append("{% endif %}")
    lines.append("{% endblock %}")
    dest = OUT / "overrides" / "main.html"
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


main()
