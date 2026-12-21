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

using IQSample = std::complex<float>;
static_assert(sizeof(IQSample) == 8);
using IQBlock = std::vector<IQSample>;


void streamIQ(
    const std::string& path,
    double sampleRate,
    std::size_t blockSize,
    std::queue<IQBlock>& buffer,
    std::mutex& mutex,
    std::condition_variable& cv,
    bool& finished
) {
    // this will stream in vlues from the iq file into the buffer on a clock, independent thread in main
}