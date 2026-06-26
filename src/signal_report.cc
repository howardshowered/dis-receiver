#include "signal_report.h"

#include <cstdio>
#include <ostream>

namespace dis_receiver {

void PrintSignalReport(const SignalReport& report, std::ostream& out) {
  out << "----- Signal PDU (DIS v"
      << static_cast<int>(report.protocol_version) << ") -----\n";
  out << "  Radio Ref ID   : " << report.site << ":" << report.application
      << ":" << report.entity << "\n";
  out << "  Radio ID       : " << report.radio_id << "\n";

  char encoding[16];
  std::snprintf(encoding, sizeof(encoding), "0x%04X", report.encoding_scheme);
  out << "  Encoding Scheme: " << encoding << "\n";
  out << "  TDL Type       : " << report.tdl_type << "\n";
  out << "  Sample Rate    : " << report.sample_rate << " Hz\n";
  out << "  Samples        : " << report.samples << "\n";
  out << "  Data Length    : " << report.data_length_bits << " bits ("
      << report.data_byte_count << " bytes)\n";

  out << "  Data           :";
  for (std::size_t i = 0; i < report.captured_bytes; ++i) {
    char byte[4];
    std::snprintf(byte, sizeof(byte), " %02X", report.data[i]);
    out << byte;
  }
  if (report.data_byte_count > report.captured_bytes) {
    out << " ...";
  }
  out << "\n";
  out.flush();
}

}  // namespace dis_receiver
