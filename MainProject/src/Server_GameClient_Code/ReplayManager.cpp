#include <iostream>

#include "ReplayManager.h"
// #include "serialize.h"

const uint32_t REPLAY_FILE_MAGIC = 0x5245504C; // "REPL"
const uint32_t REPLAY_VERSION = 1;

ReplayManager::~ReplayManager() {
    if (isRecording_) stopRecording();
    if (outFile_.is_open()) outFile_.close();
    if (inFile_.is_open()) inFile_.close();
}

/* ------- Recording functions ------- */
void ReplayManager::startRecording(const std::string &filename) {
    if (outFile_.is_open()) outFile_.close();

    // Open file stream for writing
    outFile_.open(filename, std::ios::binary | std::ios::trunc);
    if (!outFile_.is_open()) {
        std::cerr << "ERROR: Failed to open replay file for writing: " << filename << std::endl;
        return;
    }

    // Write the replay header
    // Magic number (for file validation)
    outFile_.write(reinterpret_cast<const char *>(&REPLAY_FILE_MAGIC), sizeof(REPLAY_FILE_MAGIC));
    // Replay version (for compatibility)
    outFile_.write(reinterpret_cast<const char *>(&REPLAY_VERSION), sizeof(REPLAY_VERSION));

    isRecording_ = true;
    currentFrameNumber_ = 0;
    frameIndex_.clear();

    std::cout << "Recording started. Writing to: " << filename << std::endl;
}

void ReplayManager::stopRecording() {
    if (!outFile_.is_open() || !isRecording_) return;
    isRecording_ = false;

    // Write the index footer
    long indexOffset = static_cast<long>(outFile_.tellp());
    uint32_t indexSize = static_cast<uint32_t>(frameIndex_.size());
    outFile_.write(reinterpret_cast<const char *>(&indexSize), sizeof(indexSize));

    for (const auto &[frame, offset] : frameIndex_) {
        outFile_.write(reinterpret_cast<const char *>(&frame), sizeof(frame));
        outFile_.write(reinterpret_cast<const char *>(&offset), sizeof(offset));
    }

    outFile_.write(reinterpret_cast<const char *>(&indexOffset), sizeof(indexOffset));

    outFile_.close();
    frameIndex_.clear();
    std::cout << "Recording stopped." << std::endl;
}

void ReplayManager::writeFrame(const ServerState &currentState) {
    if (!isRecording_)return;

    long offset = static_cast<long>(outFile_.tellp());

    frameIndex_[currentFrameNumber_] = offset;

    std::vector<char> data = serializeServerState(currentState);

    uint32_t dataSize = static_cast<uint32_t>(data.size());
    outFile_.write(reinterpret_cast<const char *>(&dataSize), sizeof(dataSize));
    outFile_.write(data.data(), dataSize);

    currentFrameNumber_++;
}

/* ------- Playing functions ------- */
bool ReplayManager::loadReplay(const std::string &filename) {
    if (inFile_.is_open()) inFile_.close();
    inFile_.open(filename, std::ios::binary);

    if (!inFile_.is_open()) return false;

    frameIndex_.clear();

    // Seek to the last 8 bytes to find the index location
    inFile_.seekg(-static_cast<std::streamoff>(sizeof(long)), std::ios::end);
    long indexOffset;
    inFile_.read(reinterpret_cast<char *>(&indexOffset), sizeof(indexOffset));

    // Seek to the start of the index
    inFile_.seekg(indexOffset);

    // Read the index size
    uint32_t indexSize;
    inFile_.read(reinterpret_cast<char *>(&indexSize), sizeof(indexSize));

    // Read in each index and add it to the map (frameIndex_)
    for (uint32_t i = 0; i < indexSize; ++i) {
        int frame;
        long offset;
        inFile_.read(reinterpret_cast<char *>(&frame), sizeof(frame));
        inFile_.read(reinterpret_cast<char *>(&offset), sizeof(offset));
        frameIndex_[frame] = offset;
    }

    // Validate the header of the replay

    // Seek back to the beginning
    // We will start here for the header
    inFile_.seekg(0);

    // Check the magic number (added in with startRecording())
    uint32_t magic;
    inFile_.read(reinterpret_cast<char *>(&magic), sizeof(magic));
    if (magic != REPLAY_FILE_MAGIC) return false;

    // Check the version (added in with startRecording())
    uint32_t version;
    inFile_.read(reinterpret_cast<char *>(&version), sizeof(version));
    if (version != REPLAY_VERSION) return false;

    // Reset frame number
    currentFrameNumber_ = 0;
    std::cout << "Replay loaded successfully." << std::endl;
    return true;
}

bool ReplayManager::getNextFrame(ServerState &outState) {
    if (!inFile_.is_open()) return false;

    uint32_t dataSize;
    inFile_.read(reinterpret_cast<char*>(&dataSize), sizeof(dataSize));

    // Check to see if we are at the end of the file
    if (inFile_.eof()) return false;

    // If we are not at the end, keep on reading
    std::vector<char> buffer(dataSize);
    inFile_.read(buffer.data(), dataSize);

    // Deserialize the information
    deserializeServerState(buffer, outState);

    // Increment the frame we are on
    currentFrameNumber_++;
    return true;
}

void ReplayManager::seek(int targetFrame) {
    if (!inFile_.is_open() || frameIndex_.empty()) return;

    // Make sure the target frame is valid
    if (targetFrame < 0) targetFrame = 0;
    if (targetFrame >= frameIndex_.size()) {
        targetFrame = static_cast<int>(frameIndex_.size()) - 1;
    }

    // Find the offset in our map
    auto it = frameIndex_.find(targetFrame);
    if (it == frameIndex_.end()) {
        std::cerr << "ERROR: Could not find frame " << targetFrame << " in index." << std::endl;
        return;
    }
    long offset = it->second;

    // Seek the file to that exact position (offset)
    inFile_.clear();
    inFile_.seekg(offset);
    
    // Update our current frame number
    currentFrameNumber_ = targetFrame;
    std::cout << "Seeked to frame " << targetFrame << std::endl;
}