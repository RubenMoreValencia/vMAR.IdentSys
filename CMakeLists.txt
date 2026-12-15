cmake_minimum_required(VERSION 3.21)
project(vmar_identsys VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(IDENTSYS_BUILD_TESTS "Build IdentSys contract tests" ON)
option(IDENTSYS_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

find_package(vmar_numalg CONFIG REQUIRED)
find_package(vmar_opt CONFIG REQUIRED)

if(IDENTSYS_ENABLE_SANITIZERS)
  if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  else()
    message(FATAL_ERROR "IDENTSYS_ENABLE_SANITIZERS requires Clang or GCC")
  endif()
endif()

add_library(vmar_identsys SHARED src/identsys.c)
add_library(vmar::identsys ALIAS vmar_identsys)
set_target_properties(vmar_identsys PROPERTIES
  C_STANDARD 23
  C_STANDARD_REQUIRED YES
  C_EXTENSIONS NO
  VERSION ${PROJECT_VERSION}
  SOVERSION 0
  EXPORT_NAME identsys
  INSTALL_RPATH_USE_LINK_PATH TRUE)
target_include_directories(vmar_identsys
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(vmar_identsys PUBLIC vmar::opt vmar::vmar_numalg m)
target_compile_options(vmar_identsys PRIVATE
  -Wall -Wextra -Werror -Wpedantic -fno-fast-math -ffp-contract=off)

install(TARGETS vmar_identsys EXPORT vMARIdentSysTargets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT vMARIdentSysTargets NAMESPACE vmar::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMARIdentSys)
configure_package_config_file(cmake/vMARIdentSysConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/vMARIdentSysConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMARIdentSys)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/vMARIdentSysConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMinorVersion)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/vMARIdentSysConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/vMARIdentSysConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMARIdentSys)

if(IDENTSYS_BUILD_TESTS)
  enable_testing()
  add_executable(identsys_contract tests/test_identsys.c)
  target_link_libraries(identsys_contract PRIVATE vmar::identsys m)
  target_compile_options(identsys_contract PRIVATE
    -Wall -Wextra -Werror -Wpedantic -fno-fast-math -ffp-contract=off)
  add_test(NAME identsys_contract COMMAND identsys_contract)
endif()
