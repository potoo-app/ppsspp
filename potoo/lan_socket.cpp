#include "potoo/lan_socket.h"

#include <cerrno>
#include <cstring>
#include <mutex>
#include <sys/socket.h>
#include <sys/time.h>
#include <thread>
#include <vector>

namespace {

enum Kind : uint32_t { DATAGRAM = 1, OPEN = 2, DATA = 3, CLOSE = 4, ANSWER = 5 };

struct Header {
	uint32_t length;
	uint32_t kind;
	uint32_t stream;
	uint32_t address;
	uint32_t fromPort;
	uint32_t toPort;
};

constexpr uint32_t kLongest = 1 << 20;

int g_socket = -1;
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
#ifdef MSG_NOSIGNAL
		const ssize_t sent = send(g_socket, &message[at], message.size() - at, MSG_NOSIGNAL);
#else
		const ssize_t sent = send(g_socket, &message[at], message.size() - at, 0);
#endif
		if (sent < 0 && errno == EINTR) {
			continue;
		}
		if (sent <= 0) {
			// Half a message may be out, so nothing after it could be read.
			shutdown(g_socket, SHUT_RDWR);
			return;
		}
		at += sent;
	}
}

bool Read(void *data, size_t length) {
	for (size_t at = 0; at < length;) {
		const ssize_t got = recv(g_socket, (uint8_t *)data + at, length - at, 0);
		if (got < 0 && errno == EINTR) {
			continue;
		}
		if (got <= 0) {
			return false;
		}
		at += got;
	}
	return true;
}

void Listen(PotooLanEngine engine) {
	Header header;
	std::vector<uint8_t> data;
	while (Read(&header, sizeof(header)) && header.length <= kLongest) {
		data.resize(header.length);
		if (!Read(data.data(), data.size())) {
			break;
		}
		switch (header.kind) {
		case DATAGRAM:
			engine.datagram(header.address, header.fromPort, header.toPort, data.data(), header.length);
			break;
		case OPEN:
			Send(ANSWER, engine.accept(header.address, header.fromPort, header.toPort), header.stream, 0, 0, nullptr, 0);
			break;
		case DATA:
			if (!engine.receive(header.stream, data.data(), header.length)) {
				Send(CLOSE, header.stream, 0, 0, 0, nullptr, 0);
			}
			break;
		case CLOSE:
			engine.closed(header.stream);
			break;
		}
	}
	engine.stop();
}

}  // namespace

PotooLan PotooLanOverSocket(int socket) {
	g_socket = socket;
	// A stuck reader must not keep the game from ending.
	const timeval patience{2, 0};
	setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, &patience, sizeof(patience));
	const int room = 1 << 20;
	setsockopt(socket, SOL_SOCKET, SO_SNDBUF, &room, sizeof(room));
#ifdef SO_NOSIGPIPE
	const int on = 1;
	setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
#endif
	return PotooLan{
		nullptr,
		[](void *, uint16_t fromPort, uint32_t to, uint16_t toPort, const void *data, int32_t length) { Send(DATAGRAM, 0, to, fromPort, toPort, data, length); },
		[](void *, uint32_t stream, uint16_t fromPort, uint32_t to, uint16_t toPort) { Send(OPEN, stream, to, fromPort, toPort, nullptr, 0); },
		[](void *, uint32_t stream, const void *data, int32_t length) { Send(DATA, stream, 0, 0, 0, data, length); },
		[](void *, uint32_t stream) { Send(CLOSE, stream, 0, 0, 0, nullptr, 0); },
	};
}

void PotooLanListen(const PotooLanEngine &engine) {
	std::thread(Listen, engine).detach();
}
