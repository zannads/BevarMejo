#ifndef BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_LINKS_PUMP_HPP
#define BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_LINKS_PUMP_HPP

#include <memory>
#include <string>

#include "beme/wds/elements/curve.hpp"
#include "beme/wds/elements/curves.hpp"
#include "beme/wds/elements/pattern.hpp"
#include "beme/wds/utility/quantity_series.hpp"

#include "beme/wds/elements/network_elements/link.hpp"

namespace bevarmejo::wds
{

class Pump;
template <>
struct TypeTraits<Pump>
{
    static constexpr const char* name = "Pump";
    static constexpr unsigned int code = 2211;
    static constexpr bool is_EN_complete = true;
};

class Pump final : public Link
{
/// WDS Pump
/*******************************************************************************
 * The wds::Pump class represents a pump in the network.
 ******************************************************************************/

/*------- Member types -------*/
public:
    using self_type = Pump;
    using self_traits = TypeTraits<self_type>;
    using inherited = Link;
    using PowerSeries = aux::QuantitySeries<double>;
    using StatusSeries = aux::QuantitySeries<int>;
    using EfficiencySeries = aux::QuantitySeries<double>;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:
    // === Properties ===
    aux::QuantitySeries<int> m_init_setting; // Constant
    aux::QuantitySeries<double> m_power_rating; // Constant
    aux::QuantitySeries<double> m_energy_cost; // Constant because it uses the pattern together

    std::shared_ptr<const Pattern> m_speed_pattern;
    std::shared_ptr<const Pattern> m_energy_cost_pattern;
    std::shared_ptr<const PumpCurve> m_pump_curve;
    std::shared_ptr<const EfficiencyCurve> m_efficiency_curve;
    
    // === Results ===
    aux::QuantitySeries<double> m_instant_energy; // Electrical power consumed at each time step
    StatusSeries m_state;
    EfficiencySeries m_efficiency;

/*------- Member functions -------*/
// (constructor)
public:
    Pump() = delete;
    Pump(const WaterDistributionSystem& wds, const EN_Name_t& name); // Constructor

// (destructor)
public:
    virtual ~Pump() = default;

// clone()
public:

// (EPANET constructor)
public:
    static auto make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<Pump>;

/*------- Element access -------*/
public:
    // === Read/Write properties ===
    const char* type_name() const override;

    unsigned int type_code() const override;

    aux::QuantitySeries<int>& init_setting() { return m_init_setting; }
    const aux::QuantitySeries<int>& init_setting() const { return m_init_setting; }
    void init_setting(const int a_init_setting) { m_init_setting.value(a_init_setting); }

    aux::QuantitySeries<double>& power_rating() { return m_power_rating; }
    const aux::QuantitySeries<double>& power_rating() const { return m_power_rating; }
    void power_rating(const double a_power_rating) { m_power_rating.value(a_power_rating); }

    aux::QuantitySeries<double>& energy_cost() { return m_energy_cost; }
    const aux::QuantitySeries<double>& energy_cost() const { return m_energy_cost; }
    void energy_cost(const double a_energy_cost) { m_energy_cost.value(a_energy_cost); }

    std::shared_ptr<const Pattern> speed_pattern() const { return m_speed_pattern; }
    void speed_pattern(std::shared_ptr<const Pattern> a_speed_pattern) { m_speed_pattern = std::move(a_speed_pattern); }

    std::shared_ptr<const Pattern> energy_cost_pattern() const { return m_energy_cost_pattern; }
    void energy_cost_pattern(std::shared_ptr<const Pattern> a_energy_cost_pattern) { m_energy_cost_pattern = std::move(a_energy_cost_pattern); }

    std::shared_ptr<const PumpCurve> pump_curve() const { return m_pump_curve; }
    void pump_curve(std::shared_ptr<const PumpCurve> a_pump_curve) { m_pump_curve = std::move(a_pump_curve); }
    
    std::shared_ptr<const EfficiencyCurve> efficiency_curve() const { return m_efficiency_curve; }
    void efficiency_curve(std::shared_ptr<const EfficiencyCurve> a_efficiency_curve) { m_efficiency_curve = std::move(a_efficiency_curve); }

    // === Results ===
    const aux::QuantitySeries<double>& instant_energy() const { return m_instant_energy; }
    const aux::QuantitySeries<int>& state() const { return m_state; }
    const aux::QuantitySeries<double>& efficiency() const { return m_efficiency; }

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

}; // class Pump

} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_NETWORK_ELEMENTS_LINKS_PUMP_HPP