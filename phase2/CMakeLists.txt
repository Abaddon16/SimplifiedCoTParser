# handler & router, shared by demo + tests
add_library(cotHandlers STATIC handlers/FriendlyHandler.cpp handlers/UnknownHandler.cpp handlers/HostileHandler.cpp handlers/PacketRouter.cpp)
target_link_libraries(cotHandlers PUBLIC cotCore)
target_compile_options(cotHandlers PRIVATE ${WARNINGS})

# demo
add_executable(cotRouter main.cpp)
target_link_libraries(cotRouter PRIVATE cotHandlers)
target_compile_options(cotRouter PRIVATE ${WARNINGS})

# tests
add_executable(tests_handlers tests/tests_handlers.cpp)
target_link_libraries(tests_handlers PRIVATE cotHandlers)
target_compile_options(tests_handlers PRIVATE ${WARNINGS})
add_test(NAME tests_handlers COMMAND tests_handlers)
