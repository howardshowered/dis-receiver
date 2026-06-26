// DIS 7 (IEEE 1278.1-2012) Entity State PDU decoder/encoder. This is the only
// translation unit that includes the open-dis headers; it converts between the
// wire bytes and the DIS-free EntityStateReport. dis7 ships no IncomingMessage,
// so we (un)marshal directly with DataStream.

#include "entity_state_report.h"

#include <dis7/EntityStatePdu.h>
#include <dis7/utils/DataStream.h>
#include <dis7/utils/Endian.h>

#include <cstdio>
#include <string>

namespace dis_receiver {

bool DecodeDis7EntityState(const char* data, unsigned int length,
                           EntityStateReport* report) {
  if (data == nullptr || report == nullptr) {
    return false;
  }
  // Smallest Entity State PDU (no variable parameters).
  constexpr unsigned int kMinEntityStatePduSize = 144;
  if (length < kMinEntityStatePduSize) {
    return false;
  }

  // DIS encodes PDUs in big-endian (network) byte order on the wire.
  DIS::DataStream stream(data, length, DIS::BIG);
  DIS::EntityStatePdu pdu;
  pdu.unmarshal(stream);
  if (pdu.getPduType() != kEntityStatePduType) {
    return false;
  }

  const DIS::EntityID& id = pdu.getEntityID();
  const DIS::EntityType& type = pdu.getEntityType();
  const DIS::Vector3Double& location = pdu.getEntityLocation();
  const DIS::Vector3Float& velocity = pdu.getEntityLinearVelocity();
  // dis7 represents orientation as EulerAngles.
  const DIS::EulerAngles& orientation = pdu.getEntityOrientation();

  *report = EntityStateReport{};
  report->protocol_version = pdu.getProtocolVersion();
  report->site = id.getSimulationAddress().getSite();
  report->application = id.getSimulationAddress().getApplication();
  report->entity = id.getEntityNumber();
  report->force_id = pdu.getForceId();

  std::string marking =
      TrimMarking(pdu.getMarking().getCharacters(), kMarkingFieldSize);
  std::snprintf(report->marking, sizeof(report->marking), "%s",
                marking.c_str());

  report->kind = type.getEntityKind();
  report->domain = type.getDomain();
  report->country = type.getCountry();
  report->category = type.getCategory();
  report->subcategory = type.getSubcategory();
  report->specific = type.getSpecific();
  report->extra = type.getExtra();

  report->location_x = location.getX();
  report->location_y = location.getY();
  report->location_z = location.getZ();
  report->velocity_x = velocity.getX();
  report->velocity_y = velocity.getY();
  report->velocity_z = velocity.getZ();
  report->psi = orientation.getPsi();
  report->theta = orientation.getTheta();
  report->phi = orientation.getPhi();
  report->timestamp = pdu.getTimestamp();
  return true;
}

unsigned int EncodeDis7EntityState(const EntityStateReport& report,
                                   char* buffer, unsigned int capacity) {
  if (buffer == nullptr) {
    return 0;
  }

  DIS::EntityStatePdu pdu;
  pdu.setProtocolVersion(kProtocolVersionDis7);
  pdu.getEntityID().getSimulationAddress().setSite(report.site);
  pdu.getEntityID().getSimulationAddress().setApplication(report.application);
  pdu.getEntityID().setEntityNumber(report.entity);
  pdu.setForceId(report.force_id);

  char marking[kMarkingFieldSize] = {};
  for (std::size_t i = 0; i < kMarkingFieldSize && report.marking[i] != '\0';
       ++i) {
    marking[i] = report.marking[i];
  }
  pdu.getMarking().setCharacters(marking);

  pdu.getEntityType().setEntityKind(report.kind);
  pdu.getEntityType().setDomain(report.domain);
  pdu.getEntityType().setCountry(report.country);
  pdu.getEntityType().setCategory(report.category);
  pdu.getEntityType().setSubcategory(report.subcategory);
  pdu.getEntityType().setSpecific(report.specific);
  pdu.getEntityType().setExtra(report.extra);

  pdu.getEntityLocation().setX(report.location_x);
  pdu.getEntityLocation().setY(report.location_y);
  pdu.getEntityLocation().setZ(report.location_z);
  pdu.getEntityLinearVelocity().setX(report.velocity_x);
  pdu.getEntityLinearVelocity().setY(report.velocity_y);
  pdu.getEntityLinearVelocity().setZ(report.velocity_z);
  pdu.getEntityOrientation().setPsi(report.psi);
  pdu.getEntityOrientation().setTheta(report.theta);
  pdu.getEntityOrientation().setPhi(report.phi);
  pdu.setTimestamp(report.timestamp);

  DIS::DataStream stream(DIS::BIG);
  pdu.marshal(stream);
  if (stream.size() > capacity) {
    return 0;
  }
  for (std::size_t i = 0; i < stream.size(); ++i) {
    buffer[i] = stream[i];
  }
  return static_cast<unsigned int>(stream.size());
}

}  // namespace dis_receiver
