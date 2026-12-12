#include <cassert>
#include <string>

#include "epanet2_2.h"
#include "types.h"

#include "beme/wds/utility/epanet/en_help.hpp"

#include "beme/utility/exceptions.hpp"

#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/link.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/links/dimensioned_link.hpp"

namespace bevarmejo::wds
{

/*------- Member functions -------*/
// (constructor)
DimensionedLink::DimensionedLink(const WaterDistributionSystem& wds, const EN_Name_t& name) : 
    inherited(wds, name),
    m_diameter(wds.time_series(label::_CONSTANT_TS)),
    m_roughness(wds.time_series(label::_CONSTANT_TS)),
    m_minor_loss(wds.time_series(label::_CONSTANT_TS)),
    m_bulk_coeff(wds.time_series(label::_CONSTANT_TS)),
    m_wall_coeff(wds.time_series(label::_CONSTANT_TS)),
    m_velocity(wds.time_series(label::_RESULTS_TS))
{ }

/*------- Operators -------*/

/*------- Element access -------*/

/*------- Capacity -------*/

/*------- Modifiers -------*/
void DimensionedLink::clear_results()
{
    inherited::clear_results();

    m_velocity.clear();
}

void DimensionedLink::retrieve_EN_properties()
{
    this->_retrieve_EN_properties();

    inherited::retrieve_EN_properties();
}

void DimensionedLink::_retrieve_EN_properties()
{   
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();

    double val = 0;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_DIAMETER, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_DIAMETER",
        "Link ID: ", m_name);

    if (ph->parser.Unitsflag == US)
        val = val/12*MperFT*1000; // from inches to ft, then to m, finally to mm
    m_diameter = val;

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_ROUGHNESS, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_ROUGHNESS",
        "Link ID: ", m_name);
        
    // for now only HW coeff is supported
    m_roughness = val;

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_MINORLOSS, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_MINORLOSS",
        "Link ID: ", m_name);
    
    // DIMLESS
    m_minor_loss = val;

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_KBULK, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_KBULK",
        "Link ID: ", m_name);
    
    // for now I don't care about this
    m_bulk_coeff = val;

    errorcode = EN_getlinkvalue(ph, m_en_index, EN_KWALL, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_KWALL",
        "Link ID: ", m_name);
    
    // for now I don't care about this
    m_wall_coeff= val;
}

void DimensionedLink::retrieve_EN_results()
{
    inherited::retrieve_EN_results();

    this->_retrieve_EN_results();
}

void DimensionedLink::_retrieve_EN_results()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();
    auto t = m_wds.current_result_time();

    double val = 0;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_VELOCITY, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the link.",
        "Error originating from the EPANET API while retrieving value: EN_VELOCITY",
        "Link ID: ", m_name);
        
    // Before saving I need to conver it to m/s
    if (ph->parser.Unitsflag == US)
        val = val*MperFT; // from ft/s to m/s

    m_velocity.commit(t, val);
}

} // namespace bevarmejo::wds
