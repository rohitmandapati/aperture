#include <complex>
#include <vector>

using IQSample = std::complex<float>;
using IQBlock = std::vector<IQSample>;
struct IQFrame {
    std::vector<IQBlock> blocks;
};
using RangeProfile = std::vector<IQSample>;

struct RangeFrame {
    std::vector<RangeProfile> profiles;
};

RangeProfile _matchedFilter(
    const IQBlock& received,
    const IQBlock& reference
) {
    std::size_t rx_samples = received.size();
    std::size_t tx_samples = reference.size();

    if (tx_samples == 0 || tx_samples > rx_samples) { return {}; }

    RangeProfile out(rx_samples - tx_samples + 1);

    for (int j = 0; j < out.size(); j++) {
        std::complex<float> sum = 0;
        for (int k = 0; k < tx_samples; k++) {
            sum += (std::conj(reference[k]) * (received[j+k]));
        }
        out[j] = sum;
    }
    return out;
};

RangeFrame matchedFilter(const IQFrame& frame, const IQBlock& reference) {
    RangeFrame out;
    out.profiles.resize(frame.blocks.size());

    for (int i = 0; i < frame.blocks.size(); i++) {
        out.profiles[i] = std::move(_matchedFilter(frame.blocks[i], reference));
    }
    return out;
}