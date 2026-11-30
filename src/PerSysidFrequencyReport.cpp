#include "PerSysidFrequencyReport.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pendarlab::app::mavlink_hub::plugin
{
  namespace
  {
    /// Rounds a Hz rate to the nearest integer. @param hz the measured rate. @return the
    /// nearest whole number of Hz.
    std::int64_t roundHz(double hz)
    {
      return static_cast<std::int64_t>(std::llround(hz));
    }
  } // namespace

  struct PerSysidFrequencyReport::PerSysidFrequencyReportImpl
  {
    explicit PerSysidFrequencyReportImpl(FrequencyCounter::Clock clock_)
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
  PerSysidFrequencyReport::PerSysidFrequencyReport(FrequencyCounter::Clock clock)
      : d(std::make_unique<PerSysidFrequencyReportImpl>(std::move(clock)))
  {
  }

  /// Destroys the report.
  PerSysidFrequencyReport::~PerSysidFrequencyReport() = default;

  PerSysidFrequencyReport::PerSysidFrequencyReport(PerSysidFrequencyReport&&) noexcept = default;
  PerSysidFrequencyReport& PerSysidFrequencyReport::operator=(PerSysidFrequencyReport&&) noexcept = default;

  /// Records one incoming message from the given sender SYS_ID on both the total and the
  /// per-SYS_ID counter (creating the latter on first sight).
  void PerSysidFrequencyReport::note(std::uint8_t sysid)
  {
    std::lock_guard<std::mutex> lock(d->mtx);
    auto [it, inserted] = d->per_sysid.emplace(sysid, FrequencyCounter(d->clock));
    (void)inserted;
    it->second.note();
    d->total.note();
  }

  /// Renders the single-line report: `total=<hz>|sysid <id>=<hz>|...` with integer Hz values
  /// and SYS_IDs listed in ascending order. SYS_IDs with no measurable span read 0.
  std::string PerSysidFrequencyReport::build() const
  {
    std::lock_guard<std::mutex> lock(d->mtx);

    std::vector<std::uint8_t> sysids;
    sysids.reserve(d->per_sysid.size());
    for (const auto& [sysid, counter] : d->per_sysid) {
      sysids.push_back(sysid);
    }
    std::sort(sysids.begin(), sysids.end());

    std::string text = "total=" + std::to_string(roundHz(d->total.frequency()));
    for (const std::uint8_t sysid : sysids) {
      text += "|sysid " + std::to_string(sysid) + "=" +
              std::to_string(roundHz(d->per_sysid.at(sysid).frequency()));
    }
    return text;
  }
} // namespace pendarlab::app::mavlink_hub::plugin
