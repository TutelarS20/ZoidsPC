#!/usr/bin/env python3
"""Bake every discovered paint atlas set into the derived paint cache."""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import importlib.util
from pathlib import Path
import re
import subprocess
import sys


def load_baker():
    path = Path(__file__).with_name("paint_bake.py")
    spec = importlib.util.spec_from_file_location("paint_bake", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def discover(baker, roots):
    models = set()
    for root in roots:
        directory = Path(root) / "zoid" / "all_tex"
        if not directory.is_dir():
            continue
        for path in directory.iterdir():
            match = re.fullmatch(r"([ab]\d{2})_[a-z]\.tpl", path.name, re.IGNORECASE)
            if match:
                models.add(match.group(1).lower())
    return {model: baker.variants(model, roots) for model in sorted(models)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", nargs="+", help="data roots, highest precedence first")
    parser.add_argument("--build-dir", type=Path, default=Path("build-rel"))
    parser.add_argument("--reference", default="B")
    parser.add_argument("--only", help="comma-separated model IDs, e.g. a01,b02")
    parser.add_argument("--skip-existing", action="store_true")
    parser.add_argument("--jobs", type=int, default=1)
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be at least 1")

    baker = load_baker()
    found = discover(baker, args.data)
    if args.only:
        selected = {item.strip().lower() for item in args.only.split(",") if item.strip()}
        invalid = selected - found.keys()
        if invalid:
            print("Requested model IDs with no discovered atlases: " + ", ".join(sorted(invalid)))
        found = {model: variants for model, variants in found.items() if model in selected}

    results = {}

    def run(model, variants):
        letters = list(variants)
        reference = args.reference.upper()
        if reference not in variants:
            reference = letters[0]
        output = args.build_dir / "paint" / model
        if args.skip_existing and (output / "runtime.txt").is_file():
            return model, "SKIP", len(letters), reference, ""
        command = [sys.executable, "-I", str(Path(__file__).with_name("paint_bake.py")),
                   model, *args.data, "--build-dir", str(args.build_dir),
                   "--reference", reference]
        try:
            proc = subprocess.run(command, text=True, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, check=False)
            if proc.returncode:
                return model, "FAIL", len(letters), reference, proc.stdout.strip() or \
                    f"baker exited with status {proc.returncode}"
            return model, "OK", len(letters), reference, ""
        except Exception as exc:
            return model, "FAIL", len(letters), reference, str(exc)

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        futures = {pool.submit(run, model, variants): model
                   for model, variants in found.items()}
        for future in as_completed(futures):
            model = futures[future]
            try:
                results[model] = future.result()
            except Exception as exc:
                variants = found[model]
                reference = args.reference.upper()
                if reference not in variants:
                    reference = next(iter(variants), "-")
                results[model] = (model, "FAIL", len(variants), reference, str(exc))

    lines = []
    for model in sorted(results):
        _, status, count, reference, error = results[model]
        line = f"{model} {status} variants={count} reference={reference}"
        if error:
            line += f" error={error.replace(chr(10), ' | ')}"
        lines.append(line)
    totals = {status: sum(result[1] == status for result in results.values())
              for status in ("OK", "FAIL", "SKIP")}
    lines.append(f"TOTAL models={len(results)} OK={totals['OK']} FAIL={totals['FAIL']} SKIP={totals['SKIP']}")
    report = "\n".join(lines) + "\n"
    print(report, end="")
    report_path = args.build_dir / "paint" / "bake_all_report.txt"
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(report, encoding="utf-8")


if __name__ == "__main__":
    main()
