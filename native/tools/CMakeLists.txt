add_executable(beyond-the-stars.simulator navigation_simulator.cpp)
target_link_libraries(beyond-the-stars.simulator PRIVATE BeyondTheStars::Native)
target_compile_features(beyond-the-stars.simulator PRIVATE cxx_std_20)

bts_enable_owned_warnings(beyond-the-stars.simulator)
bts_enable_clang_tidy(beyond-the-stars.simulator)
