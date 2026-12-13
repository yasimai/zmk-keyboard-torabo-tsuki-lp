# Copyright (c) 2026 Yasuhiro Imai
# SPDX-License-Identifier: MIT

if(CONFIG_ZMK_BEHAVIOR_AZIK AND CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  zephyr_library()
  zephyr_include_directories(include)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(src/azik_sm.c)
  zephyr_library_sources(src/behavior_azik.c)
  zephyr_library_sources(src/behavior_azik_enable.c)
endif()
