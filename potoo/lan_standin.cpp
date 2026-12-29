// A stand-in for the room's network in tests: every call goes through one connection to the hub in
// lan_pairs.py, which passes it on with a delay.

#include <arpa/inet.h>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "potoo/lan_engine.h"

namespace {

enum Kind : uint8_t { DATAGRAM = 1, OPEN = 2, DATA = 3, CLOSE = 4, ANSWER = 5 };

struct Header {
	uint32_t length;
	uint32_t kind;
	uint32_t stream;
	uint32_t address;
	uint32_t fromPort;
	uint32_t toPort;
};

int g_hub = -1;
std::mutex g_sending;

void Send(Kind kind, uint32_t stream, uint32_t address, uint16_t fromPort, uint16_t toPort, const void *data, int32_t length) {
	const Header header{(uint32_t)length, kind, stream, address, fromPort, toPort};
	std::vector<uint8_t> message(sizeof(header) + length);
	memcpy(message.data(), &header, sizeof(header));
	if (length) {
		memcpy(&message[sizeof(header)], data, length);
	}
	std::lock_guard<std::mutex> guard(g_sending);
	for (size_t at = 0; at < message.size();) {
		const ssize_t sent = send(g_hub, &message[at], message.size() - at, MSG_NOSIGNAL);
		if (sent <= 0) {
			return;
		}
		at += sent;
	}
}

bool Read(void *data, size_t length) {
	return length == 0 || recv(g_hub, data, length, MSG_WAITALL) == (ssize_t)length;
}

void Listen() {
	Header header;
	std::vector<uint8_t> data;
	while (Read(&header, sizeof(header))) {
		data.resize(header.length);
		if (!Read(data.data(), data.size())) {
			break;
		}
		switch (header.kind) {
		case DATAGRAM:
			PotooLanDatagram(header.address, header.fromPort, header.toPort, data.data(), header.length);
			break;
		case OPEN:
			Send(ANSWER, PotooLanAccept(header.address, header.fromPort, header.toPort), header.stream, 0, 0, nullptr, 0);
			break;
		case DATA:
			if (!PotooLanReceive(header.stream, data.data(), header.length)) {
				Send(CLOSE, header.stream, 0, 0, 0, nullptr, 0);
			}
			break;
		case CLOSE:
			PotooLanClosed(header.stream);
			break;
		}
	}
	PotooLanStop();
}

struct Standin {
	Standin() {
		const char *port = getenv("POTOO_HUB");
		if (!port) {
			return;
		}
		sockaddr_in address{};
		address.sin_family = AF_INET;
		address.sin_port = htons(atoi(port));
		address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		g_hub = socket(AF_INET, SOCK_STREAM, 0);
		if (connect(g_hub, (sockaddr *)&address, sizeof(address)) != 0) {
			abort();
		}
		int on = 1;
		setsockopt(g_hub, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
		const uint32_t seat = atoi(getenv("POTOO_SEAT"));
		send(g_hub, &seat, sizeof(seat), MSG_NOSIGNAL);
		const PotooLan lan{
			nullptr,
			[](void *, uint16_t fromPort, uint32_t to, uint16_t toPort, const void *data, int32_t length) { Send(DATAGRAM, 0, to, fromPort, toPort, data, length); },
			[](void *, uint32_t stream, uint16_t fromPort, uint32_t to, uint16_t toPort) { Send(OPEN, stream, to, fromPort, toPort, nullptr, 0); },
			[](void *, uint32_t stream, const void *data, int32_t length) { Send(DATA, stream, 0, 0, 0, data, length); },
			[](void *, uint32_t stream) { Send(CLOSE, stream, 0, 0, 0, nullptr, 0); },
		};
		PotooLanStart(&lan);
		std::thread(Listen).detach();
	}
} g_standin;

}  // namespace
