#ifndef BEMELIB_WDS_ELEMENTS_CURVE_HPP
#define BEMELIB_WDS_ELEMENTS_CURVE_HPP

#include <cassert>
#include <map>
#include <string>
#include <utility>

#include "epanet2_2.h"

#include "beme/wds/element.hpp"

namespace bevarmejo::wds
{

class Curve;
template <>
struct TypeTraits<Curve>
{
    static constexpr const char* name = "Curve";
    static constexpr unsigned int code = 21;
    static constexpr bool is_EN_complete = false;
};

class Curve : public Element
{
    // WDS Curve
    /*******************************************************************************
     * The wds::Curve class represents a curve describing some property of the 
     * elements in the network (e.g. pump efficiency, valve headloss, etc.).
     * Curve is a common class to gather all the different types of curves that
     * can be used in the network.
    ******************************************************************************/

/*------- Member types -------*/
public:
    using self_type = Curve;
    using self_traits = TypeTraits<self_type>;
    using inherited = Element;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:

/*------- Member functions -------*/
// (constructor)
public:
    Curve() = delete;
    Curve(const WaterDistributionSystem& wds, const EN_Name_t& name); // Constructor
    
// (destructor)
public:
    virtual ~Curve() = default;

// clone()
public:

/*------- Operators -------*/
// operator=
public:

/*------- Element access -------*/
public:
    EN_Project pass_ph() const noexcept; // Pass the EPANET project handle outside the class to break the dependency cycle.

/*------- Capacity -------*/
public:

/*------- Modifiers -------*/
public:
    void retrieve_EN_index() override final;

}; // class Curve

template <typename X, typename Y, typename CT>
class SpecificCurve : public Curve
{
    // WDS SpecificCurve
    /*******************************************************************************
     * The wds::SpecificCurve class represents a curve describing some property of 
     * the elements in the network (e.g. pump efficiency, valve headloss, etc.).
    ******************************************************************************/

/*------- Member types -------*/
public:
    using self_type = SpecificCurve<X, Y, CT>;
    using self_traits = TypeTraits<self_type>;
    using inherited = Curve;
    using Container = std::map<X, Y>;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:
    Container m_curve; // The curve data

/*------- Member functions -------*/
// (constructor)
public:
    SpecificCurve() = delete;
    SpecificCurve(const WaterDistributionSystem& wds, const EN_Name_t& name) : 
        inherited(wds, name),
        m_curve()
    {
        static_assert(self_traits::is_EN_complete, "You are attempting to create an invalid curve.");
    }
    template <typename... Args>
    SpecificCurve(const WaterDistributionSystem& wds, const EN_Name_t& name, Args&&... args) :
        inherited(wds, name),
        m_curve(std::forward<Args>(args)...)
    {
        static_assert(self_traits::is_EN_complete, "You are attempting to create an invalid curve.");
    }

// (destructor)
public:
    virtual ~SpecificCurve() = default;

// clone()
public:

// (EPANET constructor)
    static auto make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<SpecificCurve<X, Y, CT>>
    {
        auto p_curve = std::make_unique<SpecificCurve<X, Y, CT>>(wds, name);
        p_curve->retrieve_EN_index();
        p_curve->retrieve_EN_properties();

        return std::move(p_curve);
    }

/*------- Operators -------*/
// operator=
public:

/*------- Element access -------*/
public:
    const char* type_name() const override final
    {
        return self_traits::name;
    }
    unsigned int type_code() const override final
    {
        return self_traits::code;
    }

    Container& curve() {return m_curve;}
    const Container& curve() const {return m_curve;}

    Y& at(const X& x) {return m_curve.at(x);}
    const Y& at(const X& x) const {return m_curve.at(x);}
    Y& operator[](const X& x) {return m_curve[x];}
    // Y& operator[](X&& x) {return m_curve[std::move(x)];} TODO: look into this

/*--- Iterators ---*/
public:
    typename Container::iterator begin() noexcept {return m_curve.begin();}
    typename Container::const_iterator begin() const noexcept {return m_curve.begin();}
    typename Container::const_iterator cbegin() const noexcept {return m_curve.cbegin();}
    typename Container::iterator end() noexcept {return m_curve.end();}
    typename Container::const_iterator end() const noexcept {return m_curve.end();}
    typename Container::const_iterator cend() const noexcept {return m_curve.cend();}
    typename Container::reverse_iterator rbegin() noexcept {return m_curve.rbegin();}
    typename Container::const_reverse_iterator rbegin() const noexcept {return m_curve.rbegin();}
    typename Container::const_reverse_iterator crbegin() const noexcept {return m_curve.crbegin();}
    typename Container::reverse_iterator rend() noexcept {return m_curve.rend();}
    typename Container::const_reverse_iterator rend() const noexcept {return m_curve.rend();}
    typename Container::const_reverse_iterator crend() const noexcept {return m_curve.crend();}

/*------- Capacity -------*/
    bool empty() const noexcept {return m_curve.empty();}
    typename Container::size_type size() const noexcept {return m_curve.size();}
    typename Container::size_type max_size() const noexcept {return m_curve.max_size();}

/*------- Modifiers -------*/
    void clear() noexcept {m_curve.clear();}
    std::pair<typename Container::iterator, bool> insert(const typename Container::value_type& val) {return m_curve.insert(val);}

    void retrieve_EN_properties() override final
    {
        assert(m_en_index > 0 && "The index is not set.");
        auto ph = inherited::pass_ph();
        assert(ph != nullptr && "The EPANET project handle is not set.");

        int n_points;
        int errorcode = EN_getcurvelen(ph, m_en_index, &n_points);
        assert(errorcode <= 100);

        for (auto i = 1; i <= n_points; ++i)
        {
            double x, y;
            errorcode = EN_getcurvevalue(ph, m_en_index, i, &x, &y);
            assert(errorcode <= 100);

            m_curve.emplace(x, y);
        }
    }

/*------- Lookup -------*/
    typename Container::size_type count(const X& x) const {return m_curve.count(x);}
    typename Container::iterator find(const X& x) {return m_curve.find(x);}
    typename Container::const_iterator find(const X& x) const {return m_curve.find(x);}
    bool contains(const X& x) const {return m_curve.find(x) != m_curve.end();}

}; // class SpecificCurve

} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_CURVE_HPP