add_executable(TailscaleManagerTest
  TailscaleManagerTest.cpp
  ${REPO_ROOT}/lib/TailscaleTransport/TailscaleManager.cpp
)
target_compile_definitions(TailscaleManagerTest PRIVATE CROSSPOINT_ENABLE_TAILSCALE=1)
target_include_directories(TailscaleManagerTest PRIVATE
  mocks
  ${REPO_ROOT}/lib/TailscaleTransport
)
target_link_libraries(TailscaleManagerTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(TailscaleManagerTest)
