add_executable(ld-efm-demodulate
    ldsprocess.cpp
    main.cpp
    pll.cpp
)

target_include_directories(ld-efm-demodulate PRIVATE .)

target_link_libraries(ld-efm-demodulate PRIVATE Qt::Core lddecode-library)

install(TARGETS ld-efm-demodulate)
