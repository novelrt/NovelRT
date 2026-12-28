include(FetchContent)

# Upstream's CMake 3.1 minimum is no longer supported by CMake 4.
# This project also looks to be unmaintained. I only chose it
# because it was easy to add. Maybe there's a more modern
# alernative, or maybe we ought to take this over? - Matt J.
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
FetchContent_MakeAvailable(portable_file_dialogs)

set_target_properties(portable_file_dialogs PROPERTIES
  INTERFACE_INCLUDE_DIRECTORIES
    "$<BUILD_INTERFACE:${portable_file_dialogs_SOURCE_DIR}>;$<INSTALL_INTERFACE:include>"
)

if(NOVELRT_INSTALL)
  install(TARGETS portable_file_dialogs EXPORT NovelRTConfig)
  install(
    FILES "${portable_file_dialogs_SOURCE_DIR}/portable-file-dialogs.h"
    DESTINATION include
  )
endif()

