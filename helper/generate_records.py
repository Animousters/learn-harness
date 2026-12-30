"""Writes records/__init__.py from the schema that write_schema printed.

With --check, nothing is changed, and it fails if the file isn't what would be
written.
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

RECORDS = Path(__file__).parent / "records" / "__init__.py"
UPDATE = "cmake --build --preset dev --target python_records"
HEADER = f"# Generated from the C++ records in src/types. Don't edit.\n# To update: {UPDATE}"


def clean(schema: str) -> str:
    """Drops the C++ struct that gathers the records, and the C++ namespace."""
    document = json.loads(schema.replace("types__", ""))
    gathering_struct = document.pop("$ref").removeprefix("#/$defs/")
    del document["$defs"][gathering_struct]
    return json.dumps(document)


def generate(schema: str) -> str:
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / "records.schema.json"
        output = Path(folder) / "records.py"
        source.write_text(clean(schema), encoding="utf-8")
        command = [sys.executable, "-m", "datamodel_code_generator"]
        command += ["--input", str(source), "--input-file-type", "jsonschema"]
        command += ["--output", str(output), "--output-model-type", "dataclasses.dataclass"]
        command += ["--target-python-version", "3.12", "--formatters", "ruff-format"]
        command += ["--frozen-dataclasses", "--keyword-only"]
        command += ["--use-standard-collections", "--use-union-operator"]
        command += ["--collapse-root-models", "--skip-root-model", "--disable-future-imports"]
        command += ["--custom-file-header", HEADER]
        subprocess.run(command, check=True)
        return output.read_text(encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("schema", type=Path)
    parser.add_argument("--check", action="store_true")
    options = parser.parse_args()

    wanted = generate(options.schema.read_text(encoding="utf-8"))
    if options.check:
        if not RECORDS.exists() or RECORDS.read_text(encoding="utf-8") != wanted:
            sys.exit(f"{RECORDS} is out of date.\nRun: {UPDATE}")
    else:
        RECORDS.parent.mkdir(exist_ok=True)
        RECORDS.write_text(wanted, encoding="utf-8")


if __name__ == "__main__":
    main()
