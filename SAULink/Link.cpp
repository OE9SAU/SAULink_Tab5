#include "Link.h"
#include "Version.h"
#include <mbedtls/md.h>
#include <sys/socket.h>
#include <algorithm>
#include <ctime>

using wire::Bytes;
using wire::Reader;
namespace {
constexpr unsigned MaxTcpFrame = 65536;
constexpr size_t MaxOpus = 1275;
constexpr uint32_t HeartbeatMs = 5000;
constexpr uint32_t TcpTimeoutMs = 30000;
constexpr uint32_t UdpTimeoutMs = 45000;
std::string heardTime() {
    const auto now = std::time(nullptr);
    std::tm local{};
    char text[9];
    if (now < 1700000000 || !localtime_r(&now, &local) ||
        !std::strftime(text, sizeof(text), "%H:%M:%S", &local)) return "--:--:--";
    return text;
}
bool expired(uint32_t now, uint32_t deadline) {
    return static_cast<int32_t>(now - deadline) >= 0;
}
}

void Link::setStatus(const char* status) {
    if (statusText != status) {
        statusText = status;
        ++revisionNumber;
    }
}

void Link::disconnect(const char* why) {
    tcp.stop();
    udp.stop();
    state = State::Down;
    keyed = flushPending = false;
    input.clear();
    nodes.clear();
    speaker.clear();
    activeTalkers.clear();
    for (auto& entry : heard) entry.active = false;
    speakerGroup = monitorGroup = 0;
    sendSeq = nextSeq = clientId = 0;
    retry = millis() + 4000;
    setStatus(why);
    ++revisionNumber;
    if (onReceiveEnd) onReceiveEnd();
}

void Link::configure(const Profile& profile) {
    disconnect("Profil geladen");
    settings = profile;
    transmitPriority = false;
    if (!parseMonitors(settings.monitors.c_str(), monitored)) monitored.clear();
    heard.clear();
    retry = millis();
}

void Link::sendNodeInfo() {
    std::string info = "{\"sw\":\"SAULink Tab5\",\"swVer\":\"";
    info += FirmwareVersion + (FirmwareVersion[0] == 'v');
    info += "\",\"hardware\":\"M5Stack Tab5\"";
    const auto append = [&](const char* key, const String& value) {
        if (!value.length()) return;
        info += ",\"";
        info += key;
        info += "\":\"";
        for (const unsigned char ch : std::string(value.c_str())) {
            if (ch == '"' || ch == '\\') info += '\\';
            if (ch < 32) {
                constexpr char hex[] = "0123456789abcdef";
                info += "\\u00";
                info += hex[ch >> 4];
                info += hex[ch & 15];
            } else {
                info += static_cast<char>(ch);
            }
        }
        info += '"';
    };
    append("sysop", settings.sysop);
    append("description", settings.description);
    info += '}';
    Bytes payload;
    wire::string(payload, info);
    tx(111, payload);
}

void Link::refreshProfile(const Profile& profile) {
    const bool nodeChanged = settings.sysop != profile.sysop ||
        settings.description != profile.description;
    const bool groupsChanged = settings.tg != profile.tg || settings.monitors != profile.monitors;
    settings.sysop = profile.sysop;
    settings.description = profile.description;
    if (nodeChanged && !settings.remote && (ready() || state == State::Udp))
        sendNodeInfo();
    if (groupsChanged) {
        settings.monitors = profile.monitors;
        if (!parseMonitors(settings.monitors.c_str(), monitored)) monitored.clear();
        talkgroup(profile.tg);
    }
}

void Link::suspend() {
    ptt(false);
    disconnect("OTA");
}

