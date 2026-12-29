#pragma once
// Engine-independent sagittal two-link solver. Units may be cm or m, consistently.
// Angles in radians: positive thigh points forward; positive knee flexion folds shin backward.
#include <algorithm>
#include <cmath>

namespace WPLegIK
{
struct Solution
{
    double Thigh = 0.0, Flex = 0.0, AnkleX = 0.0, AnkleDown = 0.0;
    bool Valid = false;
};
inline Solution Solve(double X, double Down, double Upper, double Lower)
{
    constexpr double Pi = 3.14159265358979323846;
    constexpr double MinFlex = 5.0 * Pi / 180.0, MaxFlex = 85.0 * Pi / 180.0;
    constexpr double MaxHip = 45.0 * Pi / 180.0;
    if (!std::isfinite(X) || !std::isfinite(Down) || !std::isfinite(Upper) ||
        !std::isfinite(Lower) || Upper <= 0.0 || Lower <= 0.0 ||
        Upper > 1e6 || Lower > 1e6 || Upper < 1e-6 || Lower < 1e-6)
        return {};
    const double Length = std::hypot(X, Down);
    if (!std::isfinite(Length)) return {};
    const auto Reach = [=](double Flex) {
        return std::sqrt(Upper*Upper + Lower*Lower + 2.0*Upper*Lower*std::cos(Flex));
    };
    const double D = std::clamp(Length, Reach(MaxFlex), Reach(MinFlex));
    const double Flex = std::acos(std::clamp((D*D-Upper*Upper-Lower*Lower)/(2.0*Upper*Lower), -1.0, 1.0));
    const double Offset = std::atan2(Lower*std::sin(Flex), Upper+Lower*std::cos(Flex));
    const double Heading = Length > 1e-8 ? std::atan2(X, Down) : 0.0;
    const double Hip = std::clamp(Heading+Offset, -MaxHip, MaxHip);
    return {Hip, Flex, Upper*std::sin(Hip)+Lower*std::sin(Hip-Flex),
        Upper*std::cos(Hip)+Lower*std::cos(Hip-Flex), true};
}
}
