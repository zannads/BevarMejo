#include <cassert>
#include <string>

#include "epanet2_2.h"
#include "types.h"

#include "beme/wds/utility/epanet/en_help.hpp"

#include "beme/utility/exceptions.hpp"

#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/element.hpp"
#include "beme/wds/elements/network_element.hpp"
#include "beme/wds/elements/network_elements/node.hpp"

#include "beme/wds/water_distribution_system.hpp"

#include "beme/wds/elements/network_elements/link.hpp"

namespace bevarmejo::wds {

/*------- Member functions -------*/
// (constructor)
Link::Link(const WaterDistributionSystem& wds, const EN_Name_t& name) : 
    inherited(wds, name),
    m_from_node(nullptr),
    m_to_node(nullptr),
    m_initial_status(wds.time_series(label::_CONSTANT_TS)),
    m_flow(wds.time_series(label::_RESULTS_TS)) { }

/*------- Operators -------*/

/*------- Element access -------*/
auto Link::from_node() const -> Node_ptr { return m_from_node; }

auto Link::to_node() const -> Node_ptr { return m_to_node; }

auto Link::initial_status() noexcept -> Link::StatusSeries& {
    return m_initial_status;
}

auto Link::initial_status() const noexcept -> const Link::StatusSeries& { 
    return m_initial_status;
}

auto Link::flow() const noexcept -> const FlowSeries& { return m_flow; }


/*------- Capacity -------*/

/*------- Modifiers -------*/
void Link::clear_results() {
    inherited::clear_results();

    m_flow.clear();
}

void Link::retrieve_EN_index() {
    assert(m_wds.ph() != nullptr);

    int en_index = 0;
    int errorcode = EN_getlinkindex(m_wds.ph(), m_name.c_str(), &en_index);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the index of the link.",
        "Error originating from the EPANET API.",
        "Link ID: ", m_name);

    m_en_index = en_index;
}

void Link::retrieve_EN_properties() {
    this->_retrieve_EN_properties();

    inherited::retrieve_EN_properties();
}

void Link::_retrieve_EN_properties() {
    assert(m_en_index != 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();

    // get the initial status
    double val = 0;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_INITSTATUS, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_INITSTATUS",
        "Link ID: ", m_name);

    m_initial_status = Status(val);

    // Assign Nodes
    int node_from_idx= 0;
    int node_to_idx= 0;
    errorcode = EN_getlinknodes(ph, this->m_en_index, &node_from_idx, &node_to_idx);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the properties of the link.",
        "Error originating from the EPANET API while retrieving value: EN_INITSTATUS",
        "Link ID: ", m_name);

    // Install the link between the nodes
    m_from_node = m_wds.get_node(epanet::get_node_id(ph, node_from_idx)).get();
    m_to_node = m_wds.get_node(epanet::get_node_id(ph, node_to_idx)).get();
}

void Link::retrieve_EN_results() {
    inherited::retrieve_EN_results();

    this->_retrieve_EN_results();
}

void Link::_retrieve_EN_results() {
    assert(m_en_index != 0);
    assert(m_wds.ph() != nullptr);

    auto ph = m_wds.ph();
    auto t = m_wds.current_result_time();

    double val = 0;
    int errorcode = EN_getlinkvalue(ph, m_en_index, EN_FLOW, &val);
    beme_throw_if_EN_error(errorcode,
        "Impossible to retrieve the results of the link.",
        "Error originating from the EPANET API while retrieving value: EN_FLOW",
        "Link ID: ", m_name);
    
    if (ph->parser.Flowflag != LPS)
        val = epanet::convert_flow_to_L_per_s(ph, val);

    m_flow.commit(t, val);
}

void Link::from_node(Node_ptr a_node) {
    m_from_node = a_node;
}

void Link::to_node(Node_ptr a_node) {
    m_to_node = a_node;
}

void Link::initial_status(Status a_status) {
    assert(m_en_index != 0);
    assert(m_wds.ph() != nullptr);

    int errorcode = EN_setlinkvalue(m_wds.ph(), m_en_index, EN_INITSTATUS,
        (double)a_status);
    beme_throw_if_EN_error(errorcode,
        "Cannot set the Link's Initial Status",
        "Error originating from the EPANET API while setting the property",
        "Link ID: ", m_name);
    m_initial_status = a_status;
}

} // namespace bevarmejo::wds
