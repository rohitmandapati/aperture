#include <fstream>
#include <iostream>
#include <complex>
#include <vector>
#include <queue>
#include <mutex>
#include <thread>
#include <condition_variable>
#include "io/reader.cpp"

#include <types.hpp>

// =============================================================
//              MODIFY THESE TO CHANGE DATA USED


const std::vector<std::string> FILE_PATHS = {
    "data/crossing/rx_0.iq",
    "data/crossing/rx_1.iq",
    "data/crossing/rx_2.iq"
};

const std::string REFERENCE_FILE_PATH = "data/crossing/reference.iq"; // single chirp reference

const double SAMPLE_RATE = 4000;
const double TX_DURATION_MS = 25;
const double RX_DURATION_MS = 775;

// =============================================================

const int receiverCount = FILE_PATHS.size();
const std::size_t BLOCK_SIZE = SAMPLE_RATE * RX_DURATION_MS / 1000.0;
const IQBlock referenceIQBlock = std::move(referenceIQ(REFERENCE_FILE_PATH));

struct ReceiverBuffer {
    std::queue<IQBlock> buffer;
    std::mutex mutex;
    std::condition_variable cv;
    bool finished = false;
};

struct IQFrame {
    std::vector<IQBlock> blocks;
};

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

        // Future processing chain goes here.

        RangeFrame rangeFrame = matchedFilter(frame, referenceIQBlock);

        cpiBuffer.emplace_back();

    }

    for (auto& reader : readers) {
        reader.join();
    }

    return 0;
}