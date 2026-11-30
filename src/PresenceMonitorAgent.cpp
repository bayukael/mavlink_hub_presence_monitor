#include "PresenceMonitorAgent.h"

#include <mavlink_endpoint/MavlinkEndpointToken.h>
#include <mavlink_hub_sdk/manager_resource_requester/IManagerResourceRequester.h>
#include <mavlink_hub_sdk/mavlink_endpoint_user/IMavlinkEndpointUser.h>

#include <memory>
#include <utility>

namespace pendarlab::app::mavlink_hub::plugin
{
  using namespace pendarlab::sdk::mavlink_hub;

  struct PresenceMonitorAgent::PresenceMonitorAgentImpl {
    PresenceMonitorConfig config;
    std::unique_ptr<IManagerResourceRequester> requester;
    std::unique_ptr<IMavlinkEndpointUser> endpoint_user;
    // The accounting/report must exist before the listener so the callback can note
    // messages as soon as the listener is registered.
    PerSysidFrequencyReport report;
    std::unique_ptr<pendarlab::lib::comm::MavlinkEndpointToken> listener;
  };

  /// Stores the config and requester and prepares the report.
  /// @param config the agent configuration.
  /// @param requester used to obtain the Mavlink endpoint at start time.
  PresenceMonitorAgent::PresenceMonitorAgent(const PresenceMonitorConfig& config,
                                             std::unique_ptr<IManagerResourceRequester> requester)
      : d(std::make_unique<PresenceMonitorAgentImpl>())
  {
    d->config = config;
    d->requester = std::move(requester);
  }

  PresenceMonitorAgent::~PresenceMonitorAgent() = default;
  PresenceMonitorAgent::PresenceMonitorAgent(PresenceMonitorAgent&&) noexcept = default;
  PresenceMonitorAgent& PresenceMonitorAgent::operator=(PresenceMonitorAgent&&) noexcept = default;

  /// Requests the Mavlink endpoint and registers an incoming-message listener that accounts
  /// every message by its sender's SYS_ID. @return false if the endpoint is unavailable or
  /// the listener cannot be registered.
  bool PresenceMonitorAgent::doStart()
  {
    if (d->endpoint_user == nullptr) {
      d->endpoint_user = d->requester->requestMavlinkEndpoint(d->config.mavlink_endpoint_name);
      if (d->endpoint_user == nullptr) {
        return false;
      }
    }

    // The endpoint invokes the callback on its own thread, so no separate receive thread is
    // needed. Hold the token alive for the agent's lifetime; releasing it in doStop()
    // unregisters the callback. No message type filtering: EVERY received message is counted.
    d->listener = d->endpoint_user->createListener(
        [this](const pendarlab::lib::comm::MavlinkEndpointPacket& packet) {
          d->report.note(packet.msg.sysid);
        });
    return d->listener != nullptr;
  }

  /// Releases the listener token, unregistering the callback. @return true.
  bool PresenceMonitorAgent::doStop()
  {
    // Releasing the token unregisters the listener, so no dangling callback or use-after-free
    // can occur on stop/destruction.
    d->listener.reset();
    return true;
  }

  /// No-op configuration hook; the config is fixed at construction. @return true.
  bool PresenceMonitorAgent::doConfigure(const AgentConfig& config)
  {
    return true;
  }

  /// Returns the single-line per-SYS_ID incoming-frequency report. @return the report string.
  std::string PresenceMonitorAgent::report() const
  {
    return d->report.build();
  }
} // namespace pendarlab::app::mavlink_hub::plugin
