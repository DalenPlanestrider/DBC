enable_testing()

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)

add_executable(t-math-float math/float.c)
target_link_libraries(t-math-float dbc)
target_compile_options(t-math-float PRIVATE -march=native)

add_executable(t-core-string core/string.c)
target_link_libraries(t-core-string dbc)
target_compile_options(t-core-string PRIVATE -march=native)

add_executable(t-ex-ccomp experimental/c.c)
target_link_libraries(t-ex-ccomp dbc)
target_compile_options(t-ex-ccomp PRIVATE -march=native)



#file(GLOB C_TEST_SOURCES "*.c")
#file(GLOB CXX_TEST_SOURCES "*.cpp")

#file(GLOB TXT_DATA "*.txt")
#file(GLOB XML_DATA "*.xml")

#list(APPEND TEST_DATA
#    ${TXT_DATA}
#    ${XML_DATA}
#)

#file(COPY ${TEST_DATA} DESTINATION "${CMAKE_BINARY_DIR}/tests")

#set(TEST_DEPENDENCIES)

#foreach(TEST_SRC ${C_TEST_SOURCES})
#    get_filename_component(TEST_NAME ${TEST_SRC} NAME_WE)
#    add_executable(${TEST_NAME} ${TEST_SRC})
#    list(APPEND TEST_DEPENDENCIES ${TEST_NAME})
#    target_link_libraries(${TEST_NAME} dbc m)
#    set_target_properties(${TEST_NAME} PROPERTIES LINKER_LANGUAGE C)
#    target_compile_options(${TEST_NAME} PUBLIC ${DBC_C_FLAGS})
#    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
#endforeach()

#foreach(TEST_SRC ${CXX_TEST_SOURCES})
#    get_filename_component(TEST_NAME ${TEST_SRC} NAME_WE)
#    add_executable(${TEST_NAME} ${TEST_SRC})
#    list(APPEND TEST_DEPENDENCIES ${TEST_NAME})
#    target_link_libraries(${TEST_NAME} dbc m)
#    set_target_properties(${TEST_NAME} PROPERTIES LINKER_LANGUAGE CXX)
#    target_compile_options(${TEST_NAME} PUBLIC ${DBC_CXX_FLAGS})
#    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
#endforeach()

#add_custom_target(run_tests ALL
#    DEPENDS ${TEST_DEPENDENCIES}
#    COMMAND ${CMAKE_COMMAND} -E echo "Running tests..."
#    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
#)