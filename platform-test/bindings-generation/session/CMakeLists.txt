# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNSessionBindingContract LANGUAGES C)
include(CTest)
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")
find_package(RGNCBindings CONFIG REQUIRED)
get_target_property(bindingIncludes RGN::CBindings INTERFACE_INCLUDE_DIRECTORIES)
find_file(header rgn/session.h PATHS ${bindingIncludes} NO_DEFAULT_PATH NO_CACHE REQUIRED)
rgn_add_rust_probe(session RGN::CBindings "${header}" Session RGN_SESSION_BINDINGS
    LAYOUT LIBRARY rgn_c_bindings CONTRACTS Volume Ground Change Search Execution
    SCOPES repair path_copy path_copy_work ownership cancel_planning resources catalogue ground mixed mixed_limits mixed_frame
        mobile_departure atomic_departure stopped_departure host_model_ownership
        host_model_session_motion host_model_engagement host_model_work host_model_world_refusal host_model_cubic_smoothing
        host_model_cubic_admission_limits smoothing_respects_mixed_transfer
        host_model_retarget_arrival host_model_retarget_refused host_model_retarget_unknown_receipt
        following_admission_limits host_model_catalogue_limits)
