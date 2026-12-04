add_library(atmosphere STATIC
    atmosphere.cc
)
 
target_include_directories(atmosphere PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
)

#Unit tests
if("${TARGET_DEVICE}" MATCHES "^(NATIVE|SITL)$")
    add_executable(atmosphere_test
        atmosphere_test.cc
    )

    target_link_libraries(atmosphere_test PRIVATE
        atmosphere
        GTest::gtest_main
        pthread
    )

    add_test(NAME atmosphere_test COMMAND atmosphere_test)
endif()