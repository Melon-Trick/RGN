add_executable(rgn.simulator navigation_simulator.cpp)
target_link_libraries(rgn.simulator PRIVATE RGN::Native)
target_compile_features(rgn.simulator PRIVATE cxx_std_20)

rgn_enable_owned_warnings(rgn.simulator)
rgn_enable_clang_tidy(rgn.simulator)