void Link::poll() {
    const auto now = millis();
    if (!settings.ssid.length() || !settings.host.length() ||
        (!settings.remote && (!settings.call.length() || !settings.key.length()))) {
        setStatus("Profil konfigurieren");
        return;
    }
    if (WiFi.status() != WL_CONNECTED) {
        if (state != State::Down) disconnect("WLAN getrennt");
        else setStatus("WLAN verbinden");
        return;
    }
    if (state == State::Down) {
        if (!expired(now, retry)) return;
        setStatus("Server verbinden");
        if (!tcp.connect(settings.host.c_str(), settings.port, 700)) {
            disconnect("Server nicht erreichbar");
            return;
        }
        tcp.setNoDelay(true);
        peer = tcp.remoteIP();
        tcpRx = udpRx = heartbeat = millis();
        handshake = millis() + 8000;
        state = settings.remote ? State::Version : State::Challenge;
        if (!settings.remote) tx(5, {0, 2, 0, 0});
    }
    if (!tcp.connected()) { disconnect("Verbindung getrennt"); return; }
    receiveTcp();
    if (state == State::Down) return;
    if (state == State::Udp || (ready() && !settings.remote)) receiveUdp();
    if (state == State::Down) return;
    const auto current = millis();
    if (!ready() && expired(current, handshake)) { disconnect("Anmeldung / UDP: Zeitlimit"); return; }
    if (ready() && (current - tcpRx > TcpTimeoutMs ||
        (!settings.remote && current - udpRx > UdpTimeoutMs))) {
        disconnect("Heartbeat: Zeitlimit");
        return;
    }
    if ((ready() || state == State::Udp) && current - heartbeat >= HeartbeatMs) {
        heartbeat = current;
        tx(1);
        if (!settings.remote && state != State::Down) datagram(1);
    }
    if (flushPending && current - flushTime >= 1000) {
        flushPending = false;
        if (settings.remote && !keyed) tx(300, {0, 0, 0, 0});
    }
}

void Link::tx(uint32_t type, const Bytes& body) {
    if (state == State::Down) return;
    const auto packet = wire::tcp(type, body, settings.remote);
    if (::send(tcp.fd(), packet.data(), packet.size(), MSG_DONTWAIT) != static_cast<int>(packet.size()))
        disconnect("TCP-Sendefehler");
}

void Link::receiveTcp() {
    const size_t header = settings.remote ? 8 : 4;
    uint8_t chunk[1024];
    for (unsigned turn = 0; turn < 12 && tcp.available() > 0; ++turn) {
        const auto size = tcp.read(chunk, sizeof(chunk));
        if (size <= 0) break;
        input.insert(input.end(), chunk, chunk + size);
        size_t consumed = 0;
        while (input.size() - consumed >= header) {
            const auto* frame = input.data() + consumed;
            const auto total = settings.remote ? wire::number(frame + 4, 4, true) :
                                                 uint64_t(wire::number(frame, 4)) + 4;
            if (total < (settings.remote ? 8 : 6) || total > MaxTcpFrame) {
                disconnect("Ungueltiger TCP-Rahmen");
                return;
            }
            if (input.size() - consumed < total) break;
            tcpRx = millis();
            if (settings.remote) {
                Reader data(frame + 8, total - 8);
                remote(wire::number(frame, 4, true), data, total - 8);
            } else {
                Reader data(frame + 6, total - 6);
                reflect(wire::number(frame + 4, 2), data);
            }
            if (state == State::Down) return;
            consumed += total;
        }
        if (consumed) input.erase(input.begin(), input.begin() + consumed);
    }
}

void Link::authenticate(Reader& data, bool remoteMode) {
    if (!remoteMode && data.get(2) != 20) { disconnect("Ungueltige Challenge"); return; }
    const auto* challenge = data.take(20);
    if (!challenge || !data.done()) { disconnect("Ungueltige Challenge"); return; }
    uint8_t digest[20];
    const auto* sha1 = mbedtls_md_info_from_type(MBEDTLS_MD_SHA1);
    if (!sha1 || mbedtls_md_hmac(sha1, reinterpret_cast<const uint8_t*>(settings.key.c_str()),
                                 settings.key.length(), challenge, 20, digest) != 0) {
        disconnect("HMAC-Fehler");
        return;
    }
    Bytes response;
    if (remoteMode) response.assign(digest, digest + sizeof(digest));
    else {
        wire::string(response, settings.call.c_str());
        wire::blob(response, digest, sizeof(digest));
    }
    state = State::Auth;
    tx(11, response);
}

bool Link::readNodes(Reader& data, std::set<std::string>& result) {
    const auto count = data.get(2);
    if (count > 2048) return false;
    for (unsigned i = 0; i < count && data.ok; ++i) {
        auto name = data.str();
        if (!name.empty() && name.size() <= 64) result.insert(std::move(name));
    }
    return data.ok;
}

