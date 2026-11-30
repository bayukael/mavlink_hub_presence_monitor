#include "PresenceMonitorAgentDefinition.h"

#include "PresenceMonitorAgent.h"
#include "PresenceMonitorConfig.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace pendarlab::app::mavlink_hub::plugin
{
  using namespace pendarlab::sdk::mavlink_hub;

  /// Parses the raw config map into a PresenceMonitorConfig, validating the required
  /// mavlink_endpoint_name field. @param cfg the raw key/value config entries. @return a parse
  /// result with the parsed config on success, or populated error messages otherwise.
  AgentConfigParseResult PresenceMonitorAgentDefinition::parseConfig(
      const std::unordered_map<std::string, std::string>& cfg) const
  {
    AgentConfigParseResult result;
    auto config = std::make_unique<PresenceMonitorConfig>();
    bool hasError = false;

    auto it = cfg.find("mavlink_endpoint_name");
    if (it == cfg.end()) {
      result.messages.push_back("[PresenceMonitorAgent]: required entry is missing: mavlink_endpoint_name");
      hasError = true;
    } else {
      config->mavlink_endpoint_name = it->second;
    }

    if (!hasError) {
      result.parsed = std::move(config);
    }

    return result;
  }

  /// Creates a PresenceMonitorAgent from a parsed config. @param cfg the parsed config (must be
  /// a PresenceMonitorConfig). @param requester handed to the agent. @return the new agent, or
  /// nullptr if cfg is not a PresenceMonitorConfig.
  std::unique_ptr<Agent> PresenceMonitorAgentDefinition::create(
      const AgentConfig& cfg, std::unique_ptr<IManagerResourceRequester> requester) const
  {
    const auto* presence_config = dynamic_cast<const PresenceMonitorConfig*>(&cfg);
    if (presence_config == nullptr) {
      return nullptr;
    }
    return std::make_unique<PresenceMonitorAgent>(*presence_config, std::move(requester));
  }

  /// extern "C" factory entry point, dlsym'ed by mavlink_hub's LibLoader. @return a pointer to
  /// the singleton PresenceMonitorAgentDefinition.
  extern "C" const PresenceMonitorAgentDefinition* getPresenceMonitorAgentDefinition()
  {
    static PresenceMonitorAgentDefinition presence_monitor_agent_def;
    return &presence_monitor_agent_def;
  }
} // namespace pendarlab::app::mavlink_hub::plugin
