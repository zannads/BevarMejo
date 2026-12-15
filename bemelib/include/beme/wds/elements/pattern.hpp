#ifndef BEMELIB_WDS_ELEMENTS_PATTERN_HPP
#define BEMELIB_WDS_ELEMENTS_PATTERN_HPP

#include <cstddef>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include "epanet2_2.h"

#include "beme/wds/element.hpp"

namespace bevarmejo::wds
{

class Pattern;
template <>
struct TypeTraits<Pattern>
{
    static constexpr const char* name = "Pattern";
    static constexpr unsigned int code = 31;
    static constexpr bool is_EN_complete = false;
};

class Pattern final : public Element
{
/// WDS Pattern
/*******************************************************************************
 * The wds::Pattern class is a series of multipliers that are used to modify
 * the base value of a time series. It exist to be EPANET compatible.
 ******************************************************************************/

/*------- Member types -------*/
public:
    using self_type = Pattern;
    using self_traits = TypeTraits<self_type>;
    using inherited = Element;
    using container = std::vector<double>;
    using value_type = double;
    using size_type = std::size_t;
    using difference_type = container::difference_type;
    using reference = double&;
    using const_reference = const double&;
    using pointer = double*;
    using const_pointer = const double*;
    using iterator = container::iterator;
    using const_iterator = container::const_iterator;
    using reverse_iterator = container::reverse_iterator;
    using const_reverse_iterator = container::const_reverse_iterator;
private:
    friend class WaterDistributionSystem;

/*------- Member objects -------*/
protected:
    // === Properties ===
    container m_multipliers;

/*------- Member functions -------*/
// (constructor)
public:
    Pattern() = delete;
    Pattern(const WaterDistributionSystem& wds, const EN_Name_t& name); // Constructor

// (destructor)
public:
    virtual ~Pattern() = default;
    
// clone()
public:

// (EPANET constructor)
public:
    static auto make_from_EN_for(const WaterDistributionSystem& wds, const EN_Name_t& name) -> std::unique_ptr<Pattern>;

/*------- Operators -------*/
// operator=
public:

/*------- Element access -------*/
public:
    // === Read/Write properties ===
    const char* type_name() const override final
    {
        return self_traits::name;
    }

    unsigned int type_code() const override final
    {
        return self_traits::code;
    }

    // === Read-only properties ===
    // No read-only properties

    // === Results ===
    // No results

/*--- Getters and setters ---*/
public:
    /*--- Properties ---*/
    container& multipliers() { return m_multipliers; }
    const container& multipliers() const { return m_multipliers; }

/*--- Element access ---*/
public:
    reference at(size_type pos) { return m_multipliers.at(pos); }
    const_reference at(size_type pos) const { return m_multipliers.at(pos); }

    // No operator[] because it is not safe to use it with this setup

    reference front() { return m_multipliers.front(); }
    const_reference front() const { return m_multipliers.front(); }

    reference back() { return m_multipliers.back(); }
    const_reference back() const { return m_multipliers.back(); }

    // No direct access to the time series! 

/*--- Iterators ---*/
public:
    iterator begin() noexcept { return m_multipliers.begin(); }
    const_iterator begin() const noexcept { return m_multipliers.begin(); }
    const_iterator cbegin() const noexcept { return m_multipliers.cbegin(); }

    iterator end() noexcept { return m_multipliers.end(); }
    const_iterator end() const noexcept { return m_multipliers.end(); }
    const_iterator cend() const noexcept { return m_multipliers.cend(); }

    reverse_iterator rbegin() noexcept { return m_multipliers.rbegin(); }
    const_reverse_iterator rbegin() const noexcept { return m_multipliers.rbegin(); }
    const_reverse_iterator crbegin() const noexcept { return m_multipliers.crbegin(); }

    reverse_iterator rend() noexcept { return m_multipliers.rend(); }
    const_reverse_iterator rend() const noexcept { return m_multipliers.rend(); }
    const_reverse_iterator crend() const noexcept { return m_multipliers.crend(); }

/*--- Capacity ---*/
public:
    bool empty() const noexcept { return m_multipliers.empty(); }

    size_type size() const noexcept { return m_multipliers.size(); }

    size_type max_size() const noexcept { return m_multipliers.max_size(); }

    void reserve(size_type new_cap) { m_multipliers.reserve(new_cap); }

    size_type capacity() const noexcept { return m_multipliers.capacity(); }

    // No shrink_to_fit
    
/*--- Modifiers ---*/
public:
    void retrieve_EN_index() override;
    void retrieve_EN_properties() override;

    void clear() noexcept { m_multipliers.clear(); }

    iterator insert(const_iterator pos, const_reference value) { return m_multipliers.insert(pos, value); }
    iterator insert(const_iterator pos, double&& value) { return m_multipliers.insert(pos, value); }
    iterator insert(const_iterator pos, size_type count, const_reference value) { return m_multipliers.insert(pos, count, value); }
    template< class InputIt >
    iterator insert(const_iterator pos, InputIt first, InputIt last) { return m_multipliers.insert(pos, first, last); }
    iterator insert(const_iterator pos, std::initializer_list<double> ilist) { return m_multipliers.insert(pos, ilist); }

    template< class... Args >
    iterator emplace(const_iterator pos, Args&&... args) { return m_multipliers.emplace(pos, args...); }

    iterator erase(const_iterator pos) { return m_multipliers.erase(pos); }
    iterator erase(const_iterator first, const_iterator last) { return m_multipliers.erase(first, last); }

    void push_back(const_reference value) { m_multipliers.push_back(value); }
    void push_back(double&& value) { m_multipliers.push_back(value); }

    template< class... Args >
    reference emplace_back(Args&&... args) { return m_multipliers.emplace_back(args...); }

    void pop_back() { m_multipliers.pop_back(); }

    void resize(size_type count) { m_multipliers.resize(count); }
    void resize(size_type count, const_reference value) { m_multipliers.resize(count, value); }

    // TODO: swap void swap(container& other) { m_multipliers.swap(other); }

}; // class Pattern

} // namespace bevarmejo::wds

#endif // BEMELIB_WDS_ELEMENTS_PATTERN_HPP