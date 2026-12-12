# Copyright 2026 The Mumble Developers. All rights reserved.
# Use of this source code is governed by a BSD-style license
# that can be found in the LICENSE file at the root of the
# Mumble source tree or at <https://www.mumble.info/LICENSE>.

add_executable(TestTunnelList TestTunnelList.cpp "${CMAKE_SOURCE_DIR}/src/mumble/TunnelList.cpp")

set_target_properties(TestTunnelList PROPERTIES AUTOMOC ON)
target_include_directories(TestTunnelList PRIVATE "${CMAKE_SOURCE_DIR}/src/mumble")
target_compile_definitions(TestTunnelList PRIVATE TUNNEL_LIST_PATH="${CMAKE_SOURCE_DIR}/tunnels.json")
target_link_libraries(TestTunnelList PRIVATE Qt5::Test)

add_test(NAME TestTunnelList COMMAND $<TARGET_FILE:TestTunnelList>)
