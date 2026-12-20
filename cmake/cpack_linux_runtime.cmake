# CPack launches the generated install script in a child process. Pass the
# packaging-only runtime transformation through its environment.
if(CPACK_GENERATOR STREQUAL "DEB" OR CPACK_GENERATOR STREQUAL "RPM")
  set(ENV{EON_PACKAGE_LINUX_RUNTIME} "1")
endif()
