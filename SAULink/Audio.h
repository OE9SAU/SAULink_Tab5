#pragma once
#include <M5Unified.h>
#include "Config.h"
#include <SAULinkOpus.h>
#include <functional>
#include <array>
#include <atomic>
#include <deque>

class Audio {
    static constexpr unsigned Rate = 16000;
    static constexpr unsigned Frame = Rate / 50;
    using Samples = std::array<int16_t, Rate * 120 / 1000>;
    struct Decoded { Samples pcm; unsigned size; };
    OpusEncoder* encoder = nullptr;
    OpusDecoder* decoder = nullptr;
    std::array<int16_t, Frame> mic{};
    std::array<std::array<int16_t, Frame * 2>, 2> capture{};
    static constexpr unsigned CaptureQueueSize = 12;
    std::array<std::array<int16_t, Frame * 2>, CaptureQueueSize> captureQueue{};
    std::atomic<unsigned> captured{0}, consumed{0}, lostFrames{0};
    std::atomic<bool> captureRunning{false};
    void onCapture(void* buffer, size_t count);
    unsigned measuredFrames = 0, peak = 0, clipped = 0;
    std::array<Samples, 3> speaker{};
    std::deque<Decoded> receiveQueue;
    unsigned speakerSlot = 0, digitSamples = 0;
    int row = 0, column = 0;
    bool toneOnly = false;
    bool tx = false, microphone = false, playback = false;
    void encode();
    RxPeaks rxPeaks;
public:
    std::function<void(const uint8_t*, size_t)> send;
    bool begin();
    bool transmit(bool enable);
    void receive(const uint8_t* data, size_t size);
    void endReceive();
    void poll();
    void dtmf(char digit);
    unsigned gain = 100;
    AudioTuning tuning;
    RxPeaks takeRxPeaks() { const auto peaks = rxPeaks; rxPeaks = {}; return peaks; }
};
