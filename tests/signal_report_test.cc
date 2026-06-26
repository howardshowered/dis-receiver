// Round-trip test for the hand-rolled DIS-7 Signal PDU codec. Encodes a
// SignalReport to wire bytes, checks key header fields, then decodes and
// verifies the fields survive. No open-dis headers needed: the codec is exposed
// through the DIS-free signal_report.h interface.

#include "signal_report.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <sstream>
#include <string>

namespace dis_receiver {
namespace {

SignalReport MakeSample() {
  SignalReport report;
  report.protocol_version = kProtocolVersionDis7;
  report.site = 3;
  report.application = 4;
  report.entity = 55;
  report.radio_id = 2;
  report.encoding_scheme = 0x2014;
  report.tdl_type = 7;
  report.sample_rate = 8000;
  report.samples = 4;

  const unsigned char audio[] = {0xDE, 0xAD, 0xBE, 0xEF};
  for (std::size_t i = 0; i < sizeof(audio); ++i) {
    report.data[i] = audio[i];
  }
  report.captured_bytes = sizeof(audio);
  report.data_byte_count = sizeof(audio);
  report.data_length_bits = static_cast<std::uint16_t>(sizeof(audio) * 8);
  return report;
}

TEST(Dis7SignalTest, RoundTripRecoversFields) {
  char buffer[256];
  const unsigned int length =
      EncodeDis7Signal(MakeSample(), buffer, sizeof(buffer));
  ASSERT_GT(length, 0u);

  // Header bytes on the wire: protocol version @0, pduType @2.
  EXPECT_EQ(static_cast<unsigned char>(buffer[0]), kProtocolVersionDis7);
  EXPECT_EQ(static_cast<unsigned char>(buffer[2]), kSignalPduType);
  EXPECT_EQ(length % 4u, 0u);  // padded to a 32-bit boundary

  SignalReport out;
  ASSERT_TRUE(DecodeDis7Signal(buffer, length, &out));
  EXPECT_EQ(out.protocol_version, kProtocolVersionDis7);
  EXPECT_EQ(out.site, 3);
  EXPECT_EQ(out.application, 4);
  EXPECT_EQ(out.entity, 55);
  EXPECT_EQ(out.radio_id, 2);
  EXPECT_EQ(out.encoding_scheme, 0x2014);
  EXPECT_EQ(out.tdl_type, 7);
  EXPECT_EQ(out.sample_rate, 8000u);
  EXPECT_EQ(out.samples, 4);
  EXPECT_EQ(out.data_length_bits, 32);
  EXPECT_EQ(out.data_byte_count, 4u);
  ASSERT_EQ(out.captured_bytes, 4u);
  EXPECT_EQ(out.data[0], 0xDE);
  EXPECT_EQ(out.data[3], 0xEF);
}

TEST(Dis7SignalTest, RejectsTruncatedDatagram) {
  char buffer[256];
  const unsigned int length =
      EncodeDis7Signal(MakeSample(), buffer, sizeof(buffer));
  ASSERT_GT(length, 0u);

  SignalReport out;
  EXPECT_FALSE(DecodeDis7Signal(buffer, 16, &out));
}

TEST(PrintSignalReportTest, RendersKeyFields) {
  SignalReport report = MakeSample();
  std::ostringstream out;
  PrintSignalReport(report, out);
  const std::string text = out.str();

  EXPECT_NE(text.find("Signal PDU (DIS v7)"), std::string::npos);
  EXPECT_NE(text.find("3:4:55"), std::string::npos);
  EXPECT_NE(text.find("0x2014"), std::string::npos);
  EXPECT_NE(text.find("DE AD BE EF"), std::string::npos);
}

}  // namespace
}  // namespace dis_receiver
