#include "PerSysidFrequencyReport.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

using pendarlab::app::mavlink_hub::plugin::PerSysidFrequencyReport;

namespace
{
  /// A controllable clock: tests advance() time manually instead of sleeping, so the
  /// measured rates are exact.
  class FakeClock
  {
  public:
    std::chrono::steady_clock::time_point now() const { return now_; }
    void advance(std::chrono::steady_clock::duration duration) { now_ += duration; }

  private:
    std::chrono::steady_clock::time_point now_ = std::chrono::steady_clock::now();
  };

  /// Builds a report driven by the given fake clock. @param clock the fake clock.
  PerSysidFrequencyReport makeReport(FakeClock& clock)
  {
    return PerSysidFrequencyReport([&clock]() { return clock.now(); });
  }

  /// Records one event at the current clock time, then advances. @param report the report.
  /// @param sysid the sender SYS_ID. @param clock the fake clock. @param step the time to
  /// advance after the event.
  void noteAndAdvance(PerSysidFrequencyReport& report, std::uint8_t sysid, FakeClock& clock,
                      std::chrono::steady_clock::duration step)
  {
    report.note(sysid);
    clock.advance(step);
  }
} // namespace

TEST(PerSysidFrequencyReport, ReportsZeroWithNoTraffic)
{
  FakeClock clock;
  auto report = makeReport(clock);
  // No messages have been noted, so there is no per-SYS_ID traffic and the total is zero.
  EXPECT_EQ(report.build(), "total=0");
}

TEST(PerSysidFrequencyReport, ReportsSeparateFrequencyPerDistinctSysid)
{
  FakeClock clock;
  auto report = makeReport(clock);
  // SYS_ID 1: five events 250 ms apart -> the 5-timestamp window spans 1 s -> 5 Hz.
  for (int i = 0; i < 5; i++) {
    noteAndAdvance(report, 1, clock, std::chrono::milliseconds(250));
  }
  // SYS_ID 42: five events 200 ms apart -> the window spans 0.8 s -> 6.25 Hz, rounded to 6.
  // The total's last five events are these -> total 6 Hz too.
  for (int i = 0; i < 5; i++) {
    noteAndAdvance(report, 42, clock, std::chrono::milliseconds(200));
  }
  // Each distinct SYS_ID is reported separately, keyed by its ID, plus a total.
  EXPECT_EQ(report.build(), "total=6|sysid 1=5|sysid 42=6");
}

TEST(PerSysidFrequencyReport, SingleEventSysidReportsZero)
{
  FakeClock clock;
  auto report = makeReport(clock);
  // A SYS_ID that has sent only one message has no measurable span -> 0 Hz, but is still
  // listed so its presence is visible.
  report.note(7);
  clock.advance(std::chrono::seconds(1));
  EXPECT_EQ(report.build(), "total=0|sysid 7=0");
}

TEST(PerSysidFrequencyReport, ListsSysidsInAscendingOrder)
{
  FakeClock clock;
  auto report = makeReport(clock);
  // Note SYS_ID 42 first, then SYS_ID 1: the report must still order them ascending.
  noteAndAdvance(report, 42, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 42, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 42, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 42, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 42, clock, std::chrono::milliseconds(0));
  noteAndAdvance(report, 1, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 1, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 1, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 1, clock, std::chrono::milliseconds(250));
  noteAndAdvance(report, 1, clock, std::chrono::milliseconds(0));

  EXPECT_EQ(report.build(), "total=5|sysid 1=5|sysid 42=5");
}

TEST(PerSysidFrequencyReport, RoundsFractionsToTheNearestHz)
{
  FakeClock clock;
  auto report = makeReport(clock);
  // SYS_ID 9: five events 400 ms apart -> the window spans 1.6 s -> 5/1.6 = 3.125 Hz,
  // rounded to 3.
  for (int i = 0; i < 5; i++) {
    noteAndAdvance(report, 9, clock, std::chrono::milliseconds(400));
  }
  EXPECT_EQ(report.build(), "total=3|sysid 9=3");
}

TEST(PerSysidFrequencyReport, ReadingDoesNotResetTheWindow)
{
  FakeClock clock;
  auto report = makeReport(clock);
  for (int i = 0; i < 5; i++) {
    noteAndAdvance(report, 2, clock, std::chrono::milliseconds(250));
  }
  EXPECT_EQ(report.build(), "total=5|sysid 2=5");
  // Reading the report leaves the window unchanged; the same rate is reported again.
  EXPECT_EQ(report.build(), "total=5|sysid 2=5");
}

TEST(PerSysidFrequencyReport, NoteAndBuildAreThreadSafe)
{
  // Hammer note() from several threads and build() from the main thread. The real clock is
  // used here (no shared mutable clock), so this specifically exercises the report's internal
  // locking rather than the clock itself.
  PerSysidFrequencyReport report;
  const int kNumThreads = 4;
  const int kNotesPerThread = 2000;

  std::vector<std::thread> writers;
  for (int t = 0; t < kNumThreads; t++) {
    const std::uint8_t sysid = static_cast<std::uint8_t>(t + 1);
    writers.emplace_back([&, sysid]() {
      for (int i = 0; i < kNotesPerThread; i++) {
        report.note(sysid);
      }
    });
  }

  // Read the report repeatedly while the writers are still noting.
  for (int i = 0; i < 2000; i++) {
    report.build();
  }

  for (auto& w : writers) {
    w.join();
  }

  // No crash and every distinct SYS_ID now appears in the report.
  const std::string text = report.build();
  EXPECT_NE(text.find("sysid 1="), std::string::npos);
  EXPECT_NE(text.find("sysid 2="), std::string::npos);
  EXPECT_NE(text.find("sysid 3="), std::string::npos);
  EXPECT_NE(text.find("sysid 4="), std::string::npos);
}
