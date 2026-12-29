#pragma once
#include <algorithm>
#include <cmath>

// Engine-independent bounded feedback, SI units. No contact estimation here.
namespace WPStanceControl
{
inline double LandingDampingN(double FootVerticalMps, double PelvisVerticalMps,
                              double Gain = 45.0, double Limit = 90.0)
{
    if (!std::isfinite(FootVerticalMps) || !std::isfinite(PelvisVerticalMps) ||
        !std::isfinite(Gain) || !std::isfinite(Limit) || Gain < 0 || Limit < 0 ||
        FootVerticalMps >= 0.0) return 0.0;
    return std::clamp((PelvisVerticalMps - FootVerticalMps) * Gain, 0.0, Limit);
}
inline bool TransferReady(double StanceN, double SwingN, double WeightN,
                          double CaptureErrorM, double Ratio)
{
    if (!std::isfinite(StanceN) || !std::isfinite(SwingN) || !std::isfinite(WeightN) ||
        !std::isfinite(CaptureErrorM) || !std::isfinite(Ratio) ||
        StanceN < 0 || SwingN < 0 || WeightN <= 0 ||
        CaptureErrorM < 0 || Ratio < 0.5 || Ratio > 0.95) return false;
    const double Total = StanceN + SwingN;
    return std::isfinite(Total) && Total >= 0.5 * WeightN &&
        StanceN >= Ratio * Total && CaptureErrorM < 0.20;
}
}
