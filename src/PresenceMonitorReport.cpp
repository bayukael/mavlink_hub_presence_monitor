#include "PresenceMonitorReport.h"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pendarlab::app::mavlink_hub::plugin
{
  struct PresenceMonitorReport::PresenceMonitorReportImpl
  {
    explicit PresenceMonitorReportImpl(FrequencyCounter::Clock clock_)
        : clock(std::move(clock_)), total(clock)
    {
    }

    /// Guarded by mtx: protects map structure and gives a stable snapshot across build().
    mutable std::mutex mtx;
    FrequencyCounter::Clock clock;
    /// One counter per distinct sender SYS_ID seen so far.
    std::unordered_map<std::uint8_t, FrequencyCounter> per_sysid;
    /// Counter over all received messages regardless of SYS_ID.
    FrequencyCounter total;
  };

  /// Constructs an empty report over the given time source. @param clock the time source.
  PresenceMonitorReport::PresenceMonitorReport(FrequencyCounter::Clock clock)
      : d(std::make_unique<PresenceMonitorReportImpl>(std::move(clock)))
  {
  }

  /// Destroys the report.
  PresenceMonitorReport::~PresenceMonitorReport() = default;

  PresenceMonitorReport::PresenceMonitorReport(PresenceMonitorReport&&) noexcept = default;
  PresenceMonitorReport& PresenceMonitorReport::operator=(PresenceMonitorReport&&) noexcept = default;

  /// Records one incoming message from the given sender SYS_ID on both the total and the
  /// per-SYS_ID counter (creating the latter on first sight).
  void PresenceMonitorReport::note(std::uint8_t sysid)
  {
    std::lock_guard<std::mutex> lock(d->mtx);
    auto [it, inserted] = d->per_sysid.emplace(sysid, FrequencyCounter(d->clock));
    (void)inserted;
    it->second.note();
    d->total.note();
  }

  /// Renders the single-line report: `|all=<hz>|<sysid>:<hz>|...|` with each rate given to one
  /// decimal place and SYS_IDs listed in ascending order. SYS_IDs with no measurable span
  /// read 0.0. The line ends with a `|` separator.
  std::string PresenceMonitorReport::build() const
  {
    std::lock_guard<std::mutex> lock(d->mtx);

    std::vector<std::uint8_t> sysids;
    sysids.reserve(d->per_sysid.size());
    for (const auto& [sysid, counter] : d->per_sysid) {
      sysids.push_back(sysid);
    }
    std::sort(sysids.begin(), sysids.end());

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1);
    ss << "|all:" << d->total.frequency();
    for (const std::uint8_t sysid : sysids) {
      ss << "|" << static_cast<unsigned int>(sysid) << ":" << d->per_sysid.at(sysid).frequency();
    }
    ss << "|";
    return ss.str();
  }
} // namespace pendarlab::app::mavlink_hub::plugin