void Link::reflect(uint32_t type, Reader& data) {
    if (type == 1) return;
    if (type == 6) { disconnect("Server verlangt andere Protokollversion"); return; }
    if (type == 13) {
        const auto message = data.str();
        disconnect(data.done() && !message.empty() ? message.substr(0, 100).c_str() : "Reflector-Fehler");
        return;
    }
    if (state == State::Challenge && type == 10) { authenticate(data, false); return; }
    if (state == State::Auth && type == 12 && data.done()) { state = State::ServerInfo; return; }
    if (state == State::ServerInfo && type == 100) {
        data.get(2);
        clientId = data.get(2);
        std::set<std::string> connected;
        if (!readNodes(data, connected)) { disconnect("Ungueltige Clientliste"); return; }
        const auto codecs = data.get(2);
        bool opus = false;
        for (unsigned i = 0; i < codecs && data.ok; ++i) {
            if (data.str() == "OPUS") opus = true;
        }
        if (!data.done() || !opus) { disconnect("Reflector bietet kein OPUS"); return; }
        nodes = std::move(connected);
        if (!udp.begin(0)) { disconnect("UDP konnte nicht starten"); return; }
        state = State::Udp;
        setStatus("UDP-Anmeldung");
        sendNodeInfo();
        talkgroup(settings.tg);
        if (state != State::Down) datagram(1);
        return;
    }
    if (!ready() && state != State::Udp) return;
    switch (type) {
        case 101: {
            std::set<std::string> updated;
            if (readNodes(data, updated) && data.done()) nodes = std::move(updated);
            break;
        }
        case 102:
        case 103: {
            auto name = data.str();
            if (!data.done() || name.empty() || name.size() > 64) return;
            if (type == 102 && nodes.size() < 2048) nodes.insert(name);
            if (type == 103) {
                nodes.erase(name);
                for (auto it = activeTalkers.begin(); it != activeTalkers.end();) {
                    if (it->second == name) it = activeTalkers.erase(it);
                    else ++it;
                }
                for (auto& entry : heard)
                    if (entry.call == name) entry.active = false;
                followMonitor();
                updateSpeaker();
            }
            break;
        }
        case 104:
        case 105: {
            const auto group = data.get(4);
            auto name = data.str();
            if (!data.done() || name.empty() || name.size() > 64) return;
            if (type == 104) {
                if (activeTalkers.size() < 64 || activeTalkers.count(group))
                    activeTalkers[group] = name;
                for (auto& entry : heard)
                    if (entry.group == group) entry.active = false;
                heard.push_front({heardTime(), name, group, millis(), true, std::nullopt});
                if (heard.size() > 30) heard.pop_back();
            } else {
                const auto found = activeTalkers.find(group);
                if (found != activeTalkers.end() && found->second == name)
                    activeTalkers.erase(found);
                for (auto& entry : heard) {
                    if (entry.active && entry.group == group && entry.call == name) {
                        entry.durationMs = millis() - entry.started;
                        entry.active = false;
                        break;
                    }
                }
            }
            followMonitor();
            updateSpeaker();
            break;
        }
        default: return;
    }
    ++revisionNumber;
}

void Link::remote(uint32_t type, Reader& data, size_t size) {
    if (state == State::Version && type == 0) {
        if (data.get(2, true) != 2 || data.get(2, true) != 8 || !data.done()) {
            disconnect("RemoteTrx erfordert Version 2.8");
            return;
        }
        state = State::Challenge;
        return;
    }
    if (state == State::Challenge && type == 10) { authenticate(data, true); return; }
    if ((state == State::Challenge || state == State::Auth) && type == 12 && data.done()) {
        state = State::Ready;
        tx(202);
        Bytes codec(289, 0);
        std::copy_n("OPUS", 4, codec.begin());
        tx(100, codec);
        tx(101, codec);
        tx(300, {0, 0, 0, 0});
        tx(200, {0, 0, 0, 0});
        if (ready()) setStatus("RemoteTrx verbunden");
        return;
    }
    if (!ready()) return;
    if (type == 102 && size >= 5) {
        const size_t count = data.get(4, true);
        if (count && count <= MaxOpus) {
            const auto* packet = data.take(count);
            if (packet && data.done() && !keyed && onAudio) onAudio(packet, count);
        }
    } else if (type == 250 && size == 134) {
        const bool open = data.get(1);
        data.take(5);
        const auto* info = data.take(128);
        speaker = open ? std::string(reinterpret_cast<const char*>(info),
                                     strnlen(reinterpret_cast<const char*>(info), 127)) : "";
        if (open && speaker.empty()) speaker = "Remote RX";
        ++revisionNumber;
    } else if (type == 352 && data.done() && flushPending) {
        flushPending = false;
        if (!keyed) tx(300, {0, 0, 0, 0});
    } else if (type == 350 && data.done()) {
        keyed = false;
        flushPending = false;
        tx(300, {0, 0, 0, 0});
    }
}

void Link::datagram(uint16_t type, const uint8_t* bytes, size_t count) {
    Bytes out;
    wire::be(out, type, 2);
    wire::be(out, clientId, 2);
    wire::be(out, sendSeq++, 2);
    if (count) wire::blob(out, bytes, count);
    if (udp.beginPacket(peer, settings.port)) {
        udp.write(out.data(), out.size());
        udp.endPacket();
    }
}

void Link::receiveUdp() {
    uint8_t packet[1283];
    for (unsigned turn = 0; turn < 12; ++turn) {
        const auto size = udp.parsePacket();
        if (!size) return;
        const auto count = udp.read(packet, sizeof(packet));
        if (count != size) udp.clear();
        if (count != size || size < 6 || udp.remoteIP() != peer || udp.remotePort() != settings.port)
            continue;
        Reader data(packet, count);
        const auto type = data.get(2);
        if (data.get(2) != clientId) continue;
        const uint16_t seq = data.get(2);
        if (static_cast<uint16_t>(seq - nextSeq) > 0x7fff) continue;
        nextSeq = seq + 1;
        udpRx = millis();
        if (state == State::Udp && type == 1 && data.done()) {
            state = State::Ready;
            setStatus("Reflector V2 verbunden");
        }
        if (!ready()) continue;
        if (type == 101) {
            const size_t length = data.get(2);
            const auto* bytes = data.take(length);
            if (bytes && data.done() && length && !keyed && onAudio) onAudio(bytes, length);
        } else if (type == 102 && data.done()) {
            if (onReceiveEnd) onReceiveEnd();
            datagram(103);
        }
    }
}

void Link::prioritizeTransmit(bool held) {
    transmitPriority = held;
    if (!held || !monitorGroup) return;
    // V2 has no TG selection acknowledgement. A fresh session cannot send
    // audio to the previous monitored group while the new selection is pending.
    disconnect("PTT: zurueck zur eingestellten TG");
    retry = millis();
}

void Link::ptt(bool down) {
    if (!ready() || keyed == down || (down && monitorGroup)) return;
    keyed = down;
    if (down) {
        flushPending = false;
        if (settings.remote) tx(300, {1, 0, 0, 0});
    } else if (settings.remote) {
        flushPending = true;
        flushTime = millis();
        tx(303);
    } else {
        datagram(102);
    }
}

void Link::audio(const uint8_t* data, size_t size) {
    if (!ready() || !keyed || !size || size > MaxOpus) return;
    if (settings.remote) {
        Bytes out;
        wire::le(out, size);
        out.insert(out.end(), data, data + size);
        tx(102, out);
    } else datagram(101, data, size);
}

void Link::updateSpeaker() {
    auto active = activeTalkers.find(monitorGroup ? monitorGroup : settings.tg);
    if (active == activeTalkers.end()) active = activeTalkers.begin();
    speakerGroup = active == activeTalkers.end() ? 0 : active->first;
    speaker = active == activeTalkers.end() ? "" : active->second;
}

void Link::selectReflectorGroup(uint32_t group) {
    Bytes value;
    wire::be(value, group, 4);
    tx(106, value);
}

void Link::subscribeMonitor() {
    Bytes monitor;
    // Keep receiving activity updates for the selected TG while listening elsewhere.
    const bool includeSelected = !monitored.empty() &&
        std::find(monitored.begin(), monitored.end(), settings.tg) == monitored.end();
    wire::be(monitor, monitored.size() + includeSelected, 2);
    for (const auto group : monitored) wire::be(monitor, group, 4);
    if (includeSelected) wire::be(monitor, settings.tg, 4);
    tx(107, monitor);
}

void Link::followMonitor() {
    if (settings.remote || keyed || transmitPriority || (!ready() && state != State::Udp)) return;
    uint32_t next = 0;
    if (!activeTalkers.count(settings.tg)) {
        if (monitorGroup && activeTalkers.count(monitorGroup)) next = monitorGroup;
        else {
            for (const auto group : monitored) {
                if (activeTalkers.count(group)) {
                    next = group;
                    break;
                }
            }
        }
    }
    if (next == monitorGroup) return;
    monitorGroup = next;
    selectReflectorGroup(next ? next : settings.tg);
}

void Link::talkgroup(uint32_t group) {
    settings.tg = group;
    monitorGroup = 0;
    if (settings.remote || (!ready() && state != State::Udp)) return;
    selectReflectorGroup(group);
    subscribeMonitor();
    updateSpeaker();
    ++revisionNumber;
}

void Link::dtmf(char digit) {
    if (!settings.remote || !ready()) return;
    Bytes body;
    wire::le(body, 100);
    body.insert(body.end(), {static_cast<uint8_t>(digit), 0});
    tx(302, body);
}
