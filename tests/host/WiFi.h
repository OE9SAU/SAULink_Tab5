#pragma once
#include "Arduino.h"
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

using IPAddress = uint32_t;
constexpr int WL_CONNECTED = 3;
inline struct TestWifi { int status() const { return WL_CONNECTED; } } WiFi;
inline sockaddr_in address(IPAddress ip, uint16_t port) {
    sockaddr_in result{};
    result.sin_family = AF_INET;
    result.sin_port = htons(port);
    result.sin_addr.s_addr = ip;
    return result;
}
class WiFiClient {
    int socketFd = -1;
    IPAddress peer = 0;
public:
    ~WiFiClient() { stop(); }
    bool connect(const char* host, uint16_t port, int) {
        stop();
        peer = inet_addr(host);
        if (peer != htonl(INADDR_LOOPBACK)) return false;
        socketFd = socket(AF_INET, SOCK_STREAM, 0);
        const auto target = address(peer, port);
        return socketFd >= 0 && ::connect(socketFd, reinterpret_cast<const sockaddr*>(&target),
                                         sizeof(target)) == 0;
    }
    void setNoDelay(bool enabled) {
        int value = enabled;
        setsockopt(socketFd, IPPROTO_TCP, TCP_NODELAY, &value, sizeof(value));
    }
    IPAddress remoteIP() const { return peer; }
    int fd() const { return socketFd; }
    bool connected() const {
        char byte;
        return socketFd >= 0 && recv(socketFd, &byte, 1, MSG_PEEK | MSG_DONTWAIT) != 0;
    }
    int available() const {
        int bytes = 0;
        ioctl(socketFd, FIONREAD, &bytes);
        return bytes;
    }
    int read(uint8_t* target, size_t size) { return recv(socketFd, target, size, MSG_DONTWAIT); }
    void stop() {
        if (socketFd >= 0) close(socketFd);
        socketFd = -1;
    }
};
class WiFiUDP {
    int socketFd = -1;
    sockaddr_in remote{}, target{};
    std::string outgoing;
public:
    ~WiFiUDP() { stop(); }
    bool begin(uint16_t port) {
        socketFd = socket(AF_INET, SOCK_DGRAM, 0);
        const auto local = address(htonl(INADDR_LOOPBACK), port);
        return socketFd >= 0 && bind(socketFd, reinterpret_cast<const sockaddr*>(&local),
                                    sizeof(local)) == 0;
    }
    void stop() {
        if (socketFd >= 0) close(socketFd);
        socketFd = -1;
    }
    int parsePacket() {
        uint8_t byte;
        const auto result = recv(socketFd, &byte, 1, MSG_PEEK | MSG_TRUNC | MSG_DONTWAIT);
        return result > 0 ? result : 0;
    }
    int read(uint8_t* bytes, size_t count) {
        socklen_t length = sizeof(remote);
        return recvfrom(socketFd, bytes, count, MSG_DONTWAIT, reinterpret_cast<sockaddr*>(&remote),
                        &length);
    }
    void clear() {}
    IPAddress remoteIP() const { return remote.sin_addr.s_addr; }
    uint16_t remotePort() const { return ntohs(remote.sin_port); }
    bool beginPacket(IPAddress ip, uint16_t port) {
        target = address(ip, port);
        outgoing.clear();
        return socketFd >= 0;
    }
    void write(const uint8_t* bytes, size_t count) {
        outgoing.append(reinterpret_cast<const char*>(bytes), count);
    }
    void endPacket() {
        sendto(socketFd, outgoing.data(), outgoing.size(), 0, reinterpret_cast<const sockaddr*>(&target),
               sizeof(target));
    }
};
