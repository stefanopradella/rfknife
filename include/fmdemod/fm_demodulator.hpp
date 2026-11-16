#pragma once

#include <complex>
#include <vector>

class FMDemodulator {
public:
	std::vector<float> process(const std::vector<std::complex<float>>& iq);

private:
	std::complex<float> previousSample_{};
	bool hasPreviousSample_ = false;
};
