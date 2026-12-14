"""Append one exchange and rebuild the Markdown topic graph, using Python 3."""
import re
import sys
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo
from urllib.parse import quote

ROOT = Path(__file__).resolve().parents[1] / "wiki"
NOTES = ROOT / "Розмови"
INDEX = "Контекст гри"
START, END = "<!-- journal:start -->", "<!-- journal:end -->"


def update(path, content):
    original = path.read_text(encoding="utf-8") if path.exists() else ""
    block = f"{START}\n{content}\n{END}"
    if START in original or END in original:
        if original.count(START) != 1 or original.count(END) != 1 or original.index(END) < original.index(START):
            raise ValueError(f"Перевір межі блоку в {path}")
        value = original.split(START)[0] + block + original.split(END)[1]
    else:
        value = original.rstrip() + ("\n\n" if original else "") + block + "\n"
    if value != original:
        path.write_text(value, encoding="utf-8")


def sync():
    notes = {}
    for path in sorted(NOTES.glob("*.md"), reverse=True):
        match = re.search(r"^tags: \[([^\]]+)\]$", path.read_text(encoding="utf-8"), re.M)
        if match:
            notes[path.stem] = {t.strip() for t in match[1].split(",")}
    topics = {}
    links = {name: set() for name in notes}
    for name, tags in notes.items():
        for tag in tags:
            topics.setdefault(tag, []).append(name)
    # Connect consecutive exchanges on each topic in both directions.
    for names in topics.values():
        for newer, older in zip(names, names[1:]):
            links[newer].add(older)
            links[older].add(newer)
    github = ["# Журнал розмов", "", "Час запису за Києвом · [Про гру](../README.md)", ""]
    for name, related in links.items():
        github.append(f"- [{name}]({quote('Розмови/' + name + '.md')})")
        rows = [f"[[{INDEX}]]", "", "## Пов’язані розмови"]
        rows += [f"- [[{other}]]" for other in sorted(related, reverse=True)]
        update(NOTES / (name + ".md"), "\n".join(rows))
    update(ROOT / "README.md", "\n".join(github))
    rows = [f"# {INDEX}", "", "Час запису за Києвом · найновіші записи зверху", "", "## Розмови"]
    rows += [f"- [[{name}]]" for name in notes]
    rows += ["", "## Теми"]
    for tag in sorted(topics):
        rows += [f"### #{tag}"] + [f"- [[{name}]]" for name in topics[tag]]
    update(ROOT / (INDEX + ".md"), "\n".join(rows))


def add(title, *tags):
    if not re.fullmatch(r"[\w ’'ʼ–—-]{1,90}", title) or not title.strip():
        raise SystemExit("Вкажи коротку тему без спеціальних символів")
    tags = sorted(set(tags))
    if not 2 <= len(tags) <= 5 or any(not re.fullmatch(r"[\w-]+", t) for t in tags):
        raise SystemExit("Вкажи 2–5 тегів без #")
    body = sys.stdin.read().strip()
    if not body.startswith("## Запит\n") or "\n## Відповідь\n" not in body or START in body or END in body:
        raise SystemExit("Потрібні розділи ## Запит і ## Відповідь")
    now = datetime.now(ZoneInfo("Europe/Kyiv"))
    prefix = now.strftime("%Y-%m-%d %H-%M-%S")
    for number in range(1, 1000):
        stem = f"{prefix}-{number:03}"
        if not any(NOTES.glob(stem + " *.md")):
            break
    else:
        raise SystemExit("Забагато записів одночасно")
    path = NOTES / f"{stem} {title}.md"
    with path.open("x", encoding="utf-8") as file:
        file.write(f"---\ncreated: {now.isoformat(timespec='seconds')}\ntags: [{', '.join(tags)}]\n---\n\n# {title}\n\n{body}\n")
    print(path.relative_to(ROOT.parent))


if __name__ == "__main__":
    NOTES.mkdir(parents=True, exist_ok=True)
    if sys.argv[1:] != ["--sync"]:
        if len(sys.argv) < 4:
            raise SystemExit('journal.py "Тема" тег1 тег2 < обмін.md  |  journal.py --sync')
        add(*sys.argv[1:])
    sync()
