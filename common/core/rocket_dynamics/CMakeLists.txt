add_library(rocket_dynamics STATIC
    rocket_dynamics.cc
)

target_include_directories(rocket_dynamics PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
)

# Unit test
if("${TARGET_DEVICE}" MATCHES "^(NATIVE|SITL)$")
    add_executable(rocket_dynamics_test
        rocket_dynamics_test.cc
    )

    target_link_libraries(rocket_dynamics_test PRIVATE
        rocket_dynamics
        GTest::gtest_main
        pthread
    )

    add_test(NAME rocket_dynamics_test COMMAND rocket_dynamics_test)
endif()