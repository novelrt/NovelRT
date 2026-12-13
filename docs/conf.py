import os
import re
from datetime import datetime
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent

currentYear = datetime.now().strftime("%Y")
cmakeText = (REPO_ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
versionMatch = re.search(
    r"project\(\s*NovelRT\s+VERSION\s+([0-9]+(?:\.[0-9]+)+)",
    cmakeText,
)
release = versionMatch.group(1) if versionMatch else "0.0.0"
version = release

project = "NovelRT"
copyright = f"{currentYear}, NovelRT"
author = "NovelRT"

extensions = [
    "myst_parser",
    "breathe",
    "sphinx.ext.mathjax",
    "sphinx.ext.intersphinx",
]

source_suffix = {
    ".rst": "restructuredtext",
    ".md": "markdown",
}

root_doc = "index"

templates_path = []
exclude_patterns = ["_build", "Thumbs.db", ".DS_Store"]

myst_enable_extensions = [
    "colon_fence",
    "deflist",
    "tasklist",
    "attrs_inline",
]
myst_heading_anchors = 3

html_theme = "sphinx_rtd_theme"
html_static_path = []

intersphinx_mapping = {
    "python": ("https://docs.python.org/3", None),
}

mathjax3_config = {
    "output": {"displayOverflow": "scroll"},
}

DOXYGEN_XML = REPO_ROOT / "build" / "docs" / "doxygen" / "xml"
breathe_projects = {"NovelRT": str(DOXYGEN_XML)}
breathe_default_project = "NovelRT"

if not (DOXYGEN_XML / "index.xml").is_file():
    raise RuntimeError(f"Doxygen XML not found at {DOXYGEN_XML}. Run the DoxygenXml CMake target before sphinx-build.")

