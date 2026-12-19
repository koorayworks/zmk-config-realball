# SPDX-License-Identifier: MIT
zephyr_include_directories(include)
if(CONFIG_REALBALL_TRACKBALL)
  zephyr_library()
  zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
  zephyr_library_sources(src/trackball.c src/behavior_realball_trackball.c)
endif()
