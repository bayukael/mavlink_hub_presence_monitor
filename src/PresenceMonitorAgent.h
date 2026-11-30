#pragma once

#include <mavlink_hub_sdk/agent/Agent.h>
#include <mavlink_hub_sdk/manager_resource_requester/IManagerResourceRequester.h>

#include "PerSysidFrequencyReport.h"
#include "PresenceMonitorConfig.h"

#include <memory>

namespace pendarlab::app::mavlink_hub::plugin
{
  using namespace pendarlab::sdk::mavlink_hub;

  /** The presence monitor agent. Connects to a single Mavlink endpoint, registers a listener
      that accounts EVERY incoming MAVLink message grouped by the sender's SYS_ID, and reports
      the incoming message frequency per SYS_ID (plus a total) via the SDK Agent report(). */
  class PresenceMonitorAgent : public Agent
  {
  public:
    /** Constructs the agent, storing the config and requester. @param config the agent
        configuration. @param requester used to obtain the Mavlink endpoint at start time. */
    PresenceMonitorAgent(const PresenceMonitorConfig& config,
                         std::unique_ptr<IManagerResourceRequester> requester);
    /// Destroys the agent, stopping all background activity.
    virtual ~PresenceMonitorAgent();
    /// Move constructor (the impl is a unique_ptr).
    PresenceMonitorAgent(PresenceMonitorAgent&&) noexcept;
    /// Move assignment (the impl is a unique_ptr).
    PresenceMonitorAgent& operator=(PresenceMonitorAgent&&) noexcept;

    /** Returns the single-line per-SYS_ID incoming-frequency report. Overrides the SDK Agent
        report. @return the report string. */
    std::string report() const override;

  protected:
    /// Requests the Mavlink endpoint and registers the incoming-message listener.
    virtual bool doStart() override;
    /// Unregisters the listener.
    virtual bool doStop() override;
    /// No-op configuration hook; configuration is fixed at construction.
    virtual bool doConfigure(const AgentConfig& config) override;

  private:
    struct PresenceMonitorAgentImpl;
    std::unique_ptr<PresenceMonitorAgentImpl> d;
  };
} // namespace pendarlab::app::mavlink_hub::plugin
