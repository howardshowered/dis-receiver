#ifndef DIS_RECEIVER_ENTITY_STATE_REPORT_H_
#define DIS_RECEIVER_ENTITY_STATE_REPORT_H_

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>

#include "pdu_common.h"

namespace dis_receiver {

// Width of the EntityMarking character field on the wire.
inline constexpr std::size_t kMarkingFieldSize = 11;

// A plain-old-data snapshot of the fields we extract from an Entity State PDU.
// It deliberately contains no open-dis types, so the socket code (main.cc,
// sender_main.cc) and the unit tests can stay free of DIS headers.
struct EntityStateReport {
  std::uint8_t protocol_version = 0;

  // Entity ID (site, application, entity number).
  std::uint16_t site = 0;
  std::uint16_t application = 0;
  std::uint16_t entity = 0;

  std::uint8_t force_id = 0;
  char marking[kMarkingFieldSize + 1] = {};  // NUL-terminated, trimmed

  // Entity type (kind.domain.country.category.subcategory.specific.extra).
  std::uint8_t kind = 0;
  std::uint8_t domain = 0;
  std::uint16_t country = 0;
  std::uint8_t category = 0;
  std::uint8_t subcategory = 0;
  std::uint8_t specific = 0;
  std::uint8_t extra = 0;

  // World coordinates in meters (geocentric).
  double location_x = 0.0;
  double location_y = 0.0;
  double location_z = 0.0;

  // Linear velocity in meters/second.
  float velocity_x = 0.0f;
  float velocity_y = 0.0f;
  float velocity_z = 0.0f;

  // Euler orientation in radians.
  float psi = 0.0f;
  float theta = 0.0f;
  float phi = 0.0f;

  std::uint32_t timestamp = 0;
};

// Returns the marking characters with the trailing NUL/space padding removed.
std::string TrimMarking(const char* characters, std::size_t length);

// Writes a human-readable rendering of the report to out.
void PrintEntityStateReport(const EntityStateReport& report, std::ostream& out);

// Decodes a datagram known to carry a DIS-7 Entity State PDU. Returns true and
// fills *report on success, false if the bytes are not a well-formed Entity
// State PDU. Implemented in dis7_decoder.cc, which is the only translation unit
// that includes the open-dis headers.
bool DecodeDis7EntityState(const char* data, unsigned int length,
                           EntityStateReport* report);

// Marshals report into a DIS-7 Entity State PDU written to buffer (of capacity
// bytes). Returns the number of bytes written, or 0 on failure. Used by the
// test sender; implemented alongside the decoder.
unsigned int EncodeDis7EntityState(const EntityStateReport& report,
                                   char* buffer, unsigned int capacity);

}  // namespace dis_receiver

#endif  // DIS_RECEIVER_ENTITY_STATE_REPORT_H_
