include(NovelRTBuildSystem)

NovelRTBuildSystem_DeclareModule(LIBRARY NovelRT::Logging
  DEPENDS
    NovelRT::Exceptions
    NovelRT::Utilities

  SOURCES
    LoggingService.cpp
    Session.cpp

  HEADERS
    include/NovelRT/Logging/BuiltInLogSections.hpp
    include/NovelRT/Logging/LoggingService.hpp
    include/NovelRT/Logging/Session.hpp

  LINK_LIBRARIES
    PUBLIC
      spdlog::spdlog
      TBB::tbb
    PRIVATE
      cpptrace::cpptrace
      portable_file_dialogs
      )
