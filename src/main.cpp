#include <fstream>
#include <iostream>
#include <complex>
#include <vector>
#include <queue>
#include <mutex>
#include <thread>
#include <condition_variable>
#include "io/reader.hpp"
#include "processing/matched_filter.hpp"
#include "processing/doppler.hpp"

#include <types.hpp>

// =============================================================
//              MODIFY THESE TO CHANGE DATA USED

// file config
const std::vector<std::string> FILE_PATHS = {
    "data/crossing/rx_0.iq",
    "data/crossing/rx_1.iq",
    "data/crossing/rx_2.iq"
};
const std::string REFERENCE_FILE_PATH = "data/crossing/reference.iq"; // single chirp reference

// sampling config
const double SAMPLE_RATE = 4000;
const double TX_DURATION_MS = 25;
const double RX_DURATION_MS = 775;

// CPI config
constexpr std::size_t CPI_SIZE = 16;
constexpr std::size_t HOP_SIZE = 1;

// =============================================================

static_assert(HOP_SIZE > 0 && HOP_SIZE <= CPI_SIZE && SAMPLE_RATE > 0 && TX_DURATION_MS > 0 && RX_DURATION_MS > 0);

const int receiverCount = FILE_PATHS.size();
const std::size_t BLOCK_SIZE = SAMPLE_RATE * RX_DURATION_MS / 1000.0;
const IQBlock referenceIQBlock = std::move(referenceIQ(REFERENCE_FILE_PATH));

int main() {
    std::vector<ReceiverBuffer> receiverBuffers(receiverCount);

    // launching streaming thread
    auto start = std::chrono::steady_clock::now();

    std::vector<std::thread> readers;
    for (int i = 0; i < receiverCount; i++) {
        readers.emplace_back([&, i]() {
            streamIQ(
                FILE_PATHS[i],
                SAMPLE_RATE,
                BLOCK_SIZE,
                TX_DURATION_MS,
                // RX_DURATION_MS,
                receiverBuffers[i].buffer,
                receiverBuffers[i].mutex,
                receiverBuffers[i].cv,
                receiverBuffers[i].finished
            );
        });
    }

    //setup
    CPI cpiBuffer;

    // cpiBuffer.reserve(1000); // explore this later

    // consumer loop for buffer
    while (true) {
        IQFrame frame;
        frame.blocks.resize(receiverCount);

        int curr = 0;
        for (auto& receiver : receiverBuffers) 
        {
            std::unique_lock<std::mutex> lock(receiver.mutex);
            receiver.cv.wait(lock, [&]() { return !receiver.buffer.empty() || receiver.finished; });
            if (receiver.buffer.empty() && receiver.finished) { break; }

            IQBlock block = std::move(receiver.buffer.front());
            receiver.buffer.pop();

            lock.unlock();

            frame.blocks[curr] = std::move(block);

            curr++;
        }

        if (curr != receiverCount) {
            break;
        }

        // CPI forming
        RangeFrame rangeFrame = matchedFilter(frame, referenceIQBlock);
        if (cpiBuffer.size() >= CPI_SIZE) {
            int i = HOP_SIZE;
            while (i > 0) {
                cpiBuffer.pop_front();
                i--;
            }
        }
        cpiBuffer.push_back(std::move(rangeFrame));
        
        if (cpiBuffer.size() == CPI_SIZE) {
            // cpi[frame].profiles[receiver][range bin]
            auto cube = processDoppler(cpiBuffer, receiverCount, cpiBuffer.front().profiles.front().size()); // cube[receiver][range_bin][doppler_bin]
            
            RangePowerCube power(receiverCount, std::vector<PowerSpectrum>(cube.front().size(), std::vector<float>(cube.front().front().size()) ));
            for(int i = 0; i < receiverCount; i++) {
                for (int j = 0; j < cube.front().size(); j++) {
                    for (int k = 0; k < cube.front().front().size(); k++) {
                        power[i][j][k] = std::norm(cube[i][j][k]);
                    }
                }
            }

        }


    }

    for (auto& reader : readers) {
        reader.join();
    }

    return 0;
}