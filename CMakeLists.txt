cmake_minimum_required(VERSION 3.15)
project(dis_receiver CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTING "Build the gtest unit tests" ON)

# ---------------------------------------------------------------------------
# Dependencies come from vcpkg in manifest mode (see vcpkg.json). Configure with
# the vcpkg toolchain, e.g. `cmake --preset default`, and vcpkg builds/installs
# open-dis-cpp and gtest before this runs.
# ---------------------------------------------------------------------------
find_package(OpenDIS CONFIG REQUIRED)  # provides OpenDIS::OpenDIS7

# ---------------------------------------------------------------------------
# DIS-free report types + printers. No open-dis dependency, so it is safe to
# link everywhere.
# ---------------------------------------------------------------------------
add_library(dis_report STATIC
  src/entity_state_report.cc
  src/signal_report.cc
)
target_include_directories(dis_report PUBLIC src)

# ---------------------------------------------------------------------------
# DIS-7 decode/encode. The only target that touches the open-dis headers; it
# converts between wire bytes and the report POD types.
# ---------------------------------------------------------------------------
add_library(dis7_decoder STATIC
  src/dis7_decoder.cc
  src/dis7_signal.cc
)
target_link_libraries(dis7_decoder PUBLIC dis_report PRIVATE OpenDIS::OpenDIS7)

# ---------------------------------------------------------------------------
# The receiver application. Includes no open-dis headers.
# ---------------------------------------------------------------------------
add_executable(dis_receiver src/main.cc)
target_link_libraries(dis_receiver PRIVATE dis7_decoder)
if(WIN32)
  target_link_libraries(dis_receiver PRIVATE Ws2_32)
endif()

# ---------------------------------------------------------------------------
# Test sender. Encodes sample PDUs and sends them over UDP loopback. Also
# includes no open-dis headers.
# ---------------------------------------------------------------------------
add_executable(dis_sender src/sender_main.cc)
target_link_libraries(dis_sender PRIVATE dis7_decoder)
if(WIN32)
  target_link_libraries(dis_sender PRIVATE Ws2_32)
endif()

# ---------------------------------------------------------------------------
# Unit tests (GoogleTest from vcpkg).
# ---------------------------------------------------------------------------
if(BUILD_TESTING)
  find_package(GTest CONFIG REQUIRED)
  enable_testing()

  add_executable(report_test tests/entity_state_report_test.cc)
  target_link_libraries(report_test PRIVATE dis_report GTest::gtest_main)
  add_test(NAME report_test COMMAND report_test)

  add_executable(dis7_decoder_test tests/dis7_decoder_test.cc)
  target_link_libraries(dis7_decoder_test
    PRIVATE dis7_decoder OpenDIS::OpenDIS7 GTest::gtest_main)
  add_test(NAME dis7_decoder_test COMMAND dis7_decoder_test)

  # Signal codec is exposed through the DIS-free interface, so this test needs
  # no open-dis headers; it links dis7_decoder for the implementation.
  add_executable(signal_report_test tests/signal_report_test.cc)
  target_link_libraries(signal_report_test PRIVATE dis7_decoder GTest::gtest_main)
  add_test(NAME signal_report_test COMMAND signal_report_test)
endif()
