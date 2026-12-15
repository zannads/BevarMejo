#include <cassert>
#include <memory>
#include <string>

#include "epanet2_2.h"
#include "types.h"

#include "beme/wds/utility/epanet/en_help.hpp"

#include "beme/utility/exceptions.hpp"

#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/link.hpp"
#include "beme/wds/elements/network_elements/links/dimensioned_link.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/links/pipe.hpp"

namespace bevarmejo::wds
{

/*------- Member functions -------*/
// (constructor)

Pipe::Pipe(const WaterDistributionSystem& wds, const EN_Name_t& name) : 
    inherited(wds, name),
    m_length(wds.time_series(label::_CONSTANT_TS))
{ }

Pipe::Pipe(const WaterDistributionSystem& wds, const EN_Name_t& name, const Pipe& other) :
    inherited(wds, name), // This should be inherited(wds, name, other) // TODO: It should call the copy properties constructor.
    m_length(wds.time_series(label::_CONSTANT_TS), other.m_length)
{ }

// (EPANET constructor)
auto Pipe::make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<Pipe>
{
    auto p_pipe = std::make_unique<Pipe>(wds, name);
    p_pipe->retrieve_EN_index();
    p_pipe->retrieve_EN_properties();

    return std::move(p_pipe);
}

/*------- Operators -------*/

/*------- Element access -------*/
const char* Pipe::type_name() const
{
    return self_traits::name;
}

unsigned int Pipe::type_code() const
{
    return self_traits::code;
}

/*------- Capacity -------*/

/*------- Modifiers -------*/
void Pipe::retrieve_EN_properties()
{
    this->_retrieve_EN_properties();

    inherited::retrieve_EN_properties();
}

void Pipe::_retrieve_EN_properties()
{   
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();

    double val = 0.0;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_LENGTH, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the pipe.",
        "Error originating from the EPANET API while retrieving value: EN_LENGTH",
        "Pipe ID: ", m_name);

    if(ph->parser.Unitsflag == US)
        val *= MperFT; // from ft to m
    m_length = val;
}

} // namespace bevarmejo::wds