# Repositories and branches

The project lives on two servers with the same content:

| Remote | Server | Role |
|---|---|---|
| `origin` | Gitea | main work |
| `github` | GitHub | public state, outside contributions |

| Branch | Content |
|---|---|
| `dev` | ongoing development, commits and pull requests go here |
| `main` | tested state, default branch |

New clones need both remotes:
```powershell
git remote add github https://github.com/SupperCraft5000/Fallout-Together-Reborn.git
```

## Working on Gitea
1. Work on `dev` and push to `origin`.
2. `scripts\sync-repos.ps1` brings `dev` to GitHub.
3. After a passed test, bring `dev` into `main` by fast-forward and sync again:
```powershell
git switch main
git merge --ff-only dev
git push origin main
git switch dev
scripts\sync-repos.ps1
```

## Contributions on GitHub
1. Pull requests go to `dev` and are merged there.
2. `scripts\sync-repos.ps1` brings the result to Gitea.
3. Update locally with `git pull --ff-only origin dev`.

## When both sides have new commits
The script then transfers nothing for that branch. Solution, with `dev` as the example:
```powershell
git fetch --no-tags github
git switch dev
git pull --ff-only origin dev
git merge github/dev
git push origin dev
scripts\sync-repos.ps1
```
Never sync with `--force`.

Do not push upstream tags. They belong to Tilted Online and would otherwise look like our own versions.

## Documentation website (GitHub Pages)
https://suppercraft5000.github.io/Fallout-Together-Reborn/en/ (English) and `/` (German). The action `.github/workflows/docs.yml` builds it on every push to GitHub `dev` that changes documentation files, and it only runs on GitHub.
`Tools/docs/prepare_site.py` copies the READMEs, the root files and `docs/` to `build/docs-src/de` and `en` and rewrites the links; `Tools/docs/mkdocs.de.yml` and `mkdocs.en.yml` (MkDocs Material) define menu and look. Add new pages to their `nav`. For search engines `prepare_site.py` also writes `hreflang` links between the German and English version (`build/docs-src/overrides/main.html`), and after both builds `Tools/docs/merge_sitemaps.py` adds the English pages to the root `sitemap.xml`. Submit that sitemap in Google Search Console.
Needed once: in the GitHub settings under Settings → Pages, choose "GitHub Actions" as the source.
