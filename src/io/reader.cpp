#include <fstream>
#include <iostream>
#include <complex>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <chrono>
#include <string>
#include <utility>

#include <reader.hpp>

// Non-threaded reading of a reference file, returns a block for the chirp reference
IQBlock referenceIQ(
    const std::string& path
) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        std::cerr << "Failed to open reference file";
        return {};
    }

    std::size_t byte_count = static_cast<std::size_t>(file.tellg());
    IQBlock out(byte_count / sizeof(IQSample));

    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char*>(out.data()), byte_count)) {
        std::cerr << "Cannot read file";
        return {};
    } 
    
    return out;
}


void streamIQ(
    const std::string& path,
    double sampleRate,
    std::size_t blockSize,
    double tx_duration_ms,
    // double rx_duration_ms,
    std::queue<IQBlock>& buffer,
    std::mutex& mutex,
    std::condition_variable& cv,
    bool& finished
) {
    std::ifstream file(path, std::ios::binary);

    if (!file.is_open()){
        std::cerr << "Failed to open file";
        {
            std::lock_guard<std::mutex> lock(mutex);
            finished = true;
        }
        cv.notify_all();
        return;
    }

    std::size_t bytesPerBlock = (blockSize * sizeof(IQSample));

    auto nextTime = std::chrono::steady_clock::now();
    const auto blockDuration = std::chrono::duration<double>(static_cast<double>(blockSize) / sampleRate);
    const auto txDuration = (std::chrono::duration<double, std::milli>(tx_duration_ms));

    do 
    {
        IQBlock block(blockSize);

        file.read(reinterpret_cast<char*>(block.data()), bytesPerBlock);

        if ((file.fail() && !file.eof()) || file.bad()) {
            std::cerr << "Failed byte reads";
            break;
        }
        std::streamsize bytes = file.gcount();
        if (bytes == 0 && file.eof()) {
            break; 
        }
        if (bytes % sizeof(IQSample) != 0) {
            std::cerr << "Incomplete sample read";
            break;
        }
        bool shortened = false;
        if (static_cast<size_t>(bytes) < bytesPerBlock) {
            shortened = true;
            auto shortenedblockDuration = std::chrono::duration<double>(static_cast<double>(bytes / sizeof(IQSample)) / sampleRate);
            nextTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(shortenedblockDuration);

            block.resize(bytes / sizeof(IQSample));
        }

        if (!shortened) {
            nextTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(blockDuration);
        }

        nextTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(txDuration); // this assumes each block transmits one frame

        std::this_thread::sleep_until(nextTime);
        
        {
            std::lock_guard<std::mutex> lock(mutex); 
            buffer.push(std::move(block));
        }
        cv.notify_one();

    } while (true);

    {
        std::lock_guard<std::mutex> lock(mutex);
        finished = true;
        cv.notify_all();
    }

    return;
}