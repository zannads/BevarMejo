#ifndef BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_NODE_HPP
#define BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_NODE_HPP

#include <memory>
#include <string>
#include <unordered_set>

#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/elements/network_element.hpp"


namespace bevarmejo::wds
{

class Node;
template <>
struct TypeTraits<Node>
{
    static constexpr const char* name = "Node";
    static constexpr unsigned int code = 111;
    static constexpr bool is_EN_complete = false;
};
    
// Forward definition of the Link class because Nodes have Links installed in them.
class Link;

class Node : public NetworkElement
{
// Node object
/************************************************************************
 * The bevarmejo::wds::Node class is the ancestor of all the nodes
 * of the WDS. It should be a pure virtual class, so it cannot be instantiated.
 */
    
/*------- Member types -------*/
public:
    using self_type = Node;
    using self_traits = TypeTraits<self_type>;
    using inherited = NetworkElement;
    using Link_ptr = const Link*;
    using ConnectedLinks = std::unordered_set<Link_ptr>;
    using HeadSeries = aux::QuantitySeries<double>;
    using FlowSeries = aux::QuantitySeries<double>;
    using PressureSeries = aux::QuantitySeries<double>;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:
    // === Properties ===
    double m__x_coord;
    double m__y_coord;
    double m__elevation; // or z coordinate

    ConnectedLinks m__links;

    // === Results ===
    HeadSeries m__head;
    FlowSeries m__outflow; // Flow through the node (positive when outflow)
    // Results with cached values (they are computed only the first time they are requested)
    PressureSeries m__pressure; // Cached valued for the pressure at the node
    
/*------- Member functions -------*/
// (constructor)
public:
    Node() = delete;
    Node(const WaterDistributionSystem& wds, const EN_Name_t& name); // Constructor

// (destructor)
public:
    virtual ~Node() = default;

// clone()
public:

/*------- Operators -------*/
// operator=
public:

/*------- Element access -------*/
public:
    // === Read/Write properties ===
    double& x_coord();
    double x_coord() const;

    double& y_coord();
    double y_coord() const;

    double& elevation();
    double elevation() const;
    double& z_coord();
    double z_coord() const;

    const ConnectedLinks& connected_links() const;

    // === Read-only properties ===
    virtual bool has_demand() const = 0;

    // === Results ===
    const HeadSeries& head() const;
    const PressureSeries& pressure() const;

/*------- Capacity -------*/
public:

/*------- Modifiers -------*/
public:
    virtual void clear_results() override;

    void retrieve_EN_index() override final;
    virtual void retrieve_EN_properties() override;
    virtual void retrieve_EN_results() override;
private:
    void __retrieve_EN_properties();
    void __retrieve_EN_results();

public:
    void x_coord(double x);

    void y_coord(double y);

    void elevation(double z);

    void z_coord(double z);

    void connect_link(Link_ptr a_link);

    void disconnect_link(Link_ptr a_link);

}; // class Node

} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_NODE_HPP