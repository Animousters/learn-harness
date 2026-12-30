#pragma once

struct Reply {
  int tokens = 0;
};

[[nodiscard]] Reply empty_reply();
