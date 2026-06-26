#include "entity_state_report.h"

#include <iomanip>
#include <ostream>
#include <string>

namespace dis_receiver {

std::string TrimMarking(const char* characters, std::size_t length) {
  if (characters == nullptr) {
    return std::string();
  }
  std::string result(characters, length);
  if (std::string::size_type nul = result.find('\0');
      nul != std::string::npos) {
    result.resize(nul);
  }
  while (!result.empty() && result.back() == ' ') {
    result.pop_back();
  }
  return result;
}

void PrintEntityStateReport(const EntityStateReport& report,
                            std::ostream& out) {
  out << "----- Entity State PDU (DIS v"
      << static_cast<int>(report.protocol_version) << ") -----\n";
  out << "  Entity ID      : " << report.site << ":" << report.application
      << ":" << report.entity << "\n";
  out << "  Marking        : \"" << report.marking << "\"\n";
  out << "  Force ID       : " << static_cast<int>(report.force_id) << "\n";
  out << "  Entity Type    : " << static_cast<int>(report.kind) << "."
      << static_cast<int>(report.domain) << "." << report.country << "."
      << static_cast<int>(report.category) << "."
      << static_cast<int>(report.subcategory) << "."
      << static_cast<int>(report.specific) << "."
      << static_cast<int>(report.extra) << "\n";

  std::streamsize old_precision = out.precision();
  std::ios_base::fmtflags old_flags = out.flags();
  out << std::fixed << std::setprecision(2);
  out << "  Location (m)   : x=" << report.location_x
      << " y=" << report.location_y << " z=" << report.location_z << "\n";
  out << "  Velocity (m/s) : x=" << report.velocity_x
      << " y=" << report.velocity_y << " z=" << report.velocity_z << "\n";
  out << "  Orientation    : psi=" << report.psi << " theta=" << report.theta
      << " phi=" << report.phi << "\n";
  out.flags(old_flags);
  out.precision(old_precision);

  out << "  Timestamp      : " << report.timestamp << "\n";
  out.flush();
}

}  // namespace dis_receiver
