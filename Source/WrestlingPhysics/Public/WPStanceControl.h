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
// A bounded projected inverted-pendulum horizon (SI); invalid data is rejected.
inline double CaptureHorizonSeconds(double HeightM)
{
    if (!std::isfinite(HeightM) || HeightM <= 0.0) return 0.0;
    return std::sqrt(std::clamp(HeightM, 0.3, 1.3) / 9.81);
}

// Fixed 120 Hz diagnostic filter, reset at the start of each transfer.
// Raw contact and raw stance load remain mandatory even with smoothed loads.
struct TransferFilter
{
    double StanceN = 0.0, TotalN = 0.0;
    int ReadyTicks = 0;
    void Reset() { StanceN = TotalN = 0.0; ReadyTicks = 0; }
    bool Tick(bool Contact, double RawStanceN, double RawSwingN, double WeightN,
              double PatchDistanceM, double Ratio, double MinRawN = 25.0)
    {
        const double RawTotal = RawStanceN + RawSwingN;
        if (!Contact || !std::isfinite(RawTotal) || RawStanceN < 0 || RawSwingN < 0 ||
            !std::isfinite(WeightN) || WeightN <= 0 || !std::isfinite(PatchDistanceM) ||
            PatchDistanceM < 0 || !std::isfinite(Ratio) || Ratio < 0.5 || Ratio > 0.95 ||
            !std::isfinite(MinRawN) || MinRawN < 0)
        {
            Reset();
            return false;
        }
        StanceN += 0.2 * (RawStanceN - StanceN);
        TotalN += 0.2 * (RawTotal - TotalN);
        const bool Ready = RawStanceN >= MinRawN && TotalN >= 0.5 * WeightN &&
            StanceN >= Ratio * TotalN && PatchDistanceM < 0.08;
        ReadyTicks = Ready ? std::min(ReadyTicks + 1, 6) : 0;
        return ReadyTicks >= 6;
    }
};
}
