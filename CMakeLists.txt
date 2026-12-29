cmake_minimum_required(VERSION 3.13)
project(mavlink_hub_presence_monitor VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)

find_package(PendarlabMavlinkHubSdk 1.0.0 REQUIRED)

add_library(MavlinkHubPresenceMonitor SHARED
  src/PresenceMonitorAgent.cpp
  src/PresenceMonitorAgentDefinition.cpp
  src/PresenceMonitorReport.cpp
  src/FrequencyCounter.cpp
)
target_include_directories(MavlinkHubPresenceMonitor PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(MavlinkHubPresenceMonitor
  PRIVATE pendarlab::MavlinkHubSdk
)
set_target_properties(MavlinkHubPresenceMonitor PROPERTIES OUTPUT_NAME mavlink_hub_presence_monitor)

find_package(GTest CONFIG REQUIRED)

enable_testing()

add_executable(PresenceMonitorReportTest
  test/presence_monitor_report_test.cpp
)
target_include_directories(PresenceMonitorReportTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(PresenceMonitorReportTest
  PRIVATE MavlinkHubPresenceMonitor
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE GTest::gtest_main
)
add_test(NAME PresenceMonitorReportTest COMMAND PresenceMonitorReportTest)

add_executable(PresenceMonitorAgentDefinitionParseConfigTest
  test/presence_monitor_definition_parse_config_test.cpp
)
target_include_directories(PresenceMonitorAgentDefinitionParseConfigTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(PresenceMonitorAgentDefinitionParseConfigTest
  PRIVATE MavlinkHubPresenceMonitor
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE GTest::gtest_main
)
add_test(NAME PresenceMonitorAgentDefinitionParseConfigTest COMMAND PresenceMonitorAgentDefinitionParseConfigTest)

add_executable(PresenceMonitorAgentReportTest
  test/presence_monitor_agent_report_test.cpp
)
target_include_directories(PresenceMonitorAgentReportTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(PresenceMonitorAgentReportTest
  PRIVATE MavlinkHubPresenceMonitor
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE GTest::gtest_main
)
add_test(NAME PresenceMonitorAgentReportTest COMMAND PresenceMonitorAgentReportTest)

add_executable(PresenceMonitorAgentListenerTest
  test/presence_monitor_agent_listener_test.cpp
)
target_include_directories(PresenceMonitorAgentListenerTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(PresenceMonitorAgentListenerTest
  PRIVATE MavlinkHubPresenceMonitor
  PRIVATE pendarlab::MavlinkHubSdk
  PRIVATE GTest::gtest_main
)
add_test(NAME PresenceMonitorAgentListenerTest COMMAND PresenceMonitorAgentListenerTest)

##############################################################################
##############################     License     ###############################
##############################################################################

# Clause 2 of BSD-3-Clause requires a binary redistribution to reproduce the
# notice, so the license has to travel with whatever `cmake --install` produces.
include(GNUInstallDirs)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)
