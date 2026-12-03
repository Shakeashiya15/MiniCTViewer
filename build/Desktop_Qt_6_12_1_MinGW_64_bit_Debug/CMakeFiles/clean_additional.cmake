# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\MiniCTViewer_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\MiniCTViewer_autogen.dir\\ParseCache.txt"
  "MiniCTViewer_autogen"
  )
endif()
