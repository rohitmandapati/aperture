#pragma once

#include <vector>

#include "../types.hpp"

using DopplerSpectrum = std::vector<IQSample>;

using RangeDopplerCube = std::vector<std::vector<DopplerSpectrum>>; // cube[receiver][range_bin][doppler-ed]

DopplerSpectrum dft(const std::vector<IQSample>& samples);

DopplerSpectrum fft(const std::vector<IQSample>& samples);

RangeDopplerCube processDoppler(const CPI& cpiBuffer, const int receiverCount, int rangeBinCount);