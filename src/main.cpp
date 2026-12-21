#include <fstream>
#include <iostream>
#include <complex>
#include <vector>
#include <queue>
#include <mutex>
#include <thread>
#include <conditional_variable>


using IQSample = std::complex<float>;
using IQBlock = std::vector<IQSample>;

const std::string FILE_PATH = "data/crossing/sample.iq";
const double SAMPLE_RATE = 4000;
const std::size_t BLOCK_SIZE = 1024;

int main() {
    std::queue<IQBlock> buffer;
    std::mutex mutex;
    std::condition_variable cv;

    bool finished = false;

    std::thread reader([&]() {
        streamIQ(
            FILE_PATH,
            SAMPLE_RATE,
            BLOCK_SIZE,
            buffer,
            mutex,
            cv,
            finished
        );
    });

    while (true) {
        std::unique_lock<std::mutex> lock(mutex);

        cv.wait(lock, [&]() {
            return !buffer.empty() || finished;
        });

        if (buffer.empty() && finished) {
            break;
        }

        IQBlock block = std::move(buffer.front());
        buffer.pop();

        lock.unlock();

        // Future processing chain goes here.
        std::cout << "Received " << block.size() << " samples\n";
    }

    reader.join();

    return 0;
}