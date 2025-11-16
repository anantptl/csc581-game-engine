#pragma once

// Library includes
#include <string>
#include <map>
#include <fstream>
#include <vector>
#include <cstddef>

// Local includes
#include "../network_structs.h"
#include "serialize.h"

class ReplayManager {
public:
    
    ReplayManager() : isRecording_(false) {}

    ~ReplayManager();

    /* ------- Recording functions ------- */
    void startRecording(const std::string& filename);

    void stopRecording();

    void writeFrame(const ServerState& currentState);

    bool isRecording() { return isRecording_; }

    /* ------- Playing functions ------- */
    bool loadReplay(const std::string& filename);

    bool getNextFrame(ServerState& outState);

    void seek(int targetFrame);

    int getCurrentFrame() { return currentFrameNumber_; }
    
private:
    // // --- Frame Type Constants ---
    // static const std::byte FRAME_TYPE_KEY = (std::byte)0x01;
    // static const std::byte FRAME_TYPE_DELTA = (std::byte)0x02;

    /* ------- File I/O ------- */
    std::ofstream outFile_; // For writing
    std::ifstream inFile_; // For reading

    /* ------- Shared variables ------- */
    int currentFrameNumber_ = 0;

    /* ------- Recording variables ------- */
    // float playbackSpeed_ = 1.0;
    // const int KEYTIME_INTERVAL = 300;
    bool isRecording_ = false;
    // int framesSinceKeyframe_ = 0;
    // ServerState previousState_;
    // std::map<int, long> recordingKeyframeIndex_;

    /* ------- Playing variables ------- */
    // ServerState currentReplayState_; // The locally reconstructed state
    std::map<int, long> frameIndex_; // [FrameNumber, FileOffset]
};