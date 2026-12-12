#ifndef BEMELIB_WDS_ELEMENTS_CURVES_HPP
#define BEMELIB_WDS_ELEMENTS_CURVES_HPP

#include "beme/wds/elements/curve.hpp"

namespace bevarmejo::wds
{

struct _GC_ { };
using GenericCurve = SpecificCurve<double, double, _GC_>;
template <>
struct TypeTraits<GenericCurve>
{
    static constexpr const char* name = "GenericCurve";
    static constexpr const int code = 121;
    static constexpr bool is_EN_complete = true;
};

using Level = double;
using Volume = double;
struct _VC_ { };
using VolumeCurve = SpecificCurve<Level, Volume, _VC_>;
template <>
struct TypeTraits<VolumeCurve>
{
    static constexpr const char* name = "VolumeCurve";
    static constexpr const int code = 221;
    static constexpr bool is_EN_complete = true;
};

using Flow = double;
using Head = double;
struct _PHC_ { };
using PumpCurve = SpecificCurve<Flow, Head, _PHC_>;
template <>
struct TypeTraits<PumpCurve>
{
    static constexpr const char* name = "PumpCurve";
    static constexpr const int code = 321;
    static constexpr bool is_EN_complete = true;
};

using Efficiency = double;
struct _EC_ { };
using EfficiencyCurve = SpecificCurve<Flow, Efficiency, _EC_>;
template <>
struct TypeTraits<EfficiencyCurve>
{
    static constexpr const char* name = "EfficiencyCurve";
    static constexpr const int code = 421;
    static constexpr bool is_EN_complete = true;
};

struct _HLC_ { };
using HeadlossCurve = SpecificCurve<Flow, Head, _HLC_>;
template <>
struct TypeTraits<HeadlossCurve>
{
    static constexpr const char* name = "HeadlossCurve";
    static constexpr const int code = 521;
    static constexpr bool is_EN_complete = true;
};
} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_CURVES_HPP