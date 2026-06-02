configure_lit_site_cfg(
  ${CMAKE_CURRENT_SOURCE_DIR}/lit.site.cfg.py.in
  ${CMAKE_CURRENT_BINARY_DIR}/lit.site.cfg.py
  MAIN_CONFIG
  ${CMAKE_CURRENT_SOURCE_DIR}/lit.cfg.py)

set(IGNIS_TEST_DEPENDS
  FileCheck
  count
  not
  ignis
  ignis-opt
  ignis-translate)

add_lit_testsuite(check-ignis "Running the ignis regression tests"
  ${CMAKE_CURRENT_BINARY_DIR}
  DEPENDS ${IGNIS_TEST_DEPENDS})
set_target_properties(check-ignis PROPERTIES FOLDER "Tests")

add_lit_testsuites(IGNIS ${CMAKE_CURRENT_SOURCE_DIR}
  DEPENDS ${IGNIS_TEST_DEPENDS})
