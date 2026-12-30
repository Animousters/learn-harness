#!/usr/bin/env bash
# Formats the file Claude just edited. Never blocks an edit: if a tool is
# missing or fails, Claude gets a note instead.
set -u

root="${CLAUDE_PROJECT_DIR:-$PWD}"
file="$(jq -r '.tool_input.file_path // empty')"
[ -f "$file" ] || exit 0

note() {
  jq -n --arg text "$1" \
    '{hookSpecificOutput: {hookEventName: "PostToolUse", additionalContext: $text}}'
}

# Only this project's own source: not build output, generated records or packages.
case "$file" in
  "$root"/build*/* | "$root"/helper/records/* | "$root"/helper/.venv/*) exit 0 ;;
  "$root"/*) ;;
  *) exit 0 ;;
esac

case "$file" in
  *.cpp | *.hpp | *.cc | *.h)
    # Uses .clang-format once the project has one, LLVM style until then.
    command=(clang-format -i --style=file --fallback-style=LLVM "$file")
    ;;
  *.py)
    ruff="$root/helper/.venv/bin/ruff"
    [ -x "$ruff" ] || ruff=ruff
    command=("$ruff" format --quiet "$file")
    ;;
  *) exit 0 ;;
esac

if ! command -v "${command[0]}" >/dev/null; then
  note "${command[0]} isn't installed, so $file was not formatted."
  exit 0
fi

before="$(cksum <"$file")"
if ! error="$("${command[@]}" 2>&1)"; then
  note "Formatting $file failed: $error"
  exit 0
fi
[ "$before" = "$(cksum <"$file")" ] ||
  note "$file was reformatted after this edit. Read it again before editing it."
exit 0
