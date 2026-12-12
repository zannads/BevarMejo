//
// node.cpp
//
// Created by Dennis Zanutto on 20/10/23.
#include <cassert>
#include <string>

#include "epanet2_2.h"
#include "types.h"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/link.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/node.hpp"

namespace bevarmejo::wds
{

/*------- Member functions -------*/
// (constructor)
Node::Node(const WaterDistributionSystem& wds, const EN_Name_t& name) :
    inherited(wds, name),
    m_x_coord(0.0),
    m_y_coord(0.0),
    m_elevation(0.0),
    m_links(),
    m_head(wds.time_series(label::_RESULTS_TS)),
    m_outflow(wds.time_series(label::_RESULTS_TS)),
    m_pressure(wds.time_series(label::_RESULTS_TS))
{ }

/*------- Operators -------*/

/*------- Element access -------*/
// === Read/Write properties ===
double& Node::x_coord()
{
    return m_x_coord;
}
double Node::x_coord() const
{
    return m_x_coord;
}

double& Node::y_coord()
{
    return m_y_coord;
}
double Node::y_coord() const
{
    return m_y_coord;
}

double& Node::elevation()
{
    return m_elevation;
}
double Node::elevation() const
{
    return m_elevation;
}

double& Node::z_coord()
{
    return m_elevation;
}
double Node::z_coord() const
{
    return m_elevation;
}

// === Read-only properties ===
auto Node::connected_links() const -> const ConnectedLinks&
{
    return m_links;
}

// === Results ===
auto Node::head() const -> const HeadSeries&
{
    return m_head;
}

auto Node::pressure() const -> const PressureSeries&
{
    return m_pressure;
}

/*------- Capacity -------*/

/*------- Modifiers -------*/
void Node::clear_results()
{
    inherited::clear_results();

    m_head.clear();
    m_outflow.clear();
    m_pressure.clear();
}

void Node::retrieve_EN_index()
{
    assert(m_wds.ph() != nullptr);

    m_en_index = 0;
    int index = 0;
    int errorcode = EN_getnodeindex(m_wds.ph(), m_name.c_str(), &index);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the index of the node.",
        "Error originating from the EPANET API.",
        "Node ID: ", m_name);

    m_en_index = index;
}

void Node::retrieve_EN_properties()
{
    this->_retrieve_EN_properties();

    inherited::retrieve_EN_properties();
}

void Node::_retrieve_EN_properties()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);
    
    auto ph = m_wds.ph();
    
    double x=0,
           y=0;
    int errorcode = EN_getcoord(ph, m_en_index, &x, &y);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the node.",
        "Error while retrieving coordinates.",
        "Node ID: ", m_name);

    if (ph->parser.Unitsflag == US) {
        x *= MperFT;
        y *= MperFT;
    }
    m_x_coord = x;
    m_y_coord = y;

    double z = 0.0;
    errorcode = EN_getnodevalue(ph, m_en_index, EN_ELEVATION, &z);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the node.",
        "Error originating from the EPANET API while retrieving value: EN_ELEVATION",
        "Node ID: ", m_name);
    
    if (ph->parser.Unitsflag == US)
        z *= MperFT;
    m_elevation = z;
}

void Node::retrieve_EN_results()
{
    inherited::retrieve_EN_results();

    this->_retrieve_EN_results();
}

void Node::_retrieve_EN_results()
{
    assert(m_en_index > 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();
    auto t = m_wds.current_result_time();

    double val = 0;
    int errorcode = EN_getnodevalue(ph, m_en_index, EN_HEAD, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the node.",
        "Error originating from the EPANET API while retrieving value: EN_HEAD",
        "Node ID: ", m_name);
        
    if (ph->parser.Unitsflag == US)
        val *= MperFT;
    m_head.commit(t, val);

    // get_nodevalue(EN_DEMAND) returns the water flowing through the node in or out of the network.
    // Positive values indicate flow out of the node, negative values indicate flow into the node.
    // The EN_DEMAND key is used to retrieve the total actual flow through the node.
    // If it is a source (tank or reservoir) that is it, if it is a junction, it includes, 
    // the demand, the emitter flow and the leakage flow (from v240712).
    errorcode = EN_getnodevalue(ph, m_en_index, EN_DEMAND, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the node.",
        "Error originating from the EPANET API while retrieving value: EN_DEMAND",
        "Node ID: ", m_name);

    m_outflow.commit(t, epanet::convert_flow_to_L_per_s(ph, val));

    errorcode = EN_getnodevalue(ph, m_en_index, EN_PRESSURE, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the node.",
        "Error originating from the EPANET API while retrieving value: EN_PRESSURE",
        "Node ID: ", m_name);

    if (ph->parser.Unitsflag == US)
        val *= MperFT/PSIperFT;
    m_pressure.commit(t, val);
}

void Node::x_coord(double a_x_coord)
{
    m_x_coord = a_x_coord;
}

void Node::y_coord(double a_y_coord)
{
    m_y_coord = a_y_coord;
}

void Node::elevation(double a_elevation)
{
    m_elevation = a_elevation;
}

void Node::z_coord(double a_z_coord)
{
    m_elevation = a_z_coord;
}

void Node::connect_link(Link_ptr a_link)
{
    if (a_link != nullptr)
        m_links.insert(a_link);
}

void Node::disconnect_link(Link_ptr a_link)
{
    if (a_link != nullptr)
        m_links.erase(a_link);
}

} // namespace bevarmejo::wds
