#include "Audio.h"
#include <algorithm>
#include <cmath>
#include <cstring>

bool Audio::begin() {
    int error = 0;
    encoder = opus_encoder_create(Rate, 1, OPUS_APPLICATION_VOIP, &error);
    decoder = opus_decoder_create(Rate, 1, &error);
    if (!encoder || !decoder) return false;
    opus_encoder_ctl(encoder, OPUS_SET_BITRATE(20000));
    opus_encoder_ctl(encoder, OPUS_SET_COMPLEXITY(3));
    opus_encoder_ctl(encoder, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE));
    M5.Mic.end();
    playback = M5.Speaker.begin() && M5.Speaker.isEnabled();
    return playback && M5.Mic.isEnabled();
}

bool Audio::transmit(bool enable) {
    if (tx == enable) return tx;
    if (enable) {
        if (!encoder) return false;
        M5.Speaker.stop();
        M5.Speaker.end();
        playback = false;
        receiveQueue.clear();
        microphone = M5.Mic.begin() && M5.Mic.isEnabled();
        opus_encoder_ctl(encoder, OPUS_RESET_STATE);
        tx = microphone;
        if (!tx) playback = M5.Speaker.begin() && M5.Speaker.isEnabled();
    } else {
        M5.Mic.end();
        tx = microphone = recording = false;
        digitSamples = 0;
        toneOnly = false;
        playback = M5.Speaker.begin() && M5.Speaker.isEnabled();
        if (decoder) opus_decoder_ctl(decoder, OPUS_RESET_STATE);
    }
    return tx;
}

void Audio::receive(const uint8_t* data, size_t size) {
    if (tx || !decoder || !playback) return;
    if (receiveQueue.size() >= 5) receiveQueue.pop_front();
    receiveQueue.emplace_back();
    auto& packet = receiveQueue.back();
    int result = opus_decode(decoder, data, size, packet.pcm.data(), packet.pcm.size(), 0);
    if (result <= 0) receiveQueue.pop_back();
    else packet.size = result;
}

void Audio::endReceive() {
    if (decoder) opus_decoder_ctl(decoder, OPUS_RESET_STATE);
}

void Audio::encode() {
    uint8_t opus[512];
    if (digitSamples) {
        const unsigned start = Rate / 10 - digitSamples;
        for (unsigned i = 0; i < Frame; ++i) {
            const float time = float(start + i) * (2.f * 3.14159265f / Rate);
            mic[i] = 7000.f * (std::sin(time * row) + std::sin(time * column));
        }
        digitSamples -= Frame;
    } else if (toneOnly) {
        mic.fill(0);
    } else {
        for (auto& sample : mic)
            sample = std::clamp(int(sample) * int(gain) / 100, -32768, 32767);
    }
    const auto size = opus_encode(encoder, mic.data(), mic.size(), opus, sizeof(opus));
    if (size > 0 && send) send(opus, size);
}

void Audio::poll() {
    if (tx && microphone) {
        if (recording && !M5.Mic.isRecording()) {
            recording = false;
            encode();
        }
        if (!recording) recording = M5.Mic.record(mic.data(), mic.size(), Rate);
    } else if (playback && !receiveQueue.empty() && M5.Speaker.isPlaying(0) < 2) {
        const auto& next = receiveQueue.front();
        auto& buffer = speaker[speakerSlot];
        std::copy_n(next.pcm.data(), next.size, buffer.data());
        if (M5.Speaker.playRaw(buffer.data(), next.size, Rate, false, 1, 0)) {
            speakerSlot = (speakerSlot + 1) % speaker.size();
            receiveQueue.pop_front();
        }
    }
}

void Audio::dtmf(char digit) {
    constexpr char keys[] = "123A456B789C*0#D";
    constexpr int rows[] = {697, 770, 852, 941};
    constexpr int columns[] = {1209, 1336, 1477, 1633};
    const char* key = std::strchr(keys, digit);
    if (!tx || !key || !digit || digitSamples) return;
    const auto index = key - keys;
    row = rows[index / 4];
    column = columns[index % 4];
    toneOnly = true;
    digitSamples = Rate / 10;
}
