// Round-trip test: build a DIS-7 Entity State PDU with open-dis, marshal it to
// bytes, then verify DecodeDis7EntityState recovers the fields.

#include "entity_state_report.h"

#include <dis7/EntityStatePdu.h>
#include <dis7/utils/DataStream.h>
#include <dis7/utils/Endian.h>

#include <gtest/gtest.h>

#include <vector>

namespace dis_receiver {
namespace {

std::vector<char> Marshal(const DIS::EntityStatePdu& pdu) {
  DIS::DataStream stream(DIS::BIG);
  pdu.marshal(stream);
  std::vector<char> bytes(stream.size());
  for (std::size_t i = 0; i < stream.size(); ++i) {
    bytes[i] = stream[i];
  }
  return bytes;
}

DIS::EntityStatePdu MakeSamplePdu() {
  DIS::EntityStatePdu pdu;
  pdu.setProtocolVersion(kProtocolVersionDis7);
  pdu.getEntityID().getSimulationAddress().setSite(7);
  pdu.getEntityID().getSimulationAddress().setApplication(8);
  pdu.getEntityID().setEntityNumber(99);
  pdu.setForceId(2);

  const char marking[kMarkingFieldSize] = {'J', 'E', 'T', '-', '7', '\0',
                                           '\0', '\0', '\0', '\0', '\0'};
  pdu.getMarking().setCharacters(marking);

  pdu.getEntityType().setEntityKind(1);
  pdu.getEntityType().setDomain(2);
  pdu.getEntityType().setCountry(225);
  pdu.getEntityType().setCategory(3);

  pdu.getEntityLocation().setX(1000.0);
  pdu.getEntityLocation().setY(2000.0);
  pdu.getEntityLocation().setZ(3000.0);
  pdu.getEntityLinearVelocity().setZ(-9.5f);
  pdu.getEntityOrientation().setTheta(1.25f);
  pdu.setTimestamp(987654u);
  return pdu;
}

TEST(Dis7DecoderTest, RoundTripRecoversFields) {
  const std::vector<char> bytes = Marshal(MakeSamplePdu());

  EntityStateReport report;
  ASSERT_TRUE(
      DecodeDis7EntityState(bytes.data(),
                            static_cast<unsigned int>(bytes.size()), &report));

  EXPECT_EQ(report.protocol_version, kProtocolVersionDis7);
  EXPECT_EQ(report.site, 7);
  EXPECT_EQ(report.application, 8);
  EXPECT_EQ(report.entity, 99);
  EXPECT_EQ(report.force_id, 2);
  EXPECT_STREQ(report.marking, "JET-7");
  EXPECT_EQ(report.domain, 2);
  EXPECT_EQ(report.country, 225);
  EXPECT_DOUBLE_EQ(report.location_z, 3000.0);
  EXPECT_FLOAT_EQ(report.velocity_z, -9.5f);
  EXPECT_FLOAT_EQ(report.theta, 1.25f);
  EXPECT_EQ(report.timestamp, 987654u);
}

TEST(Dis7DecoderTest, RejectsTruncatedDatagram) {
  const std::vector<char> bytes = Marshal(MakeSamplePdu());
  EntityStateReport report;
  EXPECT_FALSE(DecodeDis7EntityState(bytes.data(), 12, &report));
}

}  // namespace
}  // namespace dis_receiver
