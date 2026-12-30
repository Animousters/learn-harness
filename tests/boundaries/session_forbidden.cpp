// Must not compile: gateway belongs to tutor.
#include "gateway/gateway.hpp"

Reply skip_the_tutor() { return call_model(); }
