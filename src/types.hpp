#pragma once

#include <complex>
#include <vector>
#include <deque>

using IQSample = std::complex<float>;
static_assert(sizeof(IQSample) == 8);

using IQBlock = std::vector<IQSample>;
using RangeProfile = std::vector<IQSample>;

struct IQFrame {
    std::vector<IQBlock> blocks;
};

struct RangeFrame {
    std::vector<RangeProfile> profiles;
};

using CPI = std::deque<RangeFrame>;
// cpi[frame].profiles[receiver][range bin]

struct ReceiverBuffer {
    std::queue<IQBlock> buffer;
    std::mutex mutex;
    std::condition_variable cv;
    bool finished = false;
};

using PowerSpectrum = std::vector<float>;
using RangePowerCube = std::vector<std::vector<PowerSpectrum>>;