include(FetchContent)

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

set(SPDLOG_INSTALL ON)
set(SPDLOG_ENABLE_PCH ON)

set(SPDLOG_USE_STD_SPAN ON)

# need this because spdlog is actually doing file logging now. - Matt J.
if(WIN32)
  set(SPDLOG_WCHAR_FILENAMES ON)
endif()

FetchContent_MakeAvailable(spdlog)

set_property(TARGET spdlog PROPERTY POSITION_INDEPENDENT_CODE ON)
