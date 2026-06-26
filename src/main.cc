// Small DIS receiver: listens on a UDP port for DIS PDUs and unmarshals DIS-7
// Entity State PDUs and Signal PDUs.
//
// Usage:  dis_receiver [port]      (default port 3000)
//
// This translation unit intentionally includes no open-dis headers; all DIS
// decoding lives behind dis_receiver::DecodeDis7EntityState /
// DecodeDis7Signal.

#include "entity_state_report.h"
#include "signal_report.h"

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
using socklen_t = int;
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

volatile std::sig_atomic_t g_running = 1;

void HandleSignal(int /*signal*/) { g_running = 0; }

}  // namespace

int main(int argc, char** argv) {
  const unsigned short port =
      (argc > 1) ? static_cast<unsigned short>(std::atoi(argv[1])) : 3000;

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

  // Allow quick rebinding and reception of broadcast traffic; DIS is commonly
  // carried as UDP broadcast.
  int yes = 1;
  setsockopt(sock, SOL_SOCKET, SO_REUSEADDR,
             reinterpret_cast<const char*>(&yes), sizeof(yes));
  setsockopt(sock, SOL_SOCKET, SO_BROADCAST,
             reinterpret_cast<const char*>(&yes), sizeof(yes));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(port);

  if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
    std::cerr << "Failed to bind UDP port " << port << "\n";
    CloseSocket(sock);
    return 1;
  }

  std::signal(SIGINT, HandleSignal);
  std::cout << "Listening for DIS PDUs on UDP port " << port
            << " (Ctrl+C to quit)...\n"
            << std::flush;

  char buffer[8192];
  while (g_running) {
    sockaddr_in from{};
    socklen_t from_len = sizeof(from);
    int received = recvfrom(sock, buffer, sizeof(buffer), 0,
                            reinterpret_cast<sockaddr*>(&from), &from_len);
    if (received <= 0) {
      if (!g_running) {
        break;
      }
      continue;
    }

    const unsigned int length = static_cast<unsigned int>(received);
    if (length < dis_receiver::kPduHeaderSize) {
      continue;  // Too short to be a PDU header.
    }

    const auto pdu_type = static_cast<std::uint8_t>(buffer[2]);
    if (pdu_type == dis_receiver::kEntityStatePduType) {
      dis_receiver::EntityStateReport report;
      if (dis_receiver::DecodeDis7EntityState(buffer, length, &report)) {
        dis_receiver::PrintEntityStateReport(report, std::cout);
      }
    } else if (pdu_type == dis_receiver::kSignalPduType) {
      dis_receiver::SignalReport report;
      if (dis_receiver::DecodeDis7Signal(buffer, length, &report)) {
        dis_receiver::PrintSignalReport(report, std::cout);
      }
    }
    // Other PDU types are ignored.
  }

  std::cout << "\nShutting down.\n";
  CloseSocket(sock);
#if defined(_WIN32)
  WSACleanup();
#endif
  return 0;
}
