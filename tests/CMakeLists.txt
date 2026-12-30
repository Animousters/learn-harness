# Checks that the build refuses a link the architecture doesn't allow.
# tests/boundaries is a small project of its own, built with the real add_system.
set(fixture ${CMAKE_CURRENT_BINARY_DIR}/boundaries)

add_test(NAME boundaries.configure
  COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_SOURCE_DIR}/boundaries -B ${fixture}
    -G ${CMAKE_GENERATOR} -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER} -DCLANG_TIDY=${CLANG_TIDY})
add_test(NAME boundaries.allowed_use_builds
  COMMAND ${CMAKE_COMMAND} --build ${fixture} --target app)
add_test(NAME boundaries.forbidden_use_fails
  COMMAND ${CMAKE_COMMAND} --build ${fixture} --target reaches_past)

set_tests_properties(boundaries.configure PROPERTIES FIXTURES_SETUP boundaries)
set_tests_properties(boundaries.allowed_use_builds boundaries.forbidden_use_fails PROPERTIES
  FIXTURES_REQUIRED boundaries RESOURCE_LOCK boundaries)
# It must fail because of the missing header, not for some other reason.
# GCC and Clang word it differently.
set_tests_properties(boundaries.forbidden_use_fails PROPERTIES
  PASS_REGULAR_EXPRESSION "gateway/gateway\\.hpp(: No such file|' file not found)")
