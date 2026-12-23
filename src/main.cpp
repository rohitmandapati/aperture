#include <fstream>
#include <iostream>
#include <complex>
#include <vector>
#include <queue>
#include <mutex>
#include <thread>
#include <condition_variable>
#include "io/reader.cpp"


using IQSample = std::complex<float>;
using IQBlock = std::vector<IQSample>;

const std::string FILE_PATH = "data/test.iq";
const double SAMPLE_RATE = 4000;
const std::size_t BLOCK_SIZE = 40;
const double TX_DURATION_MS = 775;
const double RX_DURATION_MS = 25;

int main() {
    std::queue<IQBlock> buffer;
    std::mutex mutex;
    std::condition_variable cv;

    bool finished = false;

    // launching streaming thread
    auto start = std::chrono::steady_clock::now();

    std::thread reader([&]() {
        streamIQ(
            FILE_PATH,
            SAMPLE_RATE,
            BLOCK_SIZE,
            TX_DURATION_MS,
            RX_DURATION_MS,
            buffer,
            mutex,
            cv,
            finished,
        );
    });

    // consumer loop for buffer
    while (true) {
        std::unique_lock<std::mutex> lock(mutex);

        cv.wait(lock, [&]() { return !buffer.empty() || finished; });

        if (buffer.empty() && finished) { break; }

        IQBlock block = std::move(buffer.front());
        buffer.pop();

        lock.unlock();

        // Future processing chain goes here.
        std::cout << "Received " << block.size() << " samples\n";

        auto elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start
        ).count();

        std::cout << "Received at " << elapsed << " ms\n";
    }

    reader.join();

    return 0;
}