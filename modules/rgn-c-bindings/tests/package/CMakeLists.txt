cmake_minimum_required(VERSION 3.23)
project(RGNCBindingsConsumer LANGUAGES C)

find_package(RGNCBindings CONFIG REQUIRED)
add_executable(rgn.c-bindings-consumer main.c)
target_compile_features(rgn.c-bindings-consumer PRIVATE c_std_11)
target_link_libraries(rgn.c-bindings-consumer PRIVATE RGN::CBindings)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME rgn.c-bindings-installed-consumer COMMAND rgn.c-bindings-consumer)
    if(WIN32)
        set_property(TEST rgn.c-bindings-installed-consumer APPEND PROPERTY ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:RGN::CBindings>")
    endif()
endif()
