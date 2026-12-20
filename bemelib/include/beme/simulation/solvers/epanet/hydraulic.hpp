#ifndef BEMELIB_SIMULATION_SOLVERS_EPANET_HYDRAULIC_HPP
#define BEMELIB_SIMULATION_SOLVERS_EPANET_HYDRAULIC_HPP


#include "beme/wds/water_distribution_system.hpp"
#include "beme/simulation/hyd_sim_settings.hpp"

#include "beme/simulation/solvers/epanet/water_demand_modelling.hpp"

namespace bevarmejo::sim::solvers::epanet
{

class HydSimSettings final : public bevarmejo::sim::HydSimSettings
{
/*------- Member types -------*/
private:
    using inherited = bevarmejo::sim::HydSimSettings;
public:
    using time_t = inherited::time_t;

/*------- Member objects -------*/
private:
    time_t m_report_resolution_s;  // Step of the reporting in EPANET

    std::unique_ptr<WaterDemandModel> m_wdm; // Water Demand Model object (DDA or PDA).

    double m_demand_multiplier = 1.; // Global water demand multiplier (applied when preparing the matrices to solve).

/*------- Member functions -------*/
// (constructor)
public:
    HydSimSettings();
    HydSimSettings(const HydSimSettings&);
    HydSimSettings(HydSimSettings&&) noexcept = default;

// (destructor)
public:
    ~HydSimSettings() = default;

// operator=
public:
    HydSimSettings& operator=(const HydSimSettings&);
    HydSimSettings& operator=(HydSimSettings&&) noexcept = default;

/*--- Element access ---*/
public:
    auto report_resolution() const noexcept -> time_t;

    auto demand_multiplier() const noexcept -> double;

/*--- Modifiers ---*/
public:
    auto report_resolution(time_t a_resolution) -> HydSimSettings&;

    auto demand_driven_analysis() -> HydSimSettings&;
    auto pressure_driven_analysis(
        const double a_minimum_pressure_m,
        const double a_required_pressure_m,
        const double a_pressure_exponent
    ) -> HydSimSettings&;

    auto demand_multiplier(double a_multiplier) -> HydSimSettings&;

/*--- Methods ---*/
public:
    auto apply_water_demand_model(EN_Project a_ph) const -> void;

    auto apply_to(EN_Project a_ph) const -> void;

}; // class HydSimSettings

using HydSimResults = bevarmejo::wds::aux::QuantitySeries<int>;
HydSimResults solve_hydraulics(
    bevarmejo::WaterDistributionSystem& a_wds,
    const bevarmejo::sim::solvers::epanet::HydSimSettings& a_settings
);

bool is_successful(const HydSimResults& a_results) noexcept;
bool is_successful_with_warnings(const HydSimResults& a_results) noexcept;

auto save_inp(
    const WaterDistributionSystem& a_wds,
    const sim::solvers::epanet::HydSimSettings& a_settings,
    const fsys::path a_path
) -> void;

} // namespace bevarmejo::sim::solvers::epanet

#endif // BEMELIB_SIMULATION_SOLVERS_EPANET_HYDRAULIC_HPP
