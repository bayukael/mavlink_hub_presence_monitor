#include "PresenceMonitorAgent.h"
#include "PresenceMonitorConfig.h"

#include <gtest/gtest.h>
#include <mavlink_endpoint/MavlinkEndpointPacket.h>
#include <mavlink_endpoint/MavlinkEndpointToken.h>
#include <mavlink_hub_sdk/manager_resource_requester/IManagerResourceRequester.h>
#include <mavlink_hub_sdk/mavlink_endpoint_user/IMavlinkEndpointUser.h>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace pendarlab::app::mavlink_hub::plugin;
using pendarlab::sdk::mavlink_hub::IManagerResourceRequester;
using pendarlab::sdk::mavlink_hub::IMavlinkEndpointUser;

namespace
{
  /// A controllable endpoint user: stores the listener callback registered by the agent so a
  /// test can feed it incoming packets, and returns a real (inert) listener token on
  /// registration. The token/packet types are fully qualified because IMavlinkEndpointUser
  /// declares private aliases of the same names that would shadow them inside the mock.
  class MockEndpointUser : public IMavlinkEndpointUser
  {
  public:
    std::function<void(const pendarlab::lib::comm::MavlinkEndpointPacket&)> callback;

    std::unique_ptr<pendarlab::lib::comm::MavlinkEndpointToken> createListener(
        std::function<void(const pendarlab::lib::comm::MavlinkEndpointPacket&)> listener_cb) override
    {
      callback = std::move(listener_cb);
      // An empty weak_ptr yields a valid, inert token: its destructor/release safely no-ops.
      return pendarlab::lib::comm::MavlinkEndpointToken::create({});
    }
    std::optional<int> getNumOfListener() override { return 1; }
    std::optional<int> writeMessage(const mavlink_message_t&) override { return 1; }
    std::optional<pendarlab::lib::comm::MavlinkEndpointState> getState() override { return std::nullopt; }
  };

  /// A requester that hands out a fixed mock endpoint user.
  class MockRequester : public IManagerResourceRequester
  {
  public:
    explicit MockRequester(std::unique_ptr<IMavlinkEndpointUser> user) : user_(std::move(user)) {}
    std::unique_ptr<IMavlinkEndpointUser> requestMavlinkEndpoint(const std::string&) override
    {
      return std::move(user_);
    }
    std::vector<std::string> getMavlinkEndpointList() override { return {}; }

  private:
    std::unique_ptr<IMavlinkEndpointUser> user_;
  };

  /// Builds a config naming the endpoint the agent should listen on.
  PresenceMonitorConfig makeConfig()
  {
    PresenceMonitorConfig config;
    config.mavlink_endpoint_name = "pixhawk_serial";
    return config;
  }

  /// Builds an incoming packet whose decoded message has the given sender SYS_ID.
  pendarlab::lib::comm::MavlinkEndpointPacket makePacket(std::uint8_t sysid)
  {
    pendarlab::lib::comm::MavlinkEndpointPacket packet{};
    packet.msg.sysid = sysid;
    return packet;
  }
} // namespace

TEST(PresenceMonitorAgentListener, StartWiresAListenerOnTheRequestedEndpoint)
{
  auto endpoint_user = std::make_unique<MockEndpointUser>();
  MockEndpointUser* user_ptr = endpoint_user.get();
  auto requester = std::make_unique<MockRequester>(std::move(endpoint_user));

  PresenceMonitorAgent agent(makeConfig(), std::move(requester));
  EXPECT_EQ(agent.start(), true);
  // The agent must have requested the endpoint and registered a listener callback on it.
  EXPECT_EQ(user_ptr->callback == nullptr, false);
  EXPECT_EQ(agent.stop(), true);
}

TEST(PresenceMonitorAgentListener, CountsEveryMessageBySenderSysid)
{
  auto endpoint_user = std::make_unique<MockEndpointUser>();
  MockEndpointUser* user_ptr = endpoint_user.get();
  auto requester = std::make_unique<MockRequester>(std::move(endpoint_user));

  PresenceMonitorAgent agent(makeConfig(), std::move(requester));
  ASSERT_EQ(agent.start(), true);
  ASSERT_EQ(user_ptr->callback == nullptr, false);

  // Feed the listener a mix of HEARTBEAT (id 0) and other message types from two SYS_IDs.
  // Nothing is filtered: every message type is counted.
  auto hb1 = makePacket(1); hb1.msg.msgid = 0;            // HEARTBEAT from sysid 1
  auto stat1 = makePacket(1); stat1.msg.msgid = 147;      // SYS_STATUS from sysid 1
  auto hb42 = makePacket(42); hb42.msg.msgid = 0;         // HEARTBEAT from sysid 42

  user_ptr->callback(hb1);
  user_ptr->callback(stat1);
  user_ptr->callback(hb42);

  // All three messages are accounted and grouped by SYS_ID, so both SYS_IDs appear.
  const std::string text = agent.report();
  EXPECT_EQ(text.find("|1:") != std::string::npos, true);
  EXPECT_EQ(text.find("|42:") != std::string::npos, true);

  bool ok = agent.stop();
  EXPECT_EQ(ok, true);
}

TEST(PresenceMonitorAgentListener, StartFailsWhenTheEndpointIsUnavailable)
{
  // A requester that returns no endpoint user: doStart() must fail cleanly.
  auto requester = std::make_unique<MockRequester>(nullptr);
  PresenceMonitorAgent agent(makeConfig(), std::move(requester));
  EXPECT_EQ(agent.start(), false);
}
