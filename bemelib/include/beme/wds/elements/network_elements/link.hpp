#ifndef BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_LINK_HPP
#define BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_LINK_HPP

#include <string>

#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/elements/network_element.hpp"

#include "types.h"

namespace bevarmejo::wds
{

class Link;
template <>
struct TypeTraits<Link>
{
    static constexpr const char* name = "Link";
    static constexpr unsigned int code = 211;
    static constexpr bool is_EN_complete = false;
};

// Forward definition of the Node class because Links are installed between Nodes.
class Node;

class Link : public NetworkElement
{
// WDS Link
/*******************************************************************************
 * The wds::Link class represents a link in the network.
 ******************************************************************************/

/*------- Member types -------*/
public:
    using self_type = Link;
    using self_traits = TypeTraits<self_type>;
    using inherited = NetworkElement;
    using Node_ptr = const Node*;
    enum class Status : int {
        Closed = 0, // in EPANET: "StatusType::CLOSED = 2", but the interface requires 0 or 1
        Open = 1 // in EPANET: "StatusType::OPEN = 3", ...
    };
    using StatusSeries = aux::QuantitySeries<Status>;
    using FlowSeries = aux::QuantitySeries<double>;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:
    // === Properties ===
    Node_ptr m_from_node;
    Node_ptr m_to_node;
    StatusSeries m_initial_status; // Constant

    // === Results ===
    FlowSeries m_flow;

/*------- Member functions -------*/
// (constructor)
public:
    Link() = delete;
    Link(const WaterDistributionSystem& wds, const EN_Name_t& name); // Constructor
    
// (destructor)
public:
    virtual ~Link() = default;

// clone()
public:

/*------- Operators -------*/
// operator=
public:

/*------- Element access -------*/
public:
    // === Read/Write properties ===
    Node_ptr from_node() const;

    Node_ptr to_node() const;

    StatusSeries& initial_status() noexcept;
    const StatusSeries& initial_status() const noexcept;

    // === Results ===
    const FlowSeries& flow() const noexcept;

/*------- Capacity -------*/
public:

/*------- Modifiers -------*/
public:
    virtual void clear_results() override;

    void retrieve_EN_index() override final;
    virtual void retrieve_EN_properties() override;
    virtual void retrieve_EN_results() override;
private:
    void _retrieve_EN_properties();
    void _retrieve_EN_results();
public:
    void from_node(Node_ptr a_node);

    void to_node(Node_ptr a_node);

    void initial_status(Status a_status);

}; // class Link

} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_LINK_HPP