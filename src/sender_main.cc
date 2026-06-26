// Small UDP test sender for dis_receiver. Builds sample DIS-7 PDUs with the
// open-dis-backed encoders and sends them to the receiver over UDP loopback.
//
// Usage:  dis_sender [port] [es|signal|both]    (defaults: 3000 both)
//
// Like main.cc, this translation unit includes no open-dis headers; encoding
// lives behind dis_receiver::EncodeDis7EntityState / EncodeDis7Signal.

#include "entity_state_report.h"
#include "signal_report.h"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
static int CloseSocket(SOCKET s) { return closesocket(s); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SOCKET = int;
static constexpr SOCKET INVALID_SOCKET = -1;
static int CloseSocket(SOCKET s) { return ::close(s); }
#endif

namespace {

dis_receiver::EntityStateReport MakeEntityStateSample() {
  dis_receiver::EntityStateReport report;
  report.protocol_version = dis_receiver::kProtocolVersionDis7;
  report.site = 1;
  report.application = 1;
  report.entity = 42;
  report.force_id = 1;
  std::snprintf(report.marking, sizeof(report.marking), "%s", "JET-7");
  report.kind = 1;
  report.domain = 1;
  report.country = 225;  // USA
  report.category = 1;
  report.location_x = 4379820.0;
  report.location_y = 110480.0;
  report.location_z = 4842690.0;
  report.velocity_x = 12.0f;
  report.psi = 0.1f;
  report.theta = 0.2f;
  report.phi = 0.3f;
  report.timestamp = 0;
  return report;
}

dis_receiver::SignalReport MakeSignalSample() {
  dis_receiver::SignalReport report;
  report.protocol_version = dis_receiver::kProtocolVersionDis7;
  report.site = 1;
  report.application = 1;
  report.entity = 42;
  report.radio_id = 1;
  report.encoding_scheme = 0x2014;  // class: encoded audio, type: 8-bit mu-law
  report.tdl_type = 0;
  report.sample_rate = 8000;
  report.samples = 8;

  const unsigned char audio[] = {0x10, 0x20, 0x30, 0x40,
                                 0x50, 0x60, 0x70, 0x80};
  for (std::size_t i = 0; i < sizeof(audio); ++i) {
    report.data[i] = audio[i];
  }
  report.captured_bytes = sizeof(audio);
  report.data_byte_count = sizeof(audio);
  report.data_length_bits = static_cast<std::uint16_t>(sizeof(audio) * 8);
  return report;
}

bool SendDatagram(SOCKET sock, const sockaddr_in& dest, const char* buffer,
                  unsigned int length, const char* label) {
  if (length == 0) {
    std::cerr << "Failed to encode " << label << " PDU\n";
    return false;
  }
  const int sent =
      sendto(sock, buffer, static_cast<int>(length), 0,
             reinterpret_cast<const sockaddr*>(&dest), sizeof(dest));
  if (sent < 0) {
    std::cerr << "sendto failed for " << label << " PDU\n";
    return false;
  }
  std::cout << "Sent " << label << " PDU (" << length << " bytes)\n";
  return true;
}

bool SendEntityState(SOCKET sock, const sockaddr_in& dest) {
  char buffer[1024];
  const unsigned int length = dis_receiver::EncodeDis7EntityState(
      MakeEntityStateSample(), buffer, sizeof(buffer));
  return SendDatagram(sock, dest, buffer, length, "DIS-7 Entity State");
}

bool SendSignal(SOCKET sock, const sockaddr_in& dest) {
  char buffer[1024];
  const unsigned int length =
      dis_receiver::EncodeDis7Signal(MakeSignalSample(), buffer, sizeof(buffer));
  return SendDatagram(sock, dest, buffer, length, "DIS-7 Signal");
}

}  // namespace

int main(int argc, char** argv) {
  const unsigned short port =
      (argc > 1) ? static_cast<unsigned short>(std::atoi(argv[1])) : 3000;
  const std::string which = (argc > 2) ? argv[2] : "both";

#if defined(_WIN32)
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    std::cerr << "WSAStartup failed\n";
    return 1;
  }
#endif

  SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock == INVALID_SOCKET) {
    std::cerr << "Failed to create socket\n";
    return 1;
  }

  sockaddr_in dest{};
  dest.sin_family = AF_INET;
  dest.sin_port = htons(port);
  dest.sin_addr.s_addr = inet_addr("127.0.0.1");

  std::cout << "Sending to 127.0.0.1:" << port << "\n";
  bool ok = true;
  if (which == "es") {
    ok = SendEntityState(sock, dest);
  } else if (which == "signal") {
    ok = SendSignal(sock, dest);
  } else {
    ok = SendEntityState(sock, dest);
    ok = SendSignal(sock, dest) && ok;
  }

  CloseSocket(sock);
#if defined(_WIN32)
  WSACleanup();
#endif
  return ok ? 0 : 1;
}
