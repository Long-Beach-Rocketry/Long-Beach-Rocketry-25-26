if("${TARGET_DEVICE}" MATCHES "^(NATIVE|SITL)$")
    add_executable(mpc_test
        main.cc
    )

    target_link_libraries(mpc_test PRIVATE
        mpc
        rocket_dynamics
        atmosphere
    )
endif()