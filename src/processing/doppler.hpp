#pragma once

#include <vector>

#include "../types.hpp"

using DoppleSpectrum = std::vector<IQSample>;

DoppleSpectrum dft(const std::vector<IQSample>& samples);

DoppleSpectrum fft(const std::vector<IQSample>& samples);