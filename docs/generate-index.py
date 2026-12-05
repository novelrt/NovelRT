from pathlib import Path
import re

DOCS_DIR = Path(__file__).resolve().parent
REPO_ROOT = DOCS_DIR.parent

FILES = [
    "README.md",
    "Contributing.md",
    "CODE_OF_CONDUCT.md",
    "LICENCE.md",
    "LICENCE-DIST.md",
]

LINK_MAP = {
    "README.md": "index.md",
}

TOC = """
:::{toctree}
:maxdepth: 2
:caption: Contents

Contributing
api/index
CODE_OF_CONDUCT
LICENCE
LICENCE-DIST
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
        (DOCS_DIR / name).write_text(rewriteLinks(text), encoding="utf-8")
    
    readme = (DOCS_DIR / "README.md").read_text(encoding="utf-8")
    (DOCS_DIR / "index.md").write_text(readme.rstrip() + "\n\n" + TOC, encoding="utf-8")

if __name__ == "__main__":
    main()