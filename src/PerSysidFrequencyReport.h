#pragma once

#include "FrequencyCounter.h"

#include <cstdint>
#include <memory>
#include <string>

namespace pendarlab::app::mavlink_hub::plugin
{
  /** Aggregates the per-SYS_ID incoming-message frequencies of one Mavlink endpoint for the
      agent report. note() records every incoming message, keyed by the sender's MAVLink
      SYS_ID, and build() renders a single-line frequency report: a total incoming rate plus
      one rate per distinct SYS_ID that has produced traffic.

      Thread-safe: note() is called from the Mavlink endpoint's listener thread and build()
      from the report-requesting thread. The clock is injectable so unit tests can drive
      deterministic frequencies without waiting in real time. */
  class PerSysidFrequencyReport
  {
  public:
    /** Constructs an empty report (all streams at zero rate until messages are noted).
        @param clock the time source for the rate measurement; defaults to
        std::chrono::steady_clock::now(). */
    explicit PerSysidFrequencyReport(
        FrequencyCounter::Clock clock = std::chrono::steady_clock::now);
    /// Destroys the report.
    ~PerSysidFrequencyReport();
    /// Move constructor.
    PerSysidFrequencyReport(PerSysidFrequencyReport&&) noexcept;
    /// Move assignment.
    PerSysidFrequencyReport& operator=(PerSysidFrequencyReport&&) noexcept;

    /** Records one incoming message from the given sender SYS_ID. Creates a per-SYS_ID
        counter on first sight of that SYS_ID and keeps counting it thereafter. Safe to call
        from any thread. */
    void note(std::uint8_t sysid);

    /** @return the set of the total frequency followed by one frequency per distinct SYS_ID
        that has produced traffic so far, rendered as a single line. Rounding and ordering
        follow the README's report format. */
    std::string build() const;

  private:
    struct PerSysidFrequencyReportImpl;
    std::unique_ptr<PerSysidFrequencyReportImpl> d;
  };
} // namespace pendarlab::app::mavlink_hub::plugin
