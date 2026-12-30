"""JSON to records and back.

The generated dataclasses don't check what is put into them, so this does. It
checks fields and types. Limits, such as a percentage of at most 100, are
checked by the C++ side.
"""

import dataclasses
import json
from enum import Enum
from typing import Any, cast, get_args, get_origin, get_type_hints

JSON_NAMES = {str: "text", int: "a whole number", bool: "true or false"}


class BadRecord(ValueError):
    """The message says which field is wrong, and why."""


def from_json[Record](kind: type[Record], text: str | bytes) -> Record:
    """Refuses missing fields, unknown fields and wrong types."""
    try:
        value = json.loads(text, object_pairs_hook=_without_repeats)
    except BadRecord:
        raise
    except (ValueError, RecursionError) as error:
        raise BadRecord(f"not JSON: {error}") from error
    return _read(kind, value, kind.__name__)


def to_json(record: Any) -> str:
    """One line. Refuses a record that from_json would refuse."""
    text = json.dumps(dataclasses.asdict(record), ensure_ascii=False, separators=(",", ":"))
    try:
        text.encode()
    except UnicodeEncodeError as error:
        raise BadRecord(f"not valid text: {error}") from error
    kind = cast(Any, type(record))
    from_json(kind, text)
    return text


def _without_repeats(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    found = dict(pairs)
    if len(found) != len(pairs):
        raise BadRecord("a field is given twice")
    return found


def _read(kind: Any, value: Any, where: str) -> Any:
    if dataclasses.is_dataclass(kind):
        return _read_record(kind, value, where)
    if get_origin(kind) is list:
        if not isinstance(value, list):
            raise BadRecord(f"{where}: expected a list")
        (item,) = get_args(kind)
        items = enumerate(cast(list[Any], value))
        return [_read(item, each, f"{where}[{index}]") for index, each in items]
    if isinstance(kind, type) and issubclass(kind, Enum):
        choices = [choice.value for choice in kind]
        if value not in choices:
            raise BadRecord(f"{where}: expected one of {', '.join(choices)}")
        return kind(value)
    if kind not in JSON_NAMES:
        raise TypeError(f"{where}: the converter doesn't know {kind}")
    if type(value) is not kind:  # isinstance would let true pass as 1
        raise BadRecord(f"{where}: expected {JSON_NAMES[kind]}")
    return value


def _read_record(kind: Any, value: Any, where: str) -> Any:
    if not isinstance(value, dict):
        raise BadRecord(f"{where}: expected an object")
    given = cast(dict[str, Any], value)
    fields = get_type_hints(kind)
    if missing := fields.keys() - given.keys():
        raise BadRecord(f"{where}: missing {', '.join(sorted(missing))}")
    if unknown := given.keys() - fields.keys():
        raise BadRecord(f"{where}: unknown {', '.join(sorted(unknown))}")
    return kind(**{name: _read(fields[name], given[name], f"{where}.{name}") for name in fields})
