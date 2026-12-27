# still keep demo exe so I can run it.
add_executable(cotParser main.cpp)
target_link_libraries(cotParser PRIVATE cotCore)
target_compile_options(cotParser PRIVATE ${WARNINGS})
