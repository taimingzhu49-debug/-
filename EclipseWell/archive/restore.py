"""Restore local copies of the Eclipse Well release assets. No network access."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import zipfile, hashlib, json, shutil

here = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description="核验并解压长夜复明历史版本。需要 Python 3.11 或更高版本。")
parser.add_argument("assets", type=Path, help="存放 11 个 ZIP 的目录")
parser.add_argument("output", type=Path, nargs="?", help="要新建的恢复目录。省略时只进行校验。")
args = parser.parse_args()
checks = json.loads((here/"packages.json").read_text("utf-8"))
index = json.loads((here/"files.json").read_text("utf-8"))

def digest(stream):
    return hashlib.file_digest(stream, "sha256").hexdigest()

with ExitStack() as stack:
    archives = {}
    for name, (expected, size) in checks.items():
        package = args.assets/name
        with package.open("rb") as f:
            if package.stat().st_size != size or digest(f) != expected:
                raise ValueError("校验失败 "+name)
        archives[name] = stack.enter_context(zipfile.ZipFile(package))
    if args.output:
        args.output.mkdir(parents=True, exist_ok=False)
    seen = set()
    for rel, (expected, size, name, member) in index.items():
        if args.output:
            target = (args.output/rel).resolve()
            if not target.is_relative_to(args.output.resolve()):
                raise ValueError(rel)
            target.parent.mkdir(parents=True, exist_ok=True)
        elif (expected, name, member) in seen:
            continue
        with (archives[name].open(member) if member else (args.assets/name).open("rb")) as src:
            if args.output:
                with target.open("xb") as out:
                    shutil.copyfileobj(src, out)
                with target.open("rb") as out:
                    actual = digest(out)
            else:
                actual = digest(src)
        if actual != expected:
            raise ValueError("文件核验失败 "+rel)
        seen.add((expected, name, member))
print("校验完成，共", len(index), "个文件路径。")
