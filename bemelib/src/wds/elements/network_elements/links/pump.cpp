#include <cassert>
#include <memory>
#include <string>

#include "epanet2_2.h"

#include "beme/wds/utility/epanet/en_help.hpp"

#include "beme/utility/exceptions.hpp"

#include "beme/wds/elements/pattern.hpp"
#include "beme/wds/elements/curve.hpp"
#include "beme/wds/elements/curves.hpp"
#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/link.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/links/pump.hpp"

namespace bevarmejo::wds
{

/*------- Member functions -------*/
// (constructor)

Pump::Pump(const WaterDistributionSystem& wds, const EN_Name_t& name) :
    inherited(wds, name),
    m_init_setting(wds.time_series(label::_CONSTANT_TS)),
    m_power_rating(wds.time_series(label::_CONSTANT_TS)),
    m_energy_cost(wds.time_series(label::_CONSTANT_TS)),
    m_speed_pattern(nullptr),
    m_energy_cost_pattern(nullptr),
    m_pump_curve(nullptr),
    m_efficiency_curve(nullptr),
    m_instant_energy(wds.time_series(label::_RESULTS_TS)),
    m_state(wds.time_series(label::_RESULTS_TS)),
    m_efficiency(wds.time_series(label::_RESULTS_TS))
{ }

// (EPANET constructor)
auto Pump::make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<Pump>
{
    auto p_pump = std::make_unique<Pump>(wds, name);
    p_pump->retrieve_EN_index();
    p_pump->retrieve_EN_properties();

    return std::move(p_pump);
}

/*------- Operators -------*/

/*------- Element access -------*/
const char* Pump::type_name() const
{
    return self_traits::name;
}

unsigned int Pump::type_code() const
{
    return self_traits::code;
}

/*------- Capacity -------*/

/*------- Modifiers -------*/
void Pump::clear_results()
{
    inherited::clear_results();

    m_instant_energy.clear();
    m_state.clear();
    m_efficiency.clear();
}

void Pump::retrieve_EN_properties()
{
    this->_retrieve_EN_properties();

    inherited::retrieve_EN_properties();
}

void Pump::_retrieve_EN_properties()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();

    double val = 0.0;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_INITSETTING, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the pump.",
        "Error originating from the EPANET API while retrieving value: EN_INITSETTING",
        "Pump ID: ", m_name);

    m_init_setting = val;

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_PUMP_POWER, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the pump.",
        "Error originating from the EPANET API while retrieving value: EN_PUMP_POWER",
        "Pump ID: ", m_name);

    m_power_rating = val;

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_PUMP_ECOST, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the pump.",
        "Error originating from the EPANET API while retrieving value: EN_PUMP_ECOST",
        "Pump ID: ", m_name);

    m_energy_cost = val;

    // Assign EN Pattern
    errorcode = EN_getlinkvalue(ph, this->m_en_index, EN_LINKPATTERN, &val);
    assert(errorcode < 100);
    char pattern_id[EN_MAXID+1];
    errorcode = EN_getpatternid(ph, static_cast<int>(val), pattern_id);
    assert(errorcode < 100);
    
    m_speed_pattern = m_wds.get_pattern(pattern_id);
    
    // Assign EN Curves (Pump curve and Efficiency curve)
    errorcode= EN_getlinkvalue(ph, this->m_en_index, EN_PUMP_HCURVE, &val);
    assert(errorcode < 100);
    
    if (val == 0.0)
        m_pump_curve = nullptr;
    else
    {
        char curve_id[EN_MAXID+1];
        errorcode = EN_getcurveid(ph, static_cast<int>(val), curve_id);
        assert(errorcode < 100);

        m_pump_curve = m_wds.get_curve<PumpCurve>(curve_id);
    }

    errorcode = EN_getlinkvalue(ph, this->m_en_index, EN_PUMP_ECURVE, &val);
    assert(errorcode < 100);

    if (val == 0.0)
        m_efficiency_curve = nullptr;
    else
    {
        char curve_id[EN_MAXID+1];
        errorcode = EN_getcurveid(ph, static_cast<int>(val), curve_id);
        assert(errorcode < 100);
        
        m_efficiency_curve = m_wds.get_curve<EfficiencyCurve>(curve_id);
    }
}

void Pump::retrieve_EN_results()
{
    inherited::retrieve_EN_results();

    this->_retrieve_EN_results();
}

void Pump::_retrieve_EN_results()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();
    auto t = m_wds.current_result_time();

    double val;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_ENERGY, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the pump.",
        "Error originating from the EPANET API while retrieving value: EN_ENERGY",
        "Pump ID: ", m_name);

    m_instant_energy.commit(t, val);

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_STATUS, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the pump.",
        "Error originating from the EPANET API while retrieving value: EN_STATUS",
        "Pump ID: ", m_name);

    m_state.commit(t, static_cast<int>(val));

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_PUMP_EFFIC, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the pump.",
        "Error originating from the EPANET API while retrieving value: EN_PUMP_EFFIC",
        "Pump ID: ", m_name);

    m_efficiency.commit(t, val);

    // Note on conversions:
    // // Instantenous Energy is always in kW (even if they say kWh)        
    // // Status is dimensionless
    // // Efficiency is dimensionless
}

} // namespace bevarmejo::wds
