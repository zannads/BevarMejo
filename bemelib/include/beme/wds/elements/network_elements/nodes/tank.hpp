#ifndef BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_NODES_TANK_HPP
#define BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_NODES_TANK_HPP

#include <memory>
#include <string>

#include "beme/constants.hpp"

#include "beme/wds/utility/quantity_series.hpp"
#include "beme/wds/elements/curves.hpp"

#include "beme/wds/elements/network_elements/nodes/source.hpp"

namespace bevarmejo::wds
{

class Tank;
template <>
struct TypeTraits<Tank>
{
    static constexpr const char* name = "Tank";
    static constexpr unsigned int code = 22111;
    static constexpr bool is_EN_complete = true;
};

class Tank final : public Source
{
    /// WDS Tank
    /*******************************************************************************
     * The wds::junction class represents a Tank in the network. It is a dynamic element.
     ******************************************************************************/

/*------- Member types -------*/
public:
    using self_type = Tank;
    using self_traits = TypeTraits<self_type>;
    using inherited = Source;
    using LevelSeries = aux::QuantitySeries<double>;
    using VolumeSeries = aux::QuantitySeries<double>;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:
    // === Properties ===
    //MIXMODEL
    aux::QuantitySeries<double> m_diameter; // Constant
    std::shared_ptr<const VolumeCurve> m_volume_curve;
    aux::QuantitySeries<double> m_min_volume; // Constant
    aux::QuantitySeries<double> m_min_level; // Constant
    aux::QuantitySeries<double> m_max_level; // Constant
    //MIXFRACTION
    //TANK_KBULK
    aux::QuantitySeries<int> m_can_overflow; // Constant
    aux::QuantitySeries<double> m_initial_level; // Constant
    /*---  Read-only Props ---*/ //Will become a method one day
    aux::QuantitySeries<double> m_initial_volume; // Constant
    aux::QuantitySeries<double> m_max_volume; // Constant
    //MIXZONEVOL

    // === Results ===
    LevelSeries m_level;
    VolumeSeries m_volume;

/*------- Member functions -------*/
// (constructor)
public:
    Tank() = delete;
    Tank(const WaterDistributionSystem& wds, const EN_Name_t& name); // Constructor

// (destructor)
public:
    virtual ~Tank() = default;

// clone()
public:

// (EPANET constructor)
public:
    static auto make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<Tank>;

/*------- Operators -------*/
// operator=
public:

/*------- Element access -------*/
public:
    // === Read/Write properties ===
    const char* type_name() const override;

    unsigned int type_code() const override;

    aux::QuantitySeries<double>& diameter() { return m_diameter; }
    const aux::QuantitySeries<double>& diameter() const { return m_diameter; }
    void diameter(const double a_diameter) { m_diameter.value(a_diameter); }

    std::shared_ptr<const VolumeCurve> volume_curve() { return m_volume_curve; }
    std::shared_ptr<const VolumeCurve> volume_curve() const { return m_volume_curve; }
    void volume_curve(std::shared_ptr<const VolumeCurve> a_volume_curve) { m_volume_curve = std::move(a_volume_curve); }

    aux::QuantitySeries<double>& min_volume() { return m_min_volume; }
    const aux::QuantitySeries<double>& min_volume() const { return m_min_volume; }
    void min_volume(const double a_min_volume) { m_min_volume.value(a_min_volume); }

    aux::QuantitySeries<double>& min_level() { return m_min_level; }
    const aux::QuantitySeries<double>& min_level() const { return m_min_level; }
    void min_level(const double a_min_level) { m_min_level.value(a_min_level); }

    aux::QuantitySeries<double>& max_level() { return m_max_level; }
    const aux::QuantitySeries<double>& max_level() const { return m_max_level; }
    void max_level(const double a_max_level) { m_max_level.value(a_max_level); }

    aux::QuantitySeries<int>& can_overflow() { return m_can_overflow; }
    const aux::QuantitySeries<int>& can_overflow() const { return m_can_overflow; }
    void can_overflow(const int a_can_overflow) { m_can_overflow.value(a_can_overflow); }

    aux::QuantitySeries<double>& initial_level() { return m_initial_level; }
    const aux::QuantitySeries<double>& initial_level() const { return m_initial_level; }
    void initial_level(const double a_initial_level) { m_initial_level.value(a_initial_level); }

    // === Read-Only Properties === //Will become a method one day
    const aux::QuantitySeries<double>& initial_volume() const { return m_initial_volume; }
    aux::QuantitySeries<double> volume(double a_level) const;
    aux::QuantitySeries<double> max_volume() const
    {
        return volume(m_max_level.value());
    }

    // === Results ===
    const aux::QuantitySeries<double>& level() const { return m_level; }
    const aux::QuantitySeries<double>& volume() const { return m_volume; }

/*------- Capacity -------*/
public:

/*------- Modifiers -------*/
public:
    void clear_results() override;

    void retrieve_EN_properties() override;
    void retrieve_EN_results() override;
private:
    void _retrieve_EN_properties();
    void _retrieve_EN_results();

}; // class Tank

} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_NODES_TANK_HPP