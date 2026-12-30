// Uses only tutor, and types, which every system may use.
#include "tutor/tutor.hpp"
#include "types/types.hpp"

int main() {
  const Reply reply = teach();
  return reply.tokens;
}
