from __future__ import annotations

import argparse
import re
import shutil
import xml.etree.ElementTree as ElementTree
from os.path import relpath
from pathlib import Path

ROOT_NAMESPACE = "NovelRT"

def loadXml(path: Path) -> ElementTree.Element:
    return ElementTree.parse(path).getroot()

def slug(text: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", text.lower()).strip("-") or "index"

def loadCompounds(xmlDirectory: Path) -> dict[str, tuple[str, str]]:
    index = xmlDirectory / "index.xml"
    if not index.is_file():
        index = xmlDirectory / "doxygenindex.xml"

    return {
        node.get("refid"): (node.get("kind", ""), node.findtext("name", default=""))
        for node in loadXml(index).findall("compound")
    }

def loadNamespaces(xmlDirectory: Path, compounds):
    namespaces = {}

    for refid, (kind, name) in compounds.items():
        if kind != "namespace":
            continue
        if name != ROOT_NAMESPACE and not name.startswith(ROOT_NAMESPACE + "::"):
            continue

        compound = loadXml(xmlDirectory / f"{refid}.xml").find("compounddef")
        children = [
            node.text for node in compound.findall("innernamespace")
        ]
        classes = []
        enums = []

        for node in compound.findall("innerclass"):
            className = node.text
            classKind = compounds.get(node.get("refid"), ("class", className))[0]
            if node.get("prot", "public") == "public":
                classes.append((className, classKind))

        for member in compound.findall("./sectiondef/memberdef"):
            if member.get("kind") != "enum":
                continue
            if member.get("prot", "public") != "public":
                continue
            enumName = member.findtext("qualifiedname") or f"{name}::{member.findtext('name')}"
            enums.append(enumName)

        namespaces[name] = {
            "refid": refid,
            "children": children,
            "classes": classes,
            "enums": enums
        }

    for info in namespaces.values():
        info["children"] = [c for c in info["children"] if c in namespaces]

    return namespaces

def getNamespaceParts(name: str) -> list[str]:
    return [slug(part) for part in name.split("::")[1:]]

def getNamespaceDocument(name: str) -> Path:
    parts = getNamespaceParts(name)
    return Path(*parts, "index") if parts else Path("index")

def getClassDocument(namespace: str, className: str) -> Path:
    short = className[len(namespace) + 2:] if className.startswith(namespace + "::") else className
    return Path(*getNamespaceParts(namespace), slug(short))

def getRelativeLink(from_doc: Path, to_doc: Path) -> str:
    return Path(relpath(to_doc, from_doc.parent)).as_posix()

def writeFile(outDirectory: Path, doc: Path, text: str) -> None:
    path = outDirectory / f"{doc.as_posix()}.md"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")

def addTableOfContents(out: str, title: str, current: Path, docs: list[Path]) -> str:
    if not docs:
        return out

    out += f"## {title}\n\n"
    out += ":::{toctree}\n"
    out += ":maxdepth: 1\n\n"

    for doc in docs:
        out += getRelativeLink(current, doc) + "\n"

    out += ":::\n\n"
    return out

def generateNamespace(outDirectory, name, info, getClassDocuments):
    doc = getNamespaceDocument(name)
    title = "API Reference" if name == ROOT_NAMESPACE else name.rsplit("::", 1)[-1]

    out = ""

    if not name == ROOT_NAMESPACE:
        out += f"# {title}\n"
        out += f"`{name}`\n"
        out += f":::{{doxygennamespace}} {name}\n"
        out += ":project: NovelRT\n:desc-only:\n:::\n\n"

    out = addTableOfContents(out, "Namespaces", doc, [
        getNamespaceDocument(child) for child in sorted(info["children"], key=str.lower)
    ])

    for kind, heading in [
        ("class", "Classes"),
        ("struct", "Structs"),
        ("interface", "Interfaces"),
        ("union", "Unions"),
    ]:
        entries = sorted(
            ((className, classKind) for className, classKind in info["classes"] if classKind == kind),
            key=lambda item: item[0].lower(),
        )
        out = addTableOfContents(out, heading, doc, [
            getClassDocuments[(name, className)] for className, _ in entries
        ])

    if info["enums"]:
        out += "## Enums\n\n"
        for enum in sorted(info["enums"], key=str.lower):
            out += f":::{{doxygenenum}} {enum}\n"
            out += ":project: NovelRT\n:::\n\n"

    writeFile(outDirectory, doc, out)

def generateClass(outDirectory, namespace, className, kind, doc):
    directive = {
        "class": "doxygenclass",
        "struct": "doxygenstruct",
        "interface": "doxygeninterface",
        "union": "doxygenunion",
    }[kind]
    title = className[len(namespace) + 2:] if className.startswith(namespace + "::") else className

    text = f"""# {title}\n\n"""
    text += f"`{className}`\n\n"
    text += f"**Namespace:** `{namespace}`\n\n"
    text += f":::{{{directive}}} {className}\n"
    text += ":project: NovelRT\n:members:\n:protected-members:\n:undoc-members:\n:::\n"

    writeFile(outDirectory, doc, text)

def determineNamespaceFromHeader(filename: str) -> str | None:
    marker = "include/NovelRT/"
    filename = filename.replace("\\", "/")

    if marker not in filename:
        return None

    relative = filename.split(marker, 1)[1]
    directories = relative.split("/")[:-1]

    return "NovelRT" + ("::" + "::".join(directories) if directories else "")

def regroupTemplateSpecializations(xmlDirectory, compounds, namespaces):
    refidByName = {
        name: refid for refid, (_kind, name) in compounds.items()
    }

    moves = []
    for source, info in namespaces.items():
        kept = []
        for className, classKind in info["classes"]:
            target = source
            if "<" in className:
                refid = refidByName.get(className)
                if refid:
                    compound = loadXml(xmlDirectory / f"{refid}.xml").find("compounddef")
                    location = compound.find("location")
                    filename = location.get("file", "") if location is not None else ""
                    possibleNamespace = determineNamespaceFromHeader(filename)
                    if (
                        possibleNamespace
                        and possibleNamespace in namespaces
                        and possibleNamespace.startswith(source + "::")
                    ):
                        target = possibleNamespace
            if target == source:
                kept.append((className, classKind))
            else:
                moves.append((target, className, classKind))
        info["classes"] = kept

    for target, className, classKind in moves:
        namespaces[target]["classes"].append((className, classKind))

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--xml", type=Path, default=Path("build/docs/doxygen/xml"))
    parser.add_argument("--out", type=Path, default=Path("docs/api"))
    args = parser.parse_args()

    compounds = loadCompounds(args.xml)
    namespaces = loadNamespaces(args.xml, compounds)
    regroupTemplateSpecializations(args.xml, compounds, namespaces)

    if ROOT_NAMESPACE not in namespaces:
        raise SystemExit(f"Root namespace {ROOT_NAMESPACE} not found! Exiting...")

    if args.out.exists():
        for child in args.out.iterdir():
            if child.name == ".gitkeep":
                continue
            if child.is_dir():
                shutil.rmtree(child)
            else:
                child.unlink()
    else:
        args.out.mkdir(parents=True, exist_ok=True)

    used = {getNamespaceDocument(name).as_posix() for name in namespaces}
    getClassDocuments = {}

    for namespace, info in namespaces.items():
        for className, _kind in info["classes"]:
            doc = getClassDocument(namespace, className)
            candidate = doc
            suffix = 2
            while candidate.as_posix() in used:
                candidate = doc.with_name(f"{doc.name}-{suffix}")
                suffix += 1
            used.add(candidate.as_posix())
            getClassDocuments[(namespace, className)] = candidate

    for name, info in namespaces.items():
        generateNamespace(args.out, name, info, getClassDocuments)

    for namespace, info in namespaces.items():
        for className, kind in info["classes"]:
            generateClass(
                args.out,
                namespace,
                className,
                kind,
                getClassDocuments[(namespace, className)],
            )

if __name__ == "__main__":
    main()