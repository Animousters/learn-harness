import json
from dataclasses import replace
from typing import Any, cast

import pytest

from helper.convert import BadRecord, from_json, to_json
from helper.records import (
    Answer,
    AnswerGrade,
    Attempt,
    CheckedBy,
    Grade,
    HelperReply,
    HelperRequest,
    Hint,
    Purpose,
    Settings,
    Status,
    Task,
    TopicResult,
)

ATTEMPT = Attempt(
    id="attempt-1",
    problem_id="problem-7",
    purpose=Purpose.practice,
    submitted_at=1_798_600_000,
    seconds_spent=312,
    answers=[Answer(label="x", text=r"\frac{1}{2}"), Answer(label="λ", text='"3"\n')],
    reasoning="",
    hints=[Hint(shown_at=1_798_599_900, text="Look at the pivot.")],
)
GRADE = Grade(
    id="grade-1",
    attempt_id="attempt-1",
    graded_at=1_798_600_005,
    checked_by=CheckedBy.code,
    graders_agreeing=1,
    certainty=100,
    answers=[AnswerGrade(label="x", correct=True)],
    topics=[TopicResult(topic_id="elimination", shown=False)],
)
SETTINGS = Settings(
    solves_to_learn=2,
    solves_to_master=3,
    days_before_mastery=7,
    review_days=[2, 7],
    exam_pass=80,
    model_graders_agreeing=2,
    tokens_per_call=15_000,
    problems_ready=2,
)
REQUEST = HelperRequest(id="request-1", task=Task.ping)
REPLY = HelperReply(request_id="request-1", status=Status.refused, message="Unreadable")


@pytest.mark.parametrize("record", [ATTEMPT, GRADE, SETTINGS, REQUEST, REPLY])
def test_records_survive_a_round_trip(record: Any):
    text = to_json(record)
    assert "\n" not in text
    kind = cast(Any, type(record))
    assert from_json(kind, text) == record


@pytest.mark.parametrize(
    ("change", "error"),
    [
        ({"id": None}, "Attempt.id: expected text"),
        ({"id": 5}, "Attempt.id: expected text"),
        ({"purpose": "homework"}, "Attempt.purpose: expected one of probe"),
        ({"purpose": []}, "Attempt.purpose: expected one of probe"),
        ({"seconds_spent": "312"}, "Attempt.seconds_spent: expected a whole number"),
        ({"seconds_spent": 312.0}, "Attempt.seconds_spent: expected a whole number"),
        ({"seconds_spent": True}, "Attempt.seconds_spent: expected a whole number"),
        ({"answers": {}}, "Attempt.answers: expected a list"),
        ({"answers": ["x"]}, "Attempt.answers[0]: expected an object"),
        ({"answers": [{"label": "x"}]}, "Attempt.answers[0]: missing text"),
        ({"mastered": True}, "Attempt: unknown mastered"),
    ],
)
def test_bad_json_is_refused(change: dict[str, Any], error: str):
    text = json.dumps(json.loads(to_json(ATTEMPT)) | change)
    with pytest.raises(BadRecord) as refusal:
        from_json(Attempt, text)
    assert str(refusal.value).startswith(error)


@pytest.mark.parametrize(
    ("text", "error"),
    [
        ("", "not JSON"),
        ("Traceback (most recent call last):", "not JSON"),
        (to_json(REQUEST)[:-1], "not JSON"),
        (to_json(REQUEST) + "x", "not JSON"),
        (b'{"id":"\xff","task":"ping"}', "not JSON"),
        ("[" * 200_000, "not JSON"),
        ("[]", "HelperRequest: expected an object"),
        ('{"id":"a"}', "HelperRequest: missing task"),
        ('{"id":"a","id":"b","task":"ping"}', "a field is given twice"),
    ],
)
def test_text_that_is_not_a_record_is_refused(text: str | bytes, error: str):
    with pytest.raises(BadRecord) as refusal:
        from_json(HelperRequest, text)
    assert str(refusal.value).startswith(error)


def test_a_bad_record_is_not_written():
    wrong_type: Any = "80"
    with pytest.raises(BadRecord):
        to_json(replace(SETTINGS, exam_pass=wrong_type))
    with pytest.raises(BadRecord):
        to_json(replace(REPLY, message="\ud800"))  # half a character
