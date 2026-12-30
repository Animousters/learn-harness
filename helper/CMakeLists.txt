find_program(UV uv REQUIRED)
set(run ${UV} run --locked --project ${CMAKE_CURRENT_SOURCE_DIR})
set(schema ${CMAKE_CURRENT_BINARY_DIR}/records.schema.json)
set(generate ${run} python ${CMAKE_CURRENT_SOURCE_DIR}/generate_records.py ${schema})

add_custom_command(OUTPUT ${schema}
  COMMAND write_schema > ${schema}
  DEPENDS write_schema VERBATIM)
add_custom_target(records_schema ALL DEPENDS ${schema})

# Updates the committed Python records after a change in C++.
add_custom_target(python_records
  COMMAND ${generate}
  DEPENDS ${schema} VERBATIM)

function(add_helper_test name)
  add_test(NAME helper.${name} COMMAND ${ARGN} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endfunction()

add_helper_test(records_up_to_date ${generate} --check)
add_helper_test(tests ${run} pytest -q)
add_helper_test(types ${run} pyright)
add_helper_test(lint ${run} ruff check)
add_helper_test(format ${run} ruff format --check)

# Sends records to a running helper and back.
add_system_test(types round_trip_test)
target_include_directories(round_trip_test PRIVATE ${PROJECT_SOURCE_DIR}/src/types/tests)
target_compile_definitions(round_trip_test PRIVATE
  UV="${UV}" REPOSITORY="${PROJECT_SOURCE_DIR}")
