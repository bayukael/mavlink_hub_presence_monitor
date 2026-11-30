#pragma once

#include <mavlink_hub_sdk/agent/AgentConfig.h>

#include <string>

namespace pendarlab::app::mavlink_hub::plugin
{
  using namespace pendarlab::sdk::mavlink_hub;

  /** Configuration for the presence monitor agent. Subclasses AgentConfig to add the
      fields needed to connect the agent to a single Mavlink endpoint and monitor the
      incoming message traffic on it. */
  class PresenceMonitorConfig : public AgentConfig
  {
  public:
    /// Name of the Mavlink endpoint (registered in mavlink_hub) to listen on.
    std::string mavlink_endpoint_name;
  };
} // namespace pendarlab::app::mavlink_hub::plugin
