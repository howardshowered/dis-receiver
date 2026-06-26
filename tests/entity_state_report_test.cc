#include "entity_state_report.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <sstream>
#include <string>

namespace dis_receiver {
namespace {

TEST(TrimMarkingTest, StopsAtFirstNul) {
  const char marking[kMarkingFieldSize] = {'T', 'A', 'N', 'K', '-', '0',
                                           '1', '\0', 'x', 'x', 'x'};
  EXPECT_EQ(TrimMarking(marking, kMarkingFieldSize), "TANK-01");
}

TEST(TrimMarkingTest, StripsTrailingSpaces) {
  const char marking[kMarkingFieldSize] = {'J', 'E', 'E', 'P', ' ', ' ',
                                           ' ', ' ', ' ', ' ', ' '};
  EXPECT_EQ(TrimMarking(marking, kMarkingFieldSize), "JEEP");
}

TEST(TrimMarkingTest, HandlesNullPointer) {
  EXPECT_EQ(TrimMarking(nullptr, kMarkingFieldSize), "");
}

TEST(TrimMarkingTest, KeepsFullWidthMarking) {
  const char marking[kMarkingFieldSize] = {'A', 'B', 'C', 'D', 'E', 'F',
                                           'G', 'H', 'I', 'J', 'K'};
  EXPECT_EQ(TrimMarking(marking, kMarkingFieldSize), "ABCDEFGHIJK");
}

TEST(PrintEntityStateReportTest, RendersKeyFields) {
  EntityStateReport report;
  report.protocol_version = 7;
  report.site = 1;
  report.application = 2;
  report.entity = 42;
  report.force_id = 1;
  std::snprintf(report.marking, sizeof(report.marking), "%s", "TANK-01");
  report.kind = 1;
  report.domain = 1;
  report.country = 225;
  report.location_x = 100.5;

  std::ostringstream out;
  PrintEntityStateReport(report, out);
  const std::string text = out.str();

  EXPECT_NE(text.find("DIS v7"), std::string::npos);
  EXPECT_NE(text.find("1:2:42"), std::string::npos);
  EXPECT_NE(text.find("TANK-01"), std::string::npos);
  EXPECT_NE(text.find("1.1.225"), std::string::npos);
  EXPECT_NE(text.find("100.50"), std::string::npos);
}

}  // namespace
}  // namespace dis_receiver
