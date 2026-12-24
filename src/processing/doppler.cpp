#include <vector>
#include <numbers>
#include <complex>
#include <stdexcept>

#include "doppler.hpp"
#include "../types.hpp"

DopplerSpectrum dft(const std::vector<IQSample>& samples) {
    int P = samples.size();
    DopplerSpectrum out(P);
    for (int k = 0; k < P; k++) {
        for (int p = 0; p < P ; p++) {
            out[k] += samples[p] * std::polar(1.0f, -2.0f * std::numbers::pi_v<float> * k * p / P);
        }
    }
    return out;
}

// Recursive FFT. Radix 2, samples.size() must be a power of 2
DopplerSpectrum fft(const std::vector<IQSample>& samples) { 
    std::size_t N = samples.size();
    if (N <= 1) { return samples; }
    if (N % 2 != 0) {throw std::invalid_argument("");}

    std::vector<IQSample> E(N / 2);
    std::vector<IQSample> O(N / 2);

    DopplerSpectrum out(N);

    for (int i = 0; i < N / 2; i++) {
        E[i] = samples[2 * i];
        O[i] = samples[2 * i + 1];
    }

    auto even = fft(E);
    auto odd = fft(O);

    for (std::size_t k = 0; k < N / 2; k++) {
        float theta = -2.0f * std::numbers::pi_v<float> * k / N;
        IQSample t = std::polar(1.0f, theta) * odd[k];
        
        out[k] = even[k] + t;
        out[k + N/2] = even[k] - t;
    }

    return out;
}

RangeDopplerCube processDoppler(const CPI& cpiBuffer, int receiverCount, int rangeBinCount) { // cpi[frame/pulse].profiles[receiver][range bin]
    RangeDopplerCube out(receiverCount, std::vector<DopplerSpectrum>(rangeBinCount)); // cube[receiver][range_bin][doppler_bin]
    
    for (int receiver = 0; receiver < receiverCount; receiver++){
        for(int rangeBin = 0; rangeBin < rangeBinCount; rangeBin++) {
            DopplerSpectrum slowTime(cpiBuffer.size());
            for (std::size_t pulse = 0; pulse < slowTime.size(); pulse++) {
                slowTime[pulse] = cpiBuffer[pulse].profiles[receiver][rangeBin];
            }
            DopplerSpectrum dop = fft(slowTime);
            out[receiver][rangeBin] = std::move(dop);
        }
    }

    return out;
}