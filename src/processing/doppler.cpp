#include <vector>
#include <numbers>

#include "doppler.hpp"
#include "../types.hpp"

DoppleSpectrum dft(const std::vector<IQSample>& samples) {
    int P = samples.size();
    DoppleSpectrum out(P);
    for (int k = 0; k < P; k++) {
        for (int p = 0; p < P ; p++) {
            out[k] += samples[p] * std::polar(1.0f, -2.0f * std::numbers::pi_v<float> * k * p / P);
        }
    }
    return out;
}