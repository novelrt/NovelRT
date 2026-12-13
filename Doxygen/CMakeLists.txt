if (NOT DEFINED DOXYGEN_OUTPUT_DIRECTORY)
  set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Doxygen)
  message("Doxygen output directory self-defined as: ${DOXYGEN_OUTPUT_DIRECTORY}")
else()
  message("Doxygen output directory provided as: ${DOXYGEN_OUTPUT_DIRECTORY}")
  set(DOXYGEN_HTML_OUTPUT ${DOXYGEN_OUTPUT_DIRECTORY})
endif()

set(NOVELRT_INCLUDE_INPUTS
  ${PROJECT_SOURCE_DIR}/Audio/Core/include
  ${PROJECT_SOURCE_DIR}/Audio/OpenAL/include
  ${PROJECT_SOURCE_DIR}/Ecs/Animation/include
  ${PROJECT_SOURCE_DIR}/Ecs/Audio/include
  ${PROJECT_SOURCE_DIR}/Ecs/Core/include
  ${PROJECT_SOURCE_DIR}/Ecs/Graphics/include
  ${PROJECT_SOURCE_DIR}/Ecs/Scripting/Core/include
  ${PROJECT_SOURCE_DIR}/Ecs/Scripting/Graphics/include
  ${PROJECT_SOURCE_DIR}/Ecs/Scripting/UI/include
  ${PROJECT_SOURCE_DIR}/Ecs/UI/include
  ${PROJECT_SOURCE_DIR}/Exceptions/include
  ${PROJECT_SOURCE_DIR}/Graphics/Core/include
  ${PROJECT_SOURCE_DIR}/Graphics/Vulkan/include
  ${PROJECT_SOURCE_DIR}/Input/Core/include
  ${PROJECT_SOURCE_DIR}/Input/Glfw/include
  ${PROJECT_SOURCE_DIR}/Logging/include
  ${PROJECT_SOURCE_DIR}/Maths/include
  ${PROJECT_SOURCE_DIR}/ResourceManagement/Core/include
  ${PROJECT_SOURCE_DIR}/ResourceManagement/Desktop/include
  ${PROJECT_SOURCE_DIR}/Scripting/Core/include
  ${PROJECT_SOURCE_DIR}/Threading/include
  ${PROJECT_SOURCE_DIR}/Timing/include
  ${PROJECT_SOURCE_DIR}/UI/include
  ${PROJECT_SOURCE_DIR}/Utilities/include
  ${PROJECT_SOURCE_DIR}/Windowing/Core/include
  ${PROJECT_SOURCE_DIR}/Windowing/Glfw/include
)

set(DOXYGEN_PROJECT_LOGO novel-chan-header_doxy.jpg)

set(DOXYGEN_JAVADOC_AUTOBRIEF YES)
set(DOXYGEN_JAVADOC_BANNER YES)
set(DOXYGEN_EXTRACT_PRIV_VIRTUAL YES)
set(DOXYGEN_EXTRACT_STATIC YES)
set(DOXYGEN_CASE_SENSE_NAMES NO)

set(DOXYGEN_SHOW_NAMESPACES YES)

set(DOXYGEN_QUIET YES)
set(DOXYGEN_WARN_IF_UNDOCUMENTED NO)
set(DOXYGEN_RECURSIVE YES)

#TODO: can we move this into the NovelRTBuildSystem cmake module? Do we want to?
function(NovelRTBuildSystem_DoxygenTarget targetName generateHtml generateXml)
  if(generateHtml)
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_HTML_OUTPUT html)
    set(NOVELRT_DOXYGEN_OUTPUT html)

    set(DOXYGEN_PROJECT_LOGO "${CMAKE_CURRENT_SOURCE_DIR}/novel-chan-header_doxy.jpg")
    set(DOXYGEN_HTML_COLORSTYLE_HUE 260)
    set(DOXYGEN_HTML_COLORSTYLE_SAT 245)
    set(DOXYGEN_HTML_COLORSTYLE_GAMMA 120)
    set(DOXYGEN_HTML_EXTRA_STYLESHEET "${CMAKE_CURRENT_SOURCE_DIR}/left-align-mathjax.css")

    set(DOXYGEN_USE_MATHJAX YES)
    set(DOXYGEN_MATHJAX_VERSION MathJax_3)
    set(DOXYGEN_MATHJAX_EXTENSIONS ams)
    set(DOXYGEN_CALL_GRAPH YES)
    set(DOXYGEN_CALLER_GRAPH YES)
    set(DOXYGEN_INTERACTIVE_SVG YES)
  else()
    set(DOXYGEN_GENERATE_HTML NO)
  endif()

  if(generateXml)
    set(DOXYGEN_GENERATE_XML YES)
    set(DOXYGEN_XML_OUTPUT xml)
    set(NOVELRT_DOXYGEN_OUTPUT xml)
  else()
    set(DOXYGEN_GENERATE_XML NO)
  endif()

  doxygen_add_docs(
    ${targetName}
    ${NOVELRT_INCLUDE_INPUTS}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Generating ${NOVELRT_DOXYGEN_OUTPUT} documentation..."
  )
endfunction()

NovelRTBuildSystem_DoxygenTarget(DoxygenXml FALSE TRUE)
NovelRTBuildSystem_DoxygenTarget(DoxygenHtml TRUE FALSE)
