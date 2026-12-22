#include "chat.hpp"

#include <cerrno>
#include <charconv>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <system_error>

#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>

namespace {

// 메시지 형식: [본문 길이 4바이트, 네트워크 바이트 순서][본문]
constexpr std::size_t kHeaderSize = 4;
constexpr std::size_t kMaxBody = 64 * 1024;

// send()는 요청보다 적게 보낼 수 있으므로 전부 보낼 때까지 반복한다.
void sendAll(int fd, std::string_view data) {
    while (!data.empty()) {
        // MSG_NOSIGNAL: 끊긴 소켓에 써도 SIGPIPE로 죽지 않고 오류로 받는다.
        ssize_t n = ::send(fd, data.data(), data.size(), MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            throwErrno("send");
        }
        data.remove_prefix(static_cast<std::size_t>(n));
    }
}

void sendMessage(int fd, std::string_view body) {
    if (body.size() > kMaxBody) {
        std::cerr << "메시지가 너무 길어 보내지 않았습니다.\n";
        return;
    }
    std::uint32_t length = htonl(static_cast<std::uint32_t>(body.size()));
    std::string packet(reinterpret_cast<const char*>(&length), kHeaderSize);
    packet += body;
    sendAll(fd, packet);
}

// 버퍼에 완성된 메시지가 있으면 꺼내고 true를 반환한다.
bool popMessage(std::string& buffer, std::string& body) {
    if (buffer.size() < kHeaderSize) return false;
    std::uint32_t length;
    std::memcpy(&length, buffer.data(), kHeaderSize);
    length = ntohl(length);
    if (length > kMaxBody) throw std::runtime_error("잘못된 메시지 길이를 받았습니다");
    if (buffer.size() < kHeaderSize + length) return false;
    body = buffer.substr(kHeaderSize, length);
    buffer.erase(0, kHeaderSize + length);
    return true;
}

// 읽을 수 있는 만큼 버퍼 뒤에 붙인다. 끝(EOF)이면 false.
bool readInto(int fd, std::string& buffer) {
    char chunk[4096];
    ssize_t n;
    do {
        n = ::read(fd, chunk, sizeof chunk);
    } while (n < 0 && errno == EINTR);
    if (n < 0) throwErrno("read");
    buffer.append(chunk, static_cast<std::size_t>(n));
    return n > 0;
}

} // namespace

void throwErrno(const char* what) {
    throw std::system_error(errno, std::generic_category(), what);
}

std::uint16_t parsePort(const std::string& text) {
    std::uint16_t port = 0;
    const char* end = text.data() + text.size();
    auto [ptr, ec] = std::from_chars(text.data(), end, port);
    if (ec != std::errc{} || ptr != end || port == 0)
        throw std::runtime_error("포트는 1~65535 사이의 숫자여야 합니다: " + text);
    return port;
}

void runChat(const Socket& peer) {
    std::string input;    // 아직 줄이 완성되지 않은 키보드 입력
    std::string received; // 아직 메시지가 완성되지 않은 수신 데이터

    while (true) {
        // 키보드와 소켓 중 먼저 준비되는 쪽을 기다린다.
        pollfd fds[] = {{STDIN_FILENO, POLLIN, 0}, {peer.fd(), POLLIN, 0}};
        if (::poll(fds, 2, -1) < 0) {
            if (errno == EINTR) continue;
            throwErrno("poll");
        }

        if (fds[1].revents) {
            bool open = readInto(peer.fd(), received);
            std::string body;
            while (popMessage(received, body))
                std::cout << "상대: " << body << std::endl;
            if (!open) {
                std::cout << "상대가 연결을 종료했습니다." << std::endl;
                return;
            }
        }

        if (fds[0].revents) {
            bool open = readInto(STDIN_FILENO, input);
            if (!open && !input.empty()) input += '\n'; // 줄바꿈 없는 마지막 줄
            std::size_t newline;
            while ((newline = input.find('\n')) != std::string::npos) {
                std::string line = input.substr(0, newline);
                input.erase(0, newline + 1);
                if (line == "/quit") return;
                if (!line.empty()) sendMessage(peer.fd(), line);
            }
            if (!open) return;
        }
    }
}
