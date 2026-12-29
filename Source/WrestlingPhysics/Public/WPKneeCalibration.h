#pragma once
#include <algorithm>
#include <cmath>

namespace WPKneeCalibration
{
constexpr double Pi=3.14159265358979323846;
struct Bend
{
    double FlexDegrees=0.0;
    double LateralFraction=0.0;
    bool Valid=false;
};
// Input is the distal/down vector of the shin in the thigh's calibrated rest frame.
// Forward X, lateral Y and Down are anatomical coordinates, not engine Euler angles.
// Negative forward displacement corresponds to positive knee flexion (posterior bend).
inline Bend Measure(double Forward,double Lateral,double Down)
{
    if(!std::isfinite(Forward)||!std::isfinite(Lateral)||!std::isfinite(Down)) return {};
    const double Sagittal=std::hypot(Forward,Down);
    const double Length=std::hypot(Sagittal,Lateral);
    if(!std::isfinite(Length)||Length<1e-8||Sagittal<1e-8) return {};
    return {std::atan2(-Forward,Down)*180.0/Pi,std::abs(Lateral)/Length,true};
}
// For the diagnostic solver, not a medical range or a Chaos joint limit.
inline double ClampTargetDegrees(double Flex)
{
    return std::isfinite(Flex)?std::clamp(Flex,0.0,85.0):0.0;
}
}
