#include <memory>

#include "epanet2_2.h"
#include "types.h"

#include "beme/utility/exceptions.hpp"

#include "beme/simulation/hyd_sim_settings.hpp"
#include "beme/simulation/solvers/epanet/hydraulic.hpp"

namespace bevarmejo::sim::solvers::epanet
{

/*------- Member functions -------*/
// (constructor)
HydSimSettings::HydSimSettings() :
    inherited(),
    m_report_resolution_s(resolution() > horizon() ? resolution() : horizon()),
    m_wdm(std::make_unique<DemandDrivenAnalysis>()),
    m_demand_multiplier(1.0)
{ }

HydSimSettings::HydSimSettings(const HydSimSettings& other) :
    inherited(other),
    m_report_resolution_s(other.m_report_resolution_s),
    m_wdm(other.m_wdm ? other.m_wdm->clone() : nullptr),
    m_demand_multiplier(other.m_demand_multiplier)
{ }

HydSimSettings& HydSimSettings::operator=(const HydSimSettings& other)
{
    if (this != &other) {
        inherited::operator=(other);
        m_report_resolution_s = other.m_report_resolution_s;
        m_wdm = other.m_wdm ? other.m_wdm->clone() : nullptr;
        m_demand_multiplier = other.m_demand_multiplier;
    }
    return *this;
}

auto HydSimSettings::report_resolution() const noexcept -> time_t
{
    return m_report_resolution_s;
}

auto HydSimSettings::demand_multiplier() const noexcept -> double
{
    return m_demand_multiplier;
}

auto HydSimSettings::report_resolution(time_t a_resolution) -> HydSimSettings&
{
    beme_throw_if(a_resolution <= 0, std::invalid_argument,
        "Impossible to set the resolution of the reporting.",
        "The resolution must be a positive number.",
        "Resolution: ", a_resolution);

    m_report_resolution_s = a_resolution;

    return *this;
}

auto HydSimSettings::demand_driven_analysis() -> HydSimSettings&
{
    m_wdm = std::make_unique<DemandDrivenAnalysis>();

    return *this;
}

auto HydSimSettings::pressure_driven_analysis(
    const double a_minimum_pressure_m,
    const double a_required_pressure_m,
    const double a_pressure_exponent
) -> HydSimSettings&
{
    m_wdm = std::make_unique<PressureDrivenAnalysis>(
        a_minimum_pressure_m,
        a_required_pressure_m,
        a_pressure_exponent
    );

    return *this;
}

auto HydSimSettings::demand_multiplier(double a_multiplier) -> HydSimSettings&
{
    beme_throw_if(a_multiplier < 0.0, std::invalid_argument,
        "Impossible to set the global water demand multiplier.",
        "The multiplier must be a non-negative number.",
        "Multiplier: ", a_multiplier);

    m_demand_multiplier = a_multiplier;

    return *this;
}

auto HydSimSettings::apply_water_demand_model(EN_Project a_ph) const -> void {
    // If uses DDA
    if (dynamic_cast<const DemandDrivenAnalysis*>(m_wdm.get()) != nullptr) {
        int errorcode = EN_setdemandmodel(a_ph, EN_DDA, 0.0, 0.0, 0.0);
        beme_throw_if_EN_error(errorcode,
            "Impossible to apply hydraulic settings.",
            "Failed to set the simulation to Demand Driven Analysis (DDA)."
        );
        return;
    }
    
    // otherwise we are using PDA
    assert(dynamic_cast<const PressureDrivenAnalysis*>(m_wdm.get()) != nullptr);
    auto pda = dynamic_cast<const PressureDrivenAnalysis*>(m_wdm.get());

    auto mp = pda->minimum_pressure_m();
    auto rp = pda->required_pressure_m();
    auto pe = pda->pressure_exponent();

    // If the units are US, pressures must be in PSI
    if (a_ph->parser.Unitsflag == US) {
        mp = mp / MperFT * PSIperFT;
        rp = rp / MperFT * PSIperFT;
    }
    
    int errorcode = EN_setdemandmodel(
        a_ph, EN_PDA,
        mp,
        rp,
        pe
    );
    beme_throw_if_EN_error(errorcode,
        "Impossible to apply hydraulic settings.",
        "Failed to set the simulation to Pressure Driven Analysis (PDA).",
        "Minimum pressure: ", pda->minimum_pressure_m(), " m",
        "Required pressure: ", pda->required_pressure_m(), " m",
        "Exponent: ", pda->pressure_exponent(), "."
    );
    return;

}

auto HydSimSettings::apply_to(EN_Project a_ph) const -> void {
    beme_throw_if(a_ph == nullptr, std::invalid_argument,
        "Impossible to apply hydraulic settings.",
        "The EN Project object is not valid."
    );

    // Let's set the options...
    int errorcode = EN_settimeparam(a_ph, EN_DURATION, horizon());
    beme_throw_if_EN_error(errorcode,
        "Impossible to apply hydraulic settings.",
        "Failed to set the simulation duration.",
        "Duration: ", horizon(), " s."
    );

    errorcode = EN_settimeparam(a_ph, EN_HYDSTEP, resolution());
    beme_throw_if_EN_error(errorcode,
        "Impossible to apply hydraulic settings.",
        "Failed to set the simulation hydraulic time step.",
        "Resolution: ", resolution(), " s."
    );

    errorcode = EN_settimeparam(a_ph, EN_STARTTIME, start_time());
    beme_throw_if_EN_error(errorcode,
        "Impossible to apply hydraulic settings.",
        "Failed to set the simulation start time.",
        "Start time: ", start_time(), " s."
    );

    errorcode = EN_settimeparam(a_ph, EN_REPORTSTEP, report_resolution());
    beme_throw_if_EN_error(errorcode,
        "Impossible to apply hydraulic settings.",
        "Failed to set the reporting time step.",
        "Report resolution: ", report_resolution(), " s."
    );

    apply_water_demand_model(a_ph);

    errorcode = EN_setoption(a_ph, EN_DEMANDMULT, demand_multiplier());
    beme_throw_if_EN_error(errorcode,
        "Impossible to apply hydraulic settings.",
        "Failed to set the network demand multiplier.",
        "Demand multiplier: ", demand_multiplier(), " s."
    );
}

// Forward declaration of the internal functions
namespace detail
{
void prepare_internal_solver(
    bevarmejo::WaterDistributionSystem& a_wds,
    const HydSimSettings& a_settings
);
void retrieve_results(
    const int errorcode,
    const time_t t,
    bevarmejo::WaterDistributionSystem& a_wds,
    HydSimResults& res
);
void release_internal_solver(
    bevarmejo::WaterDistributionSystem& a_wds
) noexcept;
} // namespace detail

auto solve_hydraulics(bevarmejo::WaterDistributionSystem& a_wds, const HydSimSettings& a_settings) -> HydSimResults
{
    // Reset previous results and allocate memory for the new ones
    a_wds.clear_results();
    a_wds.result_time_series().reset();

    auto ph = a_wds.ph();
    
    a_wds.result_time_series().reserve(a_settings.n_steps());

    auto res = HydSimResults(a_wds.result_time_series());

    detail::prepare_internal_solver(a_wds, a_settings);

    // Run the simulation
    time_t t = 0; // current time
    time_t delta_t = 0; // real hydraulic time step

    do
    {
        int errorcode = EN_runH(ph, &t);

        // If you save only the reporting time steps (as EPANET and wntr do) instead of all hydraulic steps,
        // you may get an incorrect estimate of the energy leaving the system. This happens because EPANET
        // can insert extra time steps in the simulation. When energy is calculated as Flow x Head x TimeStep,
        // the TimeStep used is the reporting one, while Flow and Head are values at the beginning of the reported period.
        // The correct calculation should sum (Flow x Head x HydraulicTimeStep) for all intermediate hydraulic time steps.
        // This is correctly done for the ENERGY property in EPANET, but if you compute any metric integrating through time 
        // a variable of a network element (e.g., the volume of undelivered demand of a node), you will get a wrong estimate.
        // Until v24.04.00, the default behaviour was to save only the reporting time steps.

        detail::retrieve_results(errorcode, t, a_wds, res);

        // In early termination mode, a warning is sufficient to stop the simulation.
        // (This may be useful to save some runtime for very bad solutions.)
        // Otherwise, the simulation will stop only if a memory error occurs.
        if (errorcode > (a_settings.should_terminate_early() ? 0 : 100))
        {
            break;
        }
      
        errorcode = EN_nextH(ph, &delta_t);
        assert(errorcode < 100);
    }
    while (delta_t > 0);

    detail::release_internal_solver(a_wds);

    return res;
}

auto is_successful(const HydSimResults& a_result) noexcept -> bool
{
    for (const auto& [t, v] : a_result)
    {
        if (v != 0)
        {
            return false;
        }
    }

    return true;
}

auto is_successful_with_warnings(const HydSimResults& a_result) noexcept -> bool
{
    for (const auto& [t, v] : a_result)
    {
        if (v > 100)
        {
            return false;
        }
    }

    return true;
}

auto save_inp(
    const WaterDistributionSystem& a_wds,
    const sim::solvers::epanet::HydSimSettings& a_settings,
    const fsys::path a_path
) -> void {

    a_settings.apply_to(a_wds.ph());

    int errorcode = EN_saveinpfile(
        a_wds.ph(),
        a_path.string().c_str()
    );
	
    beme_throw_if_EN_error(errorcode,
        "Error while saving the water distribution system object as EPANET inp file",
        "Unknown reason."
    );

	bevarmejo::io::stream_out(std::cout,
		"EPANET '.inp' file saved in: ",
		a_path.string(),
		"\n"
	);
}

auto detail::prepare_internal_solver(bevarmejo::WaterDistributionSystem& a_wds, const HydSimSettings& a_settings) -> void
{
    auto ph = a_wds.ph();

    a_settings.apply_to(ph);
    
    int errorcode = EN_openH(ph);
    assert(errorcode <= 100);
    
    errorcode = EN_initH(ph, 10);
    assert(errorcode <= 100);
}

void detail::retrieve_results(const int errorcode, const time_t t, bevarmejo::WaterDistributionSystem& a_wds, HydSimResults& res)
{
    // First we need to add the time to the time series of results.
    // Then I can add the value to all the QuantitySeries linked to that result.
    a_wds.result_time_series().commit(t);

    res.commit(t, errorcode);

    for (auto&& [id, node] : a_wds.nodes())
    {
        node.retrieve_EN_results();
    }

    for (auto&& [id, link] : a_wds.links())
    {
        link.retrieve_EN_results();
    }

    // TODO: check that all results were actually retrieve, some try catch blocks and noexcept this function.

    return;
}

auto detail::release_internal_solver(bevarmejo::WaterDistributionSystem& a_wds) noexcept -> void
{
    auto ph = a_wds.ph();
    int errorcode = EN_closeH(ph);
    assert(errorcode < 100);
}

} // namespace bevarmejo::sim::solvers::epanet
