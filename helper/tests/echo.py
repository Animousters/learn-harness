"""The Python side of round_trip_test.cpp.

Each line in names a record and gives its JSON. It is read into a record,
changed if asked, and written back out.
"""

import json
import sys
from dataclasses import replace
from typing import Any

from helper import records
from helper.convert import BadRecord, from_json, to_json


def answer(line: bytes) -> dict[str, str]:
    request = json.loads(line)
    kind: Any = getattr(records, request["record"])
    try:
        record = from_json(kind, request["json"])
        return {"json": to_json(replace(record, **request["change"]))}
    except BadRecord as error:
        return {"refused": str(error)}


for line in sys.stdin.buffer:
    sys.stdout.buffer.write(json.dumps(answer(line)).encode() + b"\n")
    sys.stdout.buffer.flush()
