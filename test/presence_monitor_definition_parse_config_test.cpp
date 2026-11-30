#include "PresenceMonitorConfig.h"
#include "PresenceMonitorAgentDefinition.h"

#include <gtest/gtest.h>

#include <string>
#include <unordered_map>

namespace pendarlab::app::mavlink_hub::plugin
{
  namespace
  {
    PresenceMonitorAgentDefinition def;
  } // namespace

  TEST(PresenceMonitorAgentDefinitionParseConfig, MissingEndpointNameSetsParsedToNull)
  {
    auto result = def.parseConfig({});

    EXPECT_FALSE(result.ok());
    EXPECT_EQ(result.parsed, nullptr);
  }

  TEST(PresenceMonitorAgentDefinitionParseConfig, ValidConfigParses)
  {
    auto result = def.parseConfig({{"mavlink_endpoint_name", "pixhawk_serial"}});

    EXPECT_TRUE(result.ok());
    EXPECT_NE(result.parsed, nullptr);
  }

  TEST(PresenceMonitorAgentDefinitionParseConfig, ParsesEndpointName)
  {
    auto result = def.parseConfig({{"mavlink_endpoint_name", "udp_link"}});

    ASSERT_TRUE(result.ok());
    const auto* config = static_cast<const PresenceMonitorConfig*>(result.parsed.get());
    EXPECT_EQ(config->mavlink_endpoint_name, "udp_link");
  }
} // namespace pendarlab::app::mavlink_hub::plugin
