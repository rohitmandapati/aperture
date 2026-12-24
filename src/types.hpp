#pragma once

#include <complex>
#include <vector>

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

using CPI = std::vector<RangeFrame>;