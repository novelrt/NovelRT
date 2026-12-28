from pathlib import Path
import re

DOCS_DIR = Path(__file__).resolve().parent
REPO_ROOT = DOCS_DIR.parent

FILES = [
    "LICENCE.md",
    "LICENCE-DIST.md",
]

LINK_MAP = {
    "README.md": "index.md",
    "LICENCE.md": "Licence.md",
    "LICENCE-DIST.md": "Licence-dist.md"
}

TOC = """
:::{toctree}
:hidden:
:maxdepth: 1
:caption: Getting Started

Beginner's Guide <BeginnerGuide>
Building NovelRT <Build>
Contributing Guide <Contributing>
NovelRT's Licence <Licence>
Third-Party Licences <Licence-dist>
:::

:::{toctree}
:hidden:
:maxdepth: 1
:caption: API Reference

api/index
:::

"""

def rewriteLinks(text: str) -> str:
    def replace(match: re.Match[str]) -> str:
        target = match.group(1)
        split = target.split("#", 1)
        path = split[0]
        anchor = f"#{split[1]}" if len(split) == 2 else ""
        if (
            path.endswith(".md")
            and not re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", path)
            and not path.startswith("/")
        ):
            path = LINK_MAP.get(path, path)

        return f"]({path}{anchor})"

    return re.sub(r"\]\(([^)]+)\)", replace, text)


def main() -> None:
    for name in FILES:
        source = REPO_ROOT / name
        text = source.read_text(encoding="utf-8")
        filePath = Path(source)
        newName = f"{filePath.stem.capitalize()}{filePath.suffix.lower()}"
        (DOCS_DIR / newName).write_text(rewriteLinks(text), encoding="utf-8")
    
    readme = (REPO_ROOT / "README.md").read_text(encoding="utf-8")
    readme = rewriteLinks(readme)
    (DOCS_DIR / "index.md").write_text(readme.rstrip() + "\n\n" + TOC, encoding="utf-8")

if __name__ == "__main__":
    main()