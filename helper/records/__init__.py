# Generated from the C++ records in src/types. Don't edit.
# To update: cmake --build --preset dev --target python_records

from dataclasses import dataclass
from enum import StrEnum


@dataclass(frozen=True, kw_only=True)
class Answer:
    label: str
    text: str


@dataclass(frozen=True, kw_only=True)
class AnswerGrade:
    label: str
    correct: bool


class Purpose(StrEnum):
    probe = "probe"
    partly_worked = "partly_worked"
    practice = "practice"
    review = "review"
    exam = "exam"


class CheckedBy(StrEnum):
    code = "code"
    model = "model"


class Status(StrEnum):
    done = "done"
    refused = "refused"
    failed = "failed"


class Task(StrEnum):
    ping = "ping"


@dataclass(frozen=True, kw_only=True)
class Hint:
    shown_at: int
    text: str


@dataclass(frozen=True, kw_only=True)
class Settings:
    solves_to_learn: int
    solves_to_master: int
    days_before_mastery: int
    review_days: list[int]
    exam_pass: int
    model_graders_agreeing: int
    tokens_per_call: int
    problems_ready: int


@dataclass(frozen=True, kw_only=True)
class TopicResult:
    topic_id: str
    shown: bool


@dataclass(frozen=True, kw_only=True)
class Attempt:
    id: str
    problem_id: str
    purpose: Purpose
    submitted_at: int
    seconds_spent: int
    answers: list[Answer]
    reasoning: str
    hints: list[Hint]


@dataclass(frozen=True, kw_only=True)
class Grade:
    id: str
    attempt_id: str
    graded_at: int
    checked_by: CheckedBy
    graders_agreeing: int
    certainty: int
    answers: list[AnswerGrade]
    topics: list[TopicResult]


@dataclass(frozen=True, kw_only=True)
class HelperReply:
    request_id: str
    status: Status
    message: str


@dataclass(frozen=True, kw_only=True)
class HelperRequest:
    id: str
    task: Task
