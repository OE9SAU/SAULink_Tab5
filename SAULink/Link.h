#pragma once
#include "Config.h"
#include "LastHeard.h"
#include "ProtocolWire.h"
#include <WiFi.h>
#include <deque>
#include <functional>
#include <map>
#include <set>

class Link {
    enum class State { Down, Version, Challenge, Auth, ServerInfo, Udp, Ready };
    State state = State::Down;
    Profile settings;
    WiFiClient tcp;
    WiFiUDP udp;
    IPAddress peer;
    uint32_t retry = 0, tcpRx = 0, udpRx = 0, heartbeat = 0, handshake = 0;
    uint16_t clientId = 0, sendSeq = 0, nextSeq = 0;
    uint32_t speakerGroup = 0;
    bool keyed = false, flushPending = false;
    uint32_t flushTime = 0;
    wire::Bytes input;
    std::string speaker;
    std::map<uint32_t, std::string> activeTalkers;
    std::set<std::string> nodes;
    std::deque<HeardEntry> heard;
    String statusText;
    uint32_t revisionNumber = 0;

    void disconnect(const char* why);
    void receiveTcp();
    void receiveUdp();
    void reflect(uint32_t type, wire::Reader& data);
    void remote(uint32_t type, wire::Reader& data, size_t size);
    void tx(uint32_t type, const wire::Bytes& body = {});
    void datagram(uint16_t type, const uint8_t* bytes = nullptr, size_t count = 0);
    void authenticate(wire::Reader& data, bool remoteMode);
    bool readNodes(wire::Reader& data, std::set<std::string>& result);
    void updateSpeaker();
    void followMonitor();
    void subscribeMonitor();
    void sendNodeInfo();
    void selectReflectorGroup(uint32_t group);
    std::vector<uint32_t> monitored;
    uint32_t monitorGroup = 0;
    bool transmitPriority = false;
    void setStatus(const char* status);
public:
    std::function<void(const uint8_t*, size_t)> onAudio;
    std::function<void()> onReceiveEnd;
    void configure(const Profile& profile);
    void refreshProfile(const Profile& profile);
    void poll();
    bool ready() const { return state == State::Ready; }
    bool transmitting() const { return keyed; }
    uint32_t monitoredReceiveGroup() const { return monitorGroup; }
    const String& status() const { return statusText; }
    uint32_t revision() const { return revisionNumber; }
    const auto& currentSpeaker() const { return speaker; }
    uint32_t currentSpeakerGroup() const { return speakerGroup; }
    const auto& clients() const { return nodes; }
    const auto& lastHeard() const { return heard; }
    void prioritizeTransmit(bool held);
    void ptt(bool down);
    void audio(const uint8_t* data, size_t size);
    void talkgroup(uint32_t group);
    void dtmf(char digit);
    void suspend();
};
