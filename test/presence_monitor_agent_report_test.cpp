#include "PresenceMonitorAgent.h"
#include "PresenceMonitorConfig.h"

#include <gtest/gtest.h>
#include <mavlink_hub_sdk/manager_resource_requester/IManagerResourceRequester.h>

#include <memory>
#include <string>
#include <vector>

using namespace pendarlab::app::mavlink_hub::plugin;
using pendarlab::sdk::mavlink_hub::IManagerResourceRequester;
using pendarlab::sdk::mavlink_hub::IMavlinkEndpointUser;

namespace
{
  /// A requester that never provides an endpoint: the report test never starts the agent, so
  /// no endpoint is ever requested.
  class NullResourceRequester : public IManagerResourceRequester
  {
  public:
    std::unique_ptr<IMavlinkEndpointUser> requestMavlinkEndpoint(const std::string&) override
    {
      return nullptr;
    }
    std::vector<std::string> getMavlinkEndpointList() override { return {}; }
  };

  /// Builds a config naming the endpoint the agent should listen on.
  PresenceMonitorConfig makeConfig()
  {
    PresenceMonitorConfig config;
    config.mavlink_endpoint_name = "pixhawk_serial";
    return config;
  }
} // namespace

TEST(PresenceMonitorAgentReport, OverridesTheSdkDefaultReport)
{
  PresenceMonitorAgent agent(makeConfig(), std::make_unique<NullResourceRequester>());
  // The SDK default indicates "no report"; the presence monitor carries real content.
  EXPECT_EQ(agent.report() == "agent does not implement a report", false);
}

TEST(PresenceMonitorAgentReport, ReportsTotalZeroBeforeAnyTraffic)
{
  PresenceMonitorAgent agent(makeConfig(), std::make_unique<NullResourceRequester>());
  // No messages have flowed, so the report is just a zero total with no per-SYS_ID entries.
  EXPECT_EQ(agent.report(), "|all:0.0|");
}

TEST(PresenceMonitorAgentReport, ReportIsASingleLine)
{
  PresenceMonitorAgent agent(makeConfig(), std::make_unique<NullResourceRequester>());
  const std::string text = agent.report();
  EXPECT_EQ(text.find('\n') == std::string::npos, true);
  EXPECT_EQ(text.find('\r') == std::string::npos, true);
  EXPECT_EQ(text.empty(), false);
}
