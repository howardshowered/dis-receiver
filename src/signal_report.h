#ifndef DIS_RECEIVER_SIGNAL_REPORT_H_
#define DIS_RECEIVER_SIGNAL_REPORT_H_

#include <cstddef>
#include <cstdint>
#include <ostream>

#include "pdu_common.h"

namespace dis_receiver {

// A plain-old-data snapshot of a DIS Signal PDU (IEEE 1278.1 type 26). Like
// EntityStateReport it contains no open-dis types, so the socket code and tests
// stay free of DIS headers.
struct SignalReport {
  // Up to this many leading signal-data bytes are captured for display/tests.
  static constexpr std::size_t kMaxDataBytes = 64;

  std::uint8_t protocol_version = 0;

  // Radio reference ID (the transmitting radio's entity) and radio number.
  std::uint16_t site = 0;
  std::uint16_t application = 0;
  std::uint16_t entity = 0;
  std::uint16_t radio_id = 0;

  std::uint16_t encoding_scheme = 0;
  std::uint16_t tdl_type = 0;
  std::uint32_t sample_rate = 0;
  std::uint16_t data_length_bits = 0;  // value of the dataLength field (bits)
  std::uint16_t samples = 0;

  std::uint32_t data_byte_count = 0;   // signal-data bytes carried on the wire
  std::size_t captured_bytes = 0;      // how many of those are stored in data[]
  std::uint8_t data[kMaxDataBytes] = {};
};

// Writes a human-readable rendering of the report to out.
void PrintSignalReport(const SignalReport& report, std::ostream& out);

// Decodes a datagram known to carry a DIS-7 Signal PDU. Returns true and fills
// *report on success, false if the bytes are not a well-formed Signal PDU.
// open-dis-cpp ships no SignalPdu class, so this is parsed field-by-field with
// DIS::DataStream in dis7_signal.cc.
bool DecodeDis7Signal(const char* data, unsigned int length,
                      SignalReport* report);

// Marshals report into a DIS-7 Signal PDU written to buffer (of capacity
// bytes). Returns the number of bytes written, or 0 on failure. Used by the
// test sender; implemented alongside the decoder.
unsigned int EncodeDis7Signal(const SignalReport& report, char* buffer,
                              unsigned int capacity);

}  // namespace dis_receiver

#endif  // DIS_RECEIVER_SIGNAL_REPORT_H_
