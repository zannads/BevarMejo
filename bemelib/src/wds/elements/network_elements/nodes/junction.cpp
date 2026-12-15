#include <cassert>
#include <string>
#include <unordered_map>

#include "epanet2_2.h"
#include "types.h"

#include "beme/wds/utility/epanet/en_help.hpp"

#include "beme/wds/elements/pattern.hpp"
#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/node.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/nodes/junction.hpp"

namespace bevarmejo::wds
{

/*------- Member functions -------*/
// (constructor)
Junction::Junction(const WaterDistributionSystem& wds, const EN_Name_t& name) :
    inherited(wds, name),
    m_demands(),
    m_demand(wds.time_series(label::_RESULTS_TS)),
    m_consumption(wds.time_series(label::_RESULTS_TS)),
    m_undelivered_demand(wds.time_series(label::_RESULTS_TS))
{ }

// (EPANET constructor)
auto Junction::make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<Junction>
{
    auto p_junction = std::make_unique<Junction>(wds, name);
    p_junction->retrieve_EN_index();
    p_junction->retrieve_EN_properties();

    return std::move(p_junction);
}

/*------- Operators -------*/

/*------- Element access -------*/
// === Read/Write properties ===
const char* Junction::type_name() const
{
    return self_traits::name;
}

unsigned int Junction::type_code() const
{
    return self_traits::code;
}

auto Junction::demands() const noexcept -> const Demands&
{
    return m_demands;
}

// === Read-only properties ===
bool Junction::has_demand() const
{
    return !m_demands.empty();
}

auto Junction::demand() const -> const FlowSeries&
{
    return m_demand;
}
auto Junction::demand_requested() const -> const FlowSeries&
{
    return demand();
}

// === Results ===
auto Junction::demand_delivered() const -> const FlowSeries&
{
    return consumption();
}

auto Junction::consumption() const -> const FlowSeries&
{
    return m_consumption;
}

auto Junction::demand_undelivered() const -> const FlowSeries&
{
    return m_undelivered_demand;
}

/*------- Capacity -------*/

/*------- Modifiers -------*/
void Junction::clear_results()
{
    inherited::clear_results();

    m_demand.clear();
    m_consumption.clear();
    m_undelivered_demand.clear();
}

void Junction::retrieve_EN_properties()
{
    this->_retrieve_EN_properties();

    inherited::retrieve_EN_properties();
}

void Junction::_retrieve_EN_properties()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();

    int n_demands= 0;
    int errorcode= EN_getnumdemands(ph, m_en_index, &n_demands);
    assert(errorcode < 100);

    for (int i= 1; i <= n_demands; ++i) {
        double base_demand= 0.0;
        errorcode= EN_getbasedemand(ph, m_en_index, i, &base_demand);
        assert(errorcode < 100);

        char _demand_category[EN_MAXID+1];
        errorcode= EN_getdemandname(ph, m_en_index, i, _demand_category);
        assert(errorcode < 100);
        std::string demand_category(_demand_category);

        int pattern_index= 0;
        errorcode= EN_getdemandpattern(ph, m_en_index, i, &pattern_index);
        assert(errorcode < 100);

        // EPANET uses index == 0 to signal no pattern, i.e., constant demand
        if (pattern_index == 0)
        {   
            aux::QuantitySeries<double> cdemand(m_wds.time_series(label::_CONSTANT_TS));
            cdemand.commit(0l, base_demand);

            m_demands.insert(std::make_pair(demand_category, cdemand));
        }
        else // It's a pattern demand
        {   
            char _pattern_id[EN_MAXID+1];
            errorcode= EN_getpatternid(ph, pattern_index, _pattern_id);
            assert(errorcode < 100);
            std::string pattern_id(_pattern_id);

            aux::QuantitySeries<double> pdemand(m_wds.time_series(label::_EN_PATTERN_TS));

            const auto& pattern = m_wds.pattern(pattern_id);

            // TODO: this is very much wrong because it doesn't consider the shift time step 
            // and that patterns may have a different length and I may need to wrap around.
            auto ilen= m_wds.time_series(label::_EN_PATTERN_TS).size();
            for (auto i= 0l; i < ilen; ++i)
            {
                auto _time= m_wds.time_series(label::_EN_PATTERN_TS).at(i);
                pdemand.commit(_time, base_demand * pattern.at(i % pattern.size()));
            }

            m_demands.insert(std::make_pair(demand_category, pdemand));
        }
    }   
}

void Junction::retrieve_EN_results()
{
    inherited::retrieve_EN_results();

    this->_retrieve_EN_results();
}

void Junction::_retrieve_EN_results()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();
    auto t = m_wds.current_result_time();

    double undeliv = 0.0;
    int errorcode = EN_getnodevalue(ph, m_en_index, EN_DEMANDDEFICIT, &undeliv);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the junction.",
        "Error originating from the EPANET API while retrieving value: EN_DEMANDDEFICIT",
        "Junction ID: ", m_name);
    undeliv = epanet::convert_flow_to_L_per_s(ph, undeliv);

    double emitter_flow = 0.0;
    errorcode = EN_getnodevalue(ph, m_en_index, EN_EMITTERFLOW, &emitter_flow);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the junction.",
        "Error originating from the EPANET API while retrieving value: EN_EMITTERFLOW",
        "Junction ID: ", m_name);
    emitter_flow = epanet::convert_flow_to_L_per_s(ph, emitter_flow);

    // After v25.02.00 we started using a new EPANET version (Commit at 2024/07/12).
    // This new version allows to retireve a couple more info from the API.
    // Mainly the leakage and other types of flows.
    double leakage_flow = 0.0;
    errorcode = EN_getnodevalue(ph, m_en_index, EN_LEAKAGEFLOW, &leakage_flow);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the junction.",
        "Error originating from the EPANET API while retrieving value: EN_LEAKAGEFLOW",
        "Junction ID: ", m_name);
    leakage_flow = epanet::convert_flow_to_L_per_s(ph, leakage_flow);
    
    // If a Junction with a demand is experiencing a negative pressure with a DDA,
    // the demand was not satisfied and it should go as a demand undelivered.
    // This is equivalent to check if the warning flag of EPANET is set to 6.
    double outflow = m_outflow.when_t(t);
    // Before v24.11.0, I was uncorrectly comparing head < 0 when it should be 
    // head < elevation to check that pressure is not negative. Simple oversight
    // with no implication on Anytown, but still an error.
    if (ph->hydraul.DemandModel == DDA && outflow > 0 &&  m_head.when_t(t) < m_elevation)
    {
        m_demand.commit(t, outflow);
        m_consumption.commit(t, 0);
        m_undelivered_demand.commit(t, outflow);
    }
    else
    {
        m_consumption.commit(t, outflow - emitter_flow - leakage_flow);
        m_undelivered_demand.commit(t, undeliv);
        m_demand.commit(t, m_consumption.when_t(t) + m_undelivered_demand.when_t(t));
    }
}

} // namespace bevarmejo::wds
