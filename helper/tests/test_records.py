from dataclasses import FrozenInstanceError
from typing import Any

import pytest

from helper import records


def test_every_record_is_there():
    for name in ("Attempt", "Grade", "Settings", "HelperRequest", "HelperReply"):
        assert hasattr(records, name)


def test_a_record_needs_all_its_fields():
    incomplete: dict[str, Any] = {"request_id": "request-1"}
    with pytest.raises(TypeError):
        records.HelperReply(**incomplete)


def test_a_record_cannot_be_changed():
    answer = records.Answer(label="x", text="3")
    with pytest.raises(FrozenInstanceError):
        answer.text = "4"  # pyright: ignore[reportAttributeAccessIssue]
