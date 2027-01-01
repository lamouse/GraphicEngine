find_package(Doxygen)

if(NOT DOXYGEN_FOUND)
  return()
endif()

# Generate Doxygen HTML for C++ modules.
set(DOXYGEN_GENERATE_HTML YES)
set(DOXYGEN_GENERATE_XML NO)
set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/doc)
set(DOXYGEN_HTML_OUTPUT api)

# don't generate documentation from implementation details
set(DOXYGEN_EXCLUDE_PATTERNS "*/detail/*")
# Scan all project C++ interfaces under src and print paths relative to src.
set(DOXYGEN_RECURSIVE YES)
set(DOXYGEN_STRIP_FROM_PATH ${PROJECT_SOURCE_DIR}/src)
set(DOXYGEN_EXCLUDE_SYMBOLS "operator=")

# Note: use doxygen_add_docs(doxygen-doc ALL ...) if you want your documentation
# to be created by default each time you build. Without the keyword you need to
# explicitly invoke building of the 'doc' target.
doxygen_add_docs(doxygen-doc ${PROJECT_SOURCE_DIR}/src COMMENT
                 "Generating API documentation with Doxygen")
find_package(Sphinx REQUIRED)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/conf.py.in
               ${CMAKE_CURRENT_BINARY_DIR}/conf.py @ONLY)
add_custom_target(
  sphinx-doc ALL
  COMMAND ${SPHINX_EXECUTABLE} -b html -c ${CMAKE_CURRENT_BINARY_DIR}
          ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_BINARY_DIR}/bin/doc
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
  COMMENT "Generating API documentation with Sphinx"
  VERBATIM)

  message(${CMAKE_CURRENT_BINARY_DIR})

add_dependencies(sphinx-doc doxygen-doc)

# https://www.sphinx-doc.org/en/master/
# https://www.doxygen.nl/