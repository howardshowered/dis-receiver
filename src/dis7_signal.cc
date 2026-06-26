// DIS-7 Signal PDU (IEEE 1278.1 type 26) decode/encode.
//
// open-dis-cpp's dis7 tree provides no SignalPdu class, so we parse and build
// the PDU field-by-field with DIS::DataStream (which still gives us the
// library's big-endian primitive marshalling). Wire layout (IEEE 1278.1):
//
//   PDU header                12 bytes
//   radio reference ID         6 bytes  (site, application, entity)
//   radio number               2 bytes
//   encoding scheme            2 bytes
//   TDL type                   2 bytes
//   sample rate                4 bytes
//   data length (bits)         2 bytes
//   samples                    2 bytes
//   data                       dataLength bits, padded to a 32-bit boundary

#include "signal_report.h"

#include <dis7/utils/DataStream.h>
#include <dis7/utils/Endian.h>

#include <algorithm>

namespace dis_receiver {

namespace {
// Fixed bytes preceding the variable-length signal data.
constexpr unsigned int kSignalFixedSize = 32;
}  // namespace

bool DecodeDis7Signal(const char* data, unsigned int length,
                      SignalReport* report) {
  if (data == nullptr || report == nullptr) {
    return false;
  }
  if (length < kSignalFixedSize) {
    return false;
  }

  // DIS encodes PDUs in big-endian (network) byte order on the wire.
  DIS::DataStream stream(data, length, DIS::BIG);

  // Read the 12-byte PDU header. Only protocolVersion and pduType are kept; the
  // rest are consumed solely to advance the stream cursor.
  unsigned char protocol_version = 0;
  unsigned char pdu_type = 0;
  unsigned char skip8 = 0;
  unsigned short skip16 = 0;
  unsigned int skip32 = 0;
  stream >> protocol_version;  // protocolVersion
  stream >> skip8;             // exerciseID
  stream >> pdu_type;          // pduType
  stream >> skip8;             // protocolFamily
  stream >> skip32;            // timestamp
  stream >> skip16;            // length
  stream >> skip8;             // pduStatus
  stream >> skip8;             // padding
  if (pdu_type != kSignalPduType) {
    return false;
  }

  unsigned short site = 0;
  unsigned short application = 0;
  unsigned short entity = 0;
  unsigned short radio_id = 0;
  stream >> site;
  stream >> application;
  stream >> entity;
  stream >> radio_id;

  unsigned short encoding_scheme = 0;
  unsigned short tdl_type = 0;
  unsigned int sample_rate = 0;
  unsigned short data_length_bits = 0;
  unsigned short samples = 0;
  stream >> encoding_scheme;
  stream >> tdl_type;
  stream >> sample_rate;
  stream >> data_length_bits;
  stream >> samples;

  *report = SignalReport{};
  report->protocol_version = protocol_version;
  report->site = site;
  report->application = application;
  report->entity = entity;
  report->radio_id = radio_id;
  report->encoding_scheme = encoding_scheme;
  report->tdl_type = tdl_type;
  report->sample_rate = sample_rate;
  report->data_length_bits = data_length_bits;
  report->samples = samples;

  const unsigned int available = length - kSignalFixedSize;
  unsigned int data_bytes =
      (static_cast<unsigned int>(data_length_bits) + 7u) / 8u;
  if (data_bytes > available) {
    data_bytes = available;  // Datagram shorter than the field claims.
  }
  report->data_byte_count = data_bytes;

  const std::size_t capture =
      std::min<std::size_t>(data_bytes, SignalReport::kMaxDataBytes);
  for (std::size_t i = 0; i < capture; ++i) {
    report->data[i] = static_cast<unsigned char>(data[kSignalFixedSize + i]);
  }
  report->captured_bytes = capture;
  return true;
}

unsigned int EncodeDis7Signal(const SignalReport& report, char* buffer,
                              unsigned int capacity) {
  if (buffer == nullptr) {
    return 0;
  }

  const unsigned int write_bytes = std::min<unsigned int>(
      report.data_byte_count, static_cast<unsigned int>(report.captured_bytes));
  const unsigned int total = kSignalFixedSize + write_bytes;
  const unsigned int padded = (total + 3u) & ~3u;  // 32-bit boundary

  DIS::DataStream stream(DIS::BIG);

  unsigned char byte = report.protocol_version;
  stream << byte;
  byte = 1;  // exercise ID
  stream << byte;
  byte = kSignalPduType;
  stream << byte;
  byte = 4;  // radio communications protocol family
  stream << byte;
  unsigned int timestamp = 0;
  stream << timestamp;
  unsigned short pdu_length = static_cast<unsigned short>(padded);
  stream << pdu_length;
  byte = 0;  // pdu status
  stream << byte;
  byte = 0;  // padding
  stream << byte;

  unsigned short word = report.site;
  stream << word;
  word = report.application;
  stream << word;
  word = report.entity;
  stream << word;
  word = report.radio_id;
  stream << word;
  word = report.encoding_scheme;
  stream << word;
  word = report.tdl_type;
  stream << word;
  unsigned int sample_rate = report.sample_rate;
  stream << sample_rate;
  word = report.data_length_bits;
  stream << word;
  word = report.samples;
  stream << word;

  for (unsigned int i = 0; i < write_bytes; ++i) {
    byte = report.data[i];
    stream << byte;
  }
  while (stream.size() % 4 != 0) {  // pad to a 32-bit boundary
    byte = 0;
    stream << byte;
  }

  if (stream.size() > capacity) {
    return 0;
  }
  for (std::size_t i = 0; i < stream.size(); ++i) {
    buffer[i] = stream[i];
  }
  return static_cast<unsigned int>(stream.size());
}

}  // namespace dis_receiver
