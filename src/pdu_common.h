#ifndef DIS_RECEIVER_PDU_COMMON_H_
#define DIS_RECEIVER_PDU_COMMON_H_

#include <cstdint>

namespace dis_receiver {

// IEEE 1278.1 protocolVersion field value (byte 0 of every PDU header).
inline constexpr std::uint8_t kProtocolVersionDis7 = 7;  // IEEE 1278.1-2012

// Number of bytes in the common PDU header (protocol version .. padding).
inline constexpr unsigned int kPduHeaderSize = 12;

// IEEE 1278.1 pduType field values (byte 2 of the PDU header).
inline constexpr std::uint8_t kEntityStatePduType = 1;
inline constexpr std::uint8_t kSignalPduType = 26;

}  // namespace dis_receiver

#endif  // DIS_RECEIVER_PDU_COMMON_H_
