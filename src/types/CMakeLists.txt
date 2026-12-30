# v0.27.1. An archive, because cloning the whole history is much slower.
CPMAddPackage(
  NAME reflect-cpp
  VERSION 0.27.1
  URL https://github.com/getml/reflect-cpp/archive/e0ee3f6f2f8a4d54ce4e2e34bb9d23140c926709.tar.gz
  URL_HASH SHA256=0b7d9c2fa5e22c9b636b810bf474ac52f4fcf0f9d56a87ca2f06a60769e7c147
  EXCLUDE_FROM_ALL YES
  SYSTEM YES)

add_system(types SOURCES json.cpp)
# PRIVATE: no other system can include reflect-cpp.
target_link_libraries(types PRIVATE reflectcpp)

add_system_test(types records_test)
add_system_test(types schema_test)

# Prints the schema that helper/CMakeLists.txt turns into the Python records.
add_executable(write_schema tools/write_schema.cpp)
target_link_libraries(write_schema PRIVATE types)
strict_code(write_schema)
