#include <string>

#include "epanet2_2.h"
#include "types.h"

#include "beme/utility/exceptions.hpp"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/node.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/nodes/source.hpp"

namespace bevarmejo::wds
{

/*------- Member functions -------*/
// (constructor)
Source::Source(const WaterDistributionSystem& wds, const EN_Name_t& name) :
    inherited(wds, name),
    m_inflow(wds.time_series(label::_RESULTS_TS)),
    m_source_elevation(wds.time_series(label::_RESULTS_TS))
{ }

/*------- Element access -------*/
// === Read/Write properties ===

// === Read-only properties ===
bool Source::has_demand() const
{
    return false;
}

// === Results ===
auto Source::inflow() const -> const FlowSeries&
{
    return m_inflow;
}

/*------- Capacity -------*/

/*------- Modifiers -------*/

void Source::clear_results()
{
    inherited::clear_results();

    m_inflow.clear();
    m_source_elevation.clear();
}

void Source::retrieve_EN_results()
{
    inherited::retrieve_EN_results();

    this->_retrieve_EN_results();
}

void Source::_retrieve_EN_results()
{
    assert( m_en_index > 0 );
    assert( m_wds.ph() != nullptr );

    auto ph = m_wds.ph();
    auto t = m_wds.current_result_time();

    double val = 0.0;
    int errorcode = EN_getnodevalue(ph, m_en_index, EN_DEMAND, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the source.",
        "Error originating from the EPANET API while retrieving value: EN_DEMAND",
        "Source ID: ", m_name);
    
    if (ph->parser.Flowflag != LPS)
        val = epanet::convert_flow_to_L_per_s(ph, val);
    m_inflow.commit(t, val);

    errorcode = EN_getnodevalue(ph, m_en_index, EN_HEAD, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the source.",
        "Error originating from the EPANET API while retrieving value: EN_HEAD",
        "Source ID: ", m_name);

    if (ph->parser.Unitsflag == US)
        val *= MperFT;
    m_source_elevation.commit(t, val);
}


} // namespace bevarmejo::wds
