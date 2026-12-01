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

    EXPECT_EQ(result.ok(), false);
    EXPECT_EQ(result.parsed, nullptr);
  }

  TEST(PresenceMonitorAgentDefinitionParseConfig, ValidConfigParses)
  {
    auto result = def.parseConfig({{"mavlink_endpoint_name", "pixhawk_serial"}});

    EXPECT_EQ(result.ok(), true);
    EXPECT_EQ(result.parsed == nullptr, false);
  }

  TEST(PresenceMonitorAgentDefinitionParseConfig, ParsesEndpointName)
  {
    auto result = def.parseConfig({{"mavlink_endpoint_name", "udp_link"}});

    ASSERT_EQ(result.ok(), true);
    const auto* config = static_cast<const PresenceMonitorConfig*>(result.parsed.get());
    EXPECT_EQ(config->mavlink_endpoint_name, "udp_link");
  }
} // namespace pendarlab::app::mavlink_hub::plugin
