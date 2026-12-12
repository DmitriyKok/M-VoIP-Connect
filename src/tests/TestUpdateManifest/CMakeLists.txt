# Copyright 2026 The Mumble Developers. All rights reserved.
# Use of this source code is governed by a BSD-style license
# that can be found in the LICENSE file at the root of the
# Mumble source tree or at <https://www.mumble.info/LICENSE>.

add_executable(TestUpdateManifest TestUpdateManifest.cpp "${CMAKE_SOURCE_DIR}/src/mumble/UpdateManifest.cpp")

target_include_directories(TestUpdateManifest PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/mumble")
target_link_libraries(TestUpdateManifest PRIVATE shared Qt5::Test)

set_target_properties(TestUpdateManifest PROPERTIES AUTOMOC ON)

add_test(NAME TestUpdateManifest COMMAND $<TARGET_FILE:TestUpdateManifest>)
