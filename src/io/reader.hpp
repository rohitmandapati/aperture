#pragma once

#include "../types.hpp"

#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>

IQBlock referenceIQ(const std::string& path);

void streamIQ(
    const std::string& path,
    double sampleRate,
    std::size_t blockSize,
    double tx_duration_ms,
    std::queue<IQBlock>& buffer,
    std::mutex& mutex,
    std::condition_variable& cv,
    bool& finished
);