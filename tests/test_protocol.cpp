#include "Link.h"
#include <opus.h>
#include <cassert>
#include <cmath>
#include <iostream>
#include <thread>

bool parseMonitors(const char* list, std::vector<uint32_t>& groups) {
    assert(std::string(list) == "2329" || std::string(list).empty());
    groups.clear();
    if (*list) groups.push_back(2329);
    return true;
}

template<class Until>
bool waitFor(Link& first, Link& second, Until done, uint32_t limit = 2500) {
    const auto start = millis();
    do {
        first.poll();
        second.poll();
        if (done()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    } while (millis() - start < limit);
    return false;
}

Profile fixture(uint16_t port, const char* call, bool remote) {
    Profile profile;
    profile.ssid = "host test";
    profile.host = "127.0.0.1";
    profile.port = port;
    profile.call = call;
    profile.key = "test-key";
    profile.remote = remote;
    return profile;
}

int main(int argc, char** argv) {
    assert(argc == 3);
    using wire::Bytes;
    assert(wire::tcp(5, {0, 2, 0, 0}, false) == Bytes({0, 0, 0, 6, 0, 5, 0, 2, 0, 0}));
    assert(wire::tcp(300, {1, 0, 0, 0}, true) == Bytes({44, 1, 0, 0, 12, 0, 0, 0, 1, 0, 0, 0}));
    const Bytes shortString = {0, 4, 'a'};
    wire::Reader truncated(shortString.data(), shortString.size());
    assert(truncated.str().empty() && !truncated.done());

    Link a, b;
    auto alpha = fixture(std::stoi(argv[1]), "TEST-1", false);
    auto beta = fixture(std::stoi(argv[1]), "TEST-2", false);
    beta.tg = 2330;
    beta.monitors = "2329";
    a.configure(alpha);
    b.configure(beta);
    assert(waitFor(a, b, [&] {
        return a.ready() && b.ready() && a.clients().count("TEST-2") && b.clients().count("TEST-1");
    }));

    int error;
    auto* enc = opus_encoder_create(16000, 1, OPUS_APPLICATION_VOIP, &error);
    assert(enc && error == OPUS_OK);
    auto* dec = opus_decoder_create(16000, 1, &error);
    assert(dec && error == OPUS_OK);
    int16_t samples[320], decoded[320];
    for (unsigned i = 0; i < 320; ++i)
        samples[i] = 4000 * std::sin(6.283185307 * i * 440 / 16000);
    uint8_t bytes[512];
    const auto length = opus_encode(enc, samples, 320, bytes, sizeof(bytes));
    assert(length > 0);
    unsigned packets = 0;
    b.onAudio = [&](const uint8_t* data, size_t count) {
        assert(opus_decode(dec, data, count, decoded, 320, 0) == 320);
        ++packets;
    };
    bool flushed = false;
    b.onReceiveEnd = [&] { flushed = true; };
    a.ptt(true);
    a.audio(bytes, length);
    assert(waitFor(a, b, [&] { return b.currentSpeaker() == "TEST-1"; }));
    assert(packets == 0);
    assert(b.monitoredReceiveGroup() == 2329);
    b.ptt(true);
    assert(!b.transmitting());
    waitFor(a, b, [&] { return false; }, 120);
    a.audio(bytes, length);
    assert(waitFor(a, b, [&] { return packets != 0; }));
    b.prioritizeTransmit(true);
    assert(!b.ready() && !b.monitoredReceiveGroup());
    assert(waitFor(a, b, [&] { return b.ready(); }, 6500));
    b.ptt(true);
    assert(b.transmitting());
    a.ptt(false);
    a.talkgroup(2330);
    bool primaryAudio = false;
    a.onAudio = [&](const uint8_t*, size_t) { primaryAudio = true; };
    waitFor(a, b, [&] { return false; }, 120);
    b.audio(bytes, length);
    assert(waitFor(a, b, [&] { return primaryAudio; }));
    b.ptt(false);
    b.prioritizeTransmit(false);
    assert(waitFor(a, b, [&] { return b.currentSpeaker().empty(); }));
    a.talkgroup(2329);
    waitFor(a, b, [&] { return false; }, 120);
    a.ptt(true);
    a.audio(bytes, length);
    assert(waitFor(a, b, [&] { return b.monitoredReceiveGroup() == 2329; }));
    a.ptt(false);
    assert(waitFor(a, b, [&] { return b.currentSpeaker().empty() && !b.monitoredReceiveGroup(); }));
    packets = 0;
    a.talkgroup(2330);
    waitFor(a, b, [&] { return false; }, 120);
    a.ptt(true);
    a.audio(bytes, length);
    assert(waitFor(a, b, [&] { return packets != 0 && !b.monitoredReceiveGroup(); }));
    a.ptt(false);
    assert(waitFor(a, b, [&] { return b.currentSpeaker().empty(); }));
    packets = 0;
    flushed = false;
    a.talkgroup(2329);
    b.talkgroup(2329);
    waitFor(a, b, [&] { return false; }, 120);
    a.ptt(true);
    a.audio(bytes, length);
    assert(waitFor(a, b, [&] { return packets && b.currentSpeaker() == "TEST-1"; }));
    assert(!b.lastHeard().empty());
    const auto& entry = b.lastHeard().front();
    assert(entry.time.size() == 8 && entry.time[2] == ':' && entry.time[5] == ':');
    assert(entry.call == "TEST-1" && entry.group == 2329 && entry.active && !entry.durationMs);
    waitFor(a, b, [&] { return false; }, 1100);
    a.ptt(false);
    assert(waitFor(a, b, [&] { return flushed && b.currentSpeaker().empty(); }));
    assert(!entry.active && entry.durationMs && *entry.durationMs >= 1000);
    a.suspend();
    const auto start = millis();
    while (b.clients().count("TEST-1") && millis() - start < 2000) {
        b.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(!b.clients().count("TEST-1"));
    assert(waitFor(a, b, [&] {
        return a.ready() && b.clients().count("TEST-1");
    }, 6500));

    Link rejected;
    auto invalid = fixture(std::stoi(argv[1]), "TEST-1", false);
    invalid.key = "wrong";
    rejected.configure(invalid);
    assert(waitFor(rejected, b, [&] {
        return rejected.status().find("Access denied") != std::string::npos ||
               rejected.status().find("Authentication failed") != std::string::npos ||
               rejected.status() == "Verbindung getrennt";
    }));
    assert(!rejected.ready());

    Link remote;
    auto net = fixture(std::stoi(argv[2]), "UNUSED", true);
    remote.configure(net);
    assert(waitFor(remote, b, [&] { return remote.ready(); }));
    const int pcmSocket = socket(AF_INET, SOCK_DGRAM, 0);
    assert(pcmSocket >= 0);
    const auto sink = address(htonl(INADDR_LOOPBACK), 15212);
    const auto source = address(htonl(INADDR_LOOPBACK), 15211);
    assert(bind(pcmSocket, reinterpret_cast<const sockaddr*>(&sink), sizeof(sink)) == 0);
    bool txPcm = false;
    remote.ptt(true);
    assert(remote.transmitting());
    for (unsigned i = 0; i < 24; ++i) {
        remote.audio(bytes, length);
        waitFor(remote, b, [&] { return false; }, 20);
        int16_t pcm[2048];
        const auto size = recv(pcmSocket, pcm, sizeof(pcm), MSG_DONTWAIT);
        for (int j = 0; j < size / 2; ++j) txPcm |= std::abs(pcm[j]) > 500;
    }
    assert(txPcm);
    remote.dtmf('1');
    remote.ptt(false);
    assert(!remote.transmitting());
    waitFor(remote, b, [&] { return false; }, 500);

    bool rxPcm = false;
    remote.onAudio = [&](const uint8_t* data, size_t count) {
        const int frames = opus_decode(dec, data, count, decoded, 320, 0);
        assert(frames == 320);
        for (int i = 0; i < frames; ++i) rxPcm |= std::abs(decoded[i]) > 500;
    };
    for (unsigned i = 0; i < 30 && !rxPcm; ++i) {
        assert(sendto(pcmSocket, samples, sizeof(samples), 0,
                      reinterpret_cast<const sockaddr*>(&source), sizeof(source)) == sizeof(samples));
        waitFor(remote, b, [&] { return false; }, 20);
    }
    assert(rxPcm && remote.ready());
    close(pcmSocket);
    opus_encoder_destroy(enc);
    opus_decoder_destroy(dec);
    std::cout << "Reflector V2: Auth, UDP, TG monitoring, Opus frame, talker, Last Heard, flush, node join/leave, reconnect and rejected AUTH_KEY.\n"
                 "RemoteTrx: 2.8 challenge, Opus selection, PTT, bidirectional Opus with UDP PCM device, DTMF sent.\n";
}
