# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
cmake_minimum_required(VERSION 3.23)
project(RGNSearchBindingContract LANGUAGES C)
include(CTest)
include("${CMAKE_CURRENT_LIST_DIR}/../rust_probe.cmake")

find_package(RGNCBindings CONFIG REQUIRED)
get_target_property(bindingIncludes RGN::CBindings INTERFACE_INCLUDE_DIRECTORIES)
find_file(header rgn/search.h PATHS ${bindingIncludes} NO_DEFAULT_PATH NO_CACHE REQUIRED)
rgn_add_rust_probe(search RGN::CBindings "${header}" Search RGN_SEARCH_BINDINGS
    LAYOUT LIBRARY rgn_c_bindings SCOPES parity scope_expiration credits host_error
    copy_transaction query_cancel source_contract rejects_foreign_contract)
