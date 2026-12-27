# make core functionality a library to be used in both phase1 and phase2, and allow tests.
add_library(cotCore STATIC GeoPoint.cpp TelemetryPacket.cpp TelemetryParser.cpp)
target_include_directories(cotCore PUBLIC ${PROJECT_SOURCE_DIR})
target_compile_options(cotCore PRIVATE ${WARNINGS})
target_compile_definitions(cotCore PUBLIC $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>)

add_executable(tests_parser tests/tests_parser.cpp)
target_link_libraries(tests_parser PRIVATE cotCore)
target_compile_options(tests_parser PRIVATE ${WARNINGS})
add_test(NAME tests_parser COMMAND tests_parser)

add_executable(tests_geopoint tests/tests_geopoint.cpp)
target_link_libraries(tests_geopoint PRIVATE cotCore)
target_compile_options(tests_geopoint PRIVATE ${WARNINGS})
add_test(NAME tests_geopoint COMMAND tests_geopoint)

add_executable(tests_alloc tests/tests_alloc.cpp)
target_link_libraries(tests_alloc PRIVATE cotCore)
target_compile_options(tests_alloc PRIVATE ${WARNINGS})
add_test(NAME tests_alloc COMMAND tests_alloc)
