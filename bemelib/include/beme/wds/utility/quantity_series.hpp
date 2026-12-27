#ifndef BEMELIB_WDS_UTILITY_QUANTITY_SERIES_HPP
#define BEMELIB_WDS_UTILITY_QUANTITY_SERIES_HPP


#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "beme/io/json.hpp"
#include "beme/io/streams.hpp"

#include "beme/utility/epanet/time.hpp"
#include "beme/wds/utility/time_series.hpp"

namespace bevarmejo {
namespace wds {
namespace aux {

// just a base class to be able to use the same pointer for different types
class QuantitySeriesBase {

/*--- Attributes ---*/
protected:
    const TimeSeries& m_time_series;

public:
// Default all constructors and destructor
    QuantitySeriesBase() = delete;
    QuantitySeriesBase(const TimeSeries& time_series) : m_time_series(time_series) { }
    QuantitySeriesBase(const QuantitySeriesBase& other) = default;
    QuantitySeriesBase(QuantitySeriesBase&& other) noexcept = default;
    QuantitySeriesBase& operator=(const QuantitySeriesBase& other) = delete;
    QuantitySeriesBase& operator=(QuantitySeriesBase&& other) noexcept = delete;
    virtual ~QuantitySeriesBase() = default;

    // Clone method to be able to copy the objects.
    std::unique_ptr<QuantitySeriesBase> clone() const {
        return std::unique_ptr<QuantitySeriesBase>(_clone());
    }

protected:
    virtual QuantitySeriesBase* _clone() const = 0;

/*--- Getters and setters ---*/
public:
    // get TimeSeries, you can't modify it as it is a const reference
    const TimeSeries& time_series() const { return m_time_series; }

public:
    virtual void clear() noexcept = 0;
    
}; // class QuantitySeriesBase

template <typename T>
class QuantitySeries final : public QuantitySeriesBase {

/*--- Member types ---*/
public:
    using container= std::vector<T>;
    using inherited= QuantitySeriesBase;

	using key_type = bevarmejo::time::time_t;
    using value_type= T;
    using instant_type= std::pair<key_type, T&>;
    using const_instant_type= std::pair<key_type, const T&>;
    using size_type= std::size_t;
    using difference_type= std::ptrdiff_t;
    using reference= T&;
    using const_reference= const T&;
    using pointer= T*;
    using const_pointer= const T*;

/*--- Attributes ---*/
protected:
    container m_values;

/*--- Member methods ---*/
public:
    // The quantity series is allowed to be accessed only if the values are one 
    // or two more values than the time steps. One value is for the zero time 
    // and one (optional) for the end time. If the latter is not there and 
    // m_values.size() == m_time_series.inner_size()+1, then the last value
    // is the same as the first one
    // or one value more (for the end time).
    bool is_accessible() const noexcept { 
        return ((m_time_series.size() == m_values.size()) ||
                (m_time_series.size()+1 == m_values.size()) );
    }

    void check_access() const
    {
        beme_throw_if(  (m_time_series.size() != m_values.size()) &&
                        (m_time_series.size()+1 != m_values.size()), std::runtime_error,
            "Impossible to access the values with the current state.",
            "Expected value size to be: ", m_time_series.size(),
            "Actual value size is: ", m_values.size());
    }
            

/*--- Constructors ---*/
public:

    QuantitySeries() = delete;

    QuantitySeries( const TimeSeries& time_steps ) : 
        inherited(time_steps), 
        m_values()
    {
        this->reserve();
    }

    QuantitySeries( const TimeSeries& time_steps, 
                    const_reference a_value) : 
        inherited(time_steps),
        m_values()
    {
        // I have faith in the TimeSeries to be always well defined
        m_values.assign(m_time_series.size(), a_value);
    }

    QuantitySeries( const TimeSeries& time_steps, const container& values) : 
        inherited(time_steps),
        m_values(values)
    {
        this->reserve();
    }
    QuantitySeries(const QuantitySeries& other) = default;
    QuantitySeries(QuantitySeries&& other) noexcept = default;
    explicit QuantitySeries(const TimeSeries& time_steps, const QuantitySeries& other) : 
        inherited(time_steps),
        m_values(other.m_values)
    {
        this->reserve();
    }


    QuantitySeries& operator=(const QuantitySeries& other) {
        if (this != &other) {
            // You can't reassign the TimeSeries of the inherited class because is const reference
            m_values= other.m_values;
        }
        return *this;
    }
    QuantitySeries& operator=(QuantitySeries&& other) noexcept {
        if (this != &other) {
            // You can't reassign the TimeSeries of the inherited class because is const reference
            m_values= std::move(other.m_values);
        }
        return *this;
    }

    virtual ~QuantitySeries() = default;

protected:
    virtual QuantitySeriesBase* _clone() const override {
        return new QuantitySeries(*this);
    }

/*--- Getters and setters ---*/
public:
    // No access allowed to the values, only through the methods. 
    const container& values() const { return m_values; }
    // Let's make it private so that friend classes, like the iterator can access it.
private:
    container& values() { return m_values; }

/*--- Element access ---*/
// In general, it is not possible to access the values unless the values series is 
// as long as the time series. It is still possible to modify it with insert, commit
// etc., but access (read only or not) will throw an error. 
// Asking for an iterator will automatically return the end iterator.
public:

    instant_type at( size_type pos ) {
        check_access();

        // Only special case, is full quantity series and you want the last element (Tend).
        if (pos == m_time_series.size() && m_time_series.size() == m_values.size())
            return {m_time_series.back(), m_values.front()};

        // Else let the at functions throw the exceptions.
        return {m_time_series.at(pos), m_values.at(pos)};
    }

    const_instant_type at( size_type pos ) const {
        check_access();
        
        // Only special case, is full quantity series and you want the last element (Tend).
        if (pos == m_time_series.size() && m_time_series.size() == m_values.size())
            return {m_time_series.back(), m_values.front()};

        // Else let the at functions throw the exceptions.
        return {m_time_series.at(pos), m_values.at(pos)};
    }

    reference when_t( time_t time_s ) { 
        check_access();

        size_type pos= m_time_series.find_pos(time_s);

        beme_throw_if( pos == m_time_series.size(), std::out_of_range,
            "Impossible to access the values with the current state.",
            "Trying to access a time that is out of range or non existing.",
            "Time: ", time_s,
            "Intended position: ", pos,
            "Time series size: ", m_time_series.size());

        if (pos == m_time_series.size() && m_time_series.size() == m_values.size())
            return m_values.front();

        return m_values.at(pos);
    }
    const_reference when_t( time_t time_s ) const {
        check_access();

        size_type pos= m_time_series.find_pos(time_s);

        beme_throw_if( pos == m_time_series.size(), std::out_of_range,
            "Impossible to access the values with the current state.",
            "Trying to access a time that is out of range or non existing.",
            "Time: ", time_s,
            "Intended position: ", pos,
            "Time series size: ", m_time_series.size());

        if (pos == m_time_series.size() && m_time_series.size() == m_values.size())
            return m_values.front();

        return m_values.at(pos);
    }

    // No operator[] because it is not safe to use it with this setup

    instant_type front() { 
        check_access();

        return {m_time_series.front(), m_values.front()};
    }
    const_instant_type front() const { 
        check_access();
    
        return {m_time_series.front(), m_values.front()};
    }

    reference when_t0() { return when_t(0l); }
    const_reference when_t0() const { return when_t(0l); }

    instant_type back() { 
        check_access();

        if (m_time_series.size() == m_values.size())
            return {m_time_series.back(), m_values.front()};

        // else m_time_series.size()+1 == m_values.size()
        return {m_time_series.back(), m_values.back()};
    }
    const_instant_type back() const { 
        check_access();

        if (m_time_series.size() == m_values.size())
            return {m_time_series.back(), m_values.front()};

        // else m_time_series.size()+1 == m_values.size()
        return {m_time_series.back(), m_values.back()};
    }

    reference when_tH() { return when_t(m_time_series.back()); }
    const_reference when_tH() const { return when_t(m_time_series.back()); }

    // No direct access to the time series! 

    // When the time series is a constant, you can alo access the value with some special methods:
    reference value()
    {
        check_access();

        beme_throw_if( m_time_series.size() != 1, std::runtime_error,
            "Impossible to access the values with the current state.",
            "Trying to access a constant value when the time series is not constant.",
            "Time series size: ", m_time_series.size());

        return m_values.front();
    }
    const_reference value() const
    {
        check_access();

        beme_throw_if( m_time_series.size() != 1, std::runtime_error,
            "Impossible to access the values with the current state.",
            "Trying to access a constant value when the time series is not constant.",
            "Time series size: ", m_time_series.size());
            
        return m_values.front();
    }
    void value(const_reference a_value)
    {
        beme_throw_if( m_time_series.size() != 1, std::runtime_error,
            "Impossible to set the values with the current state.",
            "Trying to access a constant value when the time series is not constant.",
            "Time series size: ", m_time_series.size());

        if (m_values.empty())
        {
            m_values.push_back(a_value);
        }
        else
        {
            m_values.front() = a_value;
        }
    }
    // Even simply assign it with "="
    QuantitySeries& operator=(const_reference a_value)
    {
        value(a_value);
        return *this;
    }

/*--- Iterators ---*/
// Iterators follow the same behaviour of the TimeSeries, so from 0 to m_time_series.size()-1 
// access m_time_series and m_values at position.
// At index = m_time_series.size() and if m_time_series.size()+1 == m_values:
//       access duration_s and m_values[index].
// At index = m_time_series.size() and if m_time_series.size() == m_values:
//       access duration_s and m_values[0].
// Dereferencing the end iterator is UB.
private:
    template <typename TS>
    class Iterator {
    public:
        using iterator_category= std::random_access_iterator_tag;
        using value_type = typename std::conditional<
            std::is_const<TS>::value,
            typename TS::const_instant_type,
            typename TS::instant_type
        >::type;
        using size_type= typename TS::size_type;
        using difference_type= typename TS::difference_type;
        using pointer= typename TS::instant_type*;
    private:
        TS* m_qs;
        size_type m_index;

    public:
        Iterator(TS* qs, size_type index) : m_qs(qs), m_index(index) { }

        value_type operator*() const {
            assert(m_index < m_qs->size() && "Dereferencing the end iterator.");

            if (m_index == m_qs->size())
                return {m_qs->time_series().back(), m_qs->values().front()};

            return {m_qs->time_series().at(m_index), m_qs->values()[m_index]};
        }
        
        value_type operator[](difference_type n) const { return *(*this + n); }

        Iterator& operator++() { 
            assert(m_index < m_qs->size() && "Incrementing the end iterator.");

            if (m_index < m_qs->size())
                ++m_index;
            return *this;
        }
        Iterator operator++(int) {
            assert(m_index < m_qs->size() && "Incrementing the end iterator.");

            Iterator tmp= *this;
            if (m_index < m_qs->size())
                ++m_index;
            return tmp;
        }
        Iterator& operator--() {
            assert(m_index > 0 && "Decrementing begin iterator");

            if (m_index > 0)
                --m_index;
            return *this;
        }
        Iterator operator--(int) {
            assert(m_index > 0 && "Decrementing begin iterator");

            auto tmp= *this;
            if (m_index > 0)
                --m_index;
            return tmp;
        }

        Iterator& operator+=(difference_type n) {
            assert(m_index + n <= m_qs->size() && "Going out of bounds.");

            // Overflow check
            if (n < 0 && m_index < -n)
                m_index= 0;
            else {
                size_type upb= m_qs->size();
                m_index= (m_index+n > upb) ? upb : m_index+n;
            }

            return *this;   
        }
        Iterator operator+(difference_type n) const { auto tmp= *this; return tmp += n; }
        Iterator& operator-=(difference_type n) { return (*this += -n); }
        Iterator operator-(difference_type n) const { return (*this + -n); }
        difference_type operator-(const Iterator& other) const { return m_index - other.m_index; }

        bool operator==(const Iterator& other) const { return m_index == other.m_index; }
        bool operator!=(const Iterator& other) const { return m_index != other.m_index; }
        bool operator<(const Iterator& other) const { return m_index < other.m_index; }
        bool operator>(const Iterator& other) const { return m_index > other.m_index; }
        bool operator<=(const Iterator& other) const { return m_index <= other.m_index; }
        bool operator>=(const Iterator& other) const { return m_index >= other.m_index; }
    };

    template <typename TS>
    class ReverseIterator {
    public:
        using iterator_category= std::bidirectional_iterator_tag;
        using value_type = typename std::conditional<
            std::is_const<TS>::value,
            typename TS::const_instant_type,
            typename TS::instant_type
        >::type;
        using size_type= typename TS::size_type;
        using difference_type= typename TS::difference_type;
        using pointer= typename TS::instant_type*;
    private:
        TS* m_qs;
        size_type m_index;

    public:
        ReverseIterator(TS* qs, size_type index) : m_qs(qs), m_index(index) { }

        value_type operator*() const {
            assert(m_index > 0 && "Dereferencing the rend iterator.");

            if (m_index == m_qs->size())
                return {m_qs->time_steps().back(), m_qs->values().front()};

            return {m_qs->time_steps().at(m_index - 1), m_qs->values()[m_index - 1]};
        }

        value_type operator[](difference_type n) const { return *(*this + n); }

        ReverseIterator& operator++() { 
            assert(m_index > 0 && "Incrementing the rend iterator");

            if (m_index > 0)
                --m_index;
            return *this;
        }
        ReverseIterator operator++(int) {
            assert(m_index > 0 && "Incrementing the rend iterator");

            auto tmp= *this;
            if (m_index > 0)
                --m_index;
            return tmp;
        }
        ReverseIterator& operator--() {
            assert(m_index < m_qs->size() && "Decrementing the rbegin iterator");

            if (m_index < m_qs->size())
                ++m_index;
            return *this;
        }
        ReverseIterator operator--(int) {
            assert(m_index < m_qs->size() && "Decrementing the rbegin iterator");

            auto tmp= *this;
            if (m_index < m_qs->size())
                ++m_index;
            return tmp;
        }

        ReverseIterator& operator+=(difference_type n) {
            assert(m_index - n <= m_qs->size() && "Going out of bounds.");

            // Overflow check
            if (n > 0 && m_index < n)
                m_index= 0;
            else {
                size_type upb= m_qs->size();
                m_index= (m_index-n > upb) ? upb : m_index-n;
            }

            return *this;
        }
        ReverseIterator operator+(difference_type n) const { auto tmp= *this; return tmp += n; }
        ReverseIterator& operator-=(difference_type n) { return (*this += -n); }
        ReverseIterator operator-(difference_type n) const { return (*this + -n); }
        // Reverse the logic of the comparison operators.
        difference_type operator-(const ReverseIterator& other) const { return -(m_index - other.m_index); }

        bool operator==(const ReverseIterator& other) const { return m_index == other.m_index; }
        bool operator!=(const ReverseIterator& other) const { return m_index != other.m_index; }
        // Reverse the logic of the comparison operators.
        bool operator<(const ReverseIterator& other) const { return m_index > other.m_index; }
        bool operator>(const ReverseIterator& other) const { return m_index < other.m_index; }
        bool operator<=(const ReverseIterator& other) const { return m_index >= other.m_index; }
        bool operator>=(const ReverseIterator& other) const { return m_index <= other.m_index; }
    };

public:
    using iterator= Iterator<QuantitySeries>;
    using const_iterator= Iterator<const QuantitySeries>;
    using reverse_iterator= ReverseIterator<QuantitySeries>;
    using const_reverse_iterator= ReverseIterator<const QuantitySeries>;
private:
    // Declare the iterator classes as friends
    friend class Iterator<QuantitySeries>;
    friend class Iterator<const QuantitySeries>;
    friend class ReverseIterator<QuantitySeries>;
    friend class ReverseIterator<const QuantitySeries>;
public:

    iterator begin() noexcept { 
        if (is_accessible())    return iterator(this, 0);
        else                    return end();
    }
    const_iterator begin() const noexcept { 
        if (is_accessible())    return const_iterator(this, 0);
        else                    return cend();
    }
    const_iterator cbegin() const noexcept { 
        if (is_accessible())    return const_iterator(this, 0);
        else                    return cend();
    }
    
    iterator end() noexcept { return iterator(this, m_time_series.size()); }
    const_iterator end() const noexcept { return const_iterator(this, m_time_series.size()); }
    const_iterator cend() const noexcept { return const_iterator(this, m_time_series.size()); }

    reverse_iterator rbegin() noexcept { 
        if (is_accessible())    return reverse_iterator(this, m_time_series.size());
        else                    return rend();
    }
    const_reverse_iterator rbegin() const noexcept { 
        if (is_accessible())    return const_reverse_iterator(this, m_time_series.size());
        else                    return crend();
    }
    const_reverse_iterator crbegin() const noexcept { 
        if (is_accessible())    return const_reverse_iterator(this, m_time_series.size());
        else                    return crend();
    }

    reverse_iterator rend() noexcept { return reverse_iterator(this, 0); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(this, 0); }
    const_reverse_iterator crend() const noexcept { return const_reverse_iterator(this, 0); }

/*--- Capacity ---*/
public:

    bool empty() const noexcept { return m_values.empty(); }

    size_type n_missing_values() const noexcept { 
        if (m_time_series.size() == m_values.size() || m_time_series.size()+1 == m_values.size())
            return 0ul;
        
        // else 
        difference_type diff= m_time_series.size() - m_values.size();
        return (diff > 0) ? static_cast<size_type>(diff) : 0ul;
    }

    bool is_missing_values() const noexcept { return n_missing_values() > 0ul; }

    // No simple size, because I need to add 1 to the size of the time steps
    size_type inner_size() const noexcept { return m_values.size(); }

    // Length is the number of iterations you can do on the object.
    // If the quantity is not full, you can not iterate over it.
    // Use n_missing_values() and is_missing() to check if the quantity is full.
    size_type size() const noexcept { return m_time_series.size(); }

    size_type max_size() const noexcept { 
        // report the minimum of the two sizes
        return ( (m_values.max_size() > m_time_series.max_size()) ? m_time_series.max_size() : m_values.max_size() ); 
    }

    // Reserve should be called to reserve space based on the time steps size. 
    void reserve() { m_values.reserve(m_time_series.capacity()); }

    // Minimum between the capacity of the container and how many values we are missing for the given time steps.
    size_type capacity() const noexcept { return m_values.capacity() > n_missing_values() ? n_missing_values() : m_values.capacity(); }

/*--- Modifiers ---*/
public:

    // Clear the values, but keep the time steps. (e.g., for a new simulation)
    void clear() noexcept override { m_values.clear(); reserve(); }

    // for the insert, time_s works like a key, while the iterator is just a helper to know where to start looking for
    iterator insert( time_t time_s, const_reference value );
    iterator insert( time_t time_s, T&& value );
    iterator insert( const_iterator pos, time_t time_s, const_reference value );
    iterator insert( const_iterator pos, time_t time_s, T&& value );
    iterator insert( time_t time_s, size_type count, const_reference value ); // Automatically fill the values with the same value
    iterator insert( const_iterator pos, time_t time_s, size_type count, const_reference value );
    // I assume the iterator is some kind of iteratro that returns a pair of time_t and T
    template <class InputIt>
    iterator insert(const_iterator pos, InputIt first, InputIt last );
    iterator insert(const_iterator pos, std::initializer_list<instant_type> ilist ); // A list of pairs of time_t and T

    // Erase the value at the given time
    iterator erase( time_t time_s );
    iterator erase( const_iterator pos );
    iterator erase( const_iterator first, const_iterator last );

    // Push back but with a name that makes sense for time series (simpler check than insert because it is always at the end)
    void commit(time_t time_s, const_reference value)
    {
        commit(time_s, std::move(T(value)));
    }
    void commit( time_t time_s, T&& value ) {
        auto pos = m_values.size(); 

        beme_throw_if( pos > m_time_series.size(), std::out_of_range,
            "Impossible to commit the value with the current state.",
            "Trying to commit a value when the quantity series is greater than the time series.",
            "Time series size: ", m_time_series.size(),
            "Quantity series size: ", pos);

        beme_throw_if( time_s != m_time_series.at(pos), std::invalid_argument,
            "Impossible to commit the value with the current state.",
            "The time of the value must be equal to the last time step of the time series.",
            "Time step: ", time_s,
            "Expected time step: ", m_time_series.at(pos));

        m_values.push_back(std::move(value));
    }

    // Pop back but with a name that makes sense for time series (simpler check than erase because it is always at the end)
    void rollback() { m_values.pop_back(); }

    // Resize should be called when the duration of the gto changes. 
    // Failing to call this method after changing the duration of the GTO will result in an invalid time series. 
    // And the values will be truncated to the new duration.
    void resize(); // Automatic resize based on duration and time steps size
    void resize( size_type new_size ); // Resize to a new size 
    // Resize to the inner size of the time steps
    void fit_to_time_steps() {
        if (m_time_series.size() < m_values.size())
            m_values.resize(m_time_series.size());
    } 

    template< class... Args >
    iterator emplace( time_t time_s, Args&&... args );
    template< class... Args >
    iterator emplace( const_iterator pos, time_t time_s, Args&&... args );

    // Differently from the standard, I return there also an iterator for coherence.
    template< class... Args >
    iterator emplace_back( Args&&... args );

    // No swap because I have a const reference to the time steps. 
    // but specialize: swap_values
    void swap_values( QuantitySeries& other ) noexcept;

    // No extract.

    // TODO: define useful operations for time series, for example: resample, integrate and differentiate


/*--- Lookup ---*/
public:

    // No count, each time should be unique.
    size_type count( time_t time_s ) const { return m_time_series.count(time_s); }

    // Find, returns an iterator to the first time that is not less than the given time
    iterator find( time_t time_s );
    const_iterator find( time_t time_s ) const;

    // Find_pos, returns the array position to the first time that is not less than the given time
    size_type find_pos( time_t time_s ) const { return m_time_series.find_pos(time_s); }

    // No equal_range, each time should be unique.

    QuantitySeries between_t( time_t start_time_s, time_t end_time_s ) const;

    // Lower_bound, returns an iterator to the first time that is not less than the given time
    iterator lower_bound( time_t time_s );
    const_iterator lower_bound( time_t time_s ) const;

    // Lower_bound_pos, returns the array position to the last time that is not greater than the given time
    size_type lower_bound_pos( time_t time_s ) const { return m_time_series.lower_bound_pos(time_s); }
            
    // Upper_bound, returns an iterator to the first time that is greater than the given time
    iterator upper_bound( time_t time_s );
    const_iterator upper_bound( time_t time_s ) const;

    // Upper_bound_pos, returns the array position to the first time that is greater than the given time
    size_type upper_bound_pos( time_t time_s ) const { return m_time_series.upper_bound_pos(time_s); }

    time_t duration() const { return back().first - front().first; }

/*--- Operations ---*/
public:
    // Forward integration of the values
    T integrate_forward(T init = T()) const {
        T result= std::move(init);
        for (auto curr= begin(), next = begin()+1; next != end(); ++curr, ++next)
            result += (*curr).second * ((*next).first - (*curr).first);
        return result;
    }

    double mean() const {
        auto dur = duration();
        if (dur > 0) return (double)integrate_forward()/(double)dur;

        return value();
    }

    T min() const {
        auto min = begin();
        for (auto curr = begin()+1; curr != end(); ++curr) {
            if ((*curr).second < (*min).second) min = curr;
        }
        return (*min).second;
    }
};

using QuantitiesMap= std::unordered_map<std::string, std::unique_ptr<QuantitySeriesBase>>;

template <typename T>
QuantitySeries<T>& extract_quantity_series(QuantitiesMap& quantities, const std::string& key)
{
    auto it= quantities.find(key);

    beme_throw_if( it == quantities.end(), std::out_of_range,
        "Impossible to extract the quantity series with the given key.",
        "The key does not exist in the quantities map.",
        "Key: ", key);

    return dynamic_cast<QuantitySeries<T>&>(*it->second);
}

template <typename T>
inline void to_json(Json& j, const QuantitySeries<T>& obj) {
    j = Json::array();

    for (auto&& [time, value] : obj) {
        Json entry = Json::object();
        entry[std::to_string(time)] = value;
        j.push_back(std::move(entry));
    }
}

template <typename T>
inline void from_json(const Json& j, QuantitySeries<T>& reduction) {
    beme_throw(std::logic_error,
        "Cannot deserialise `QuantitySeries`, yet.",
        "Operator not implemented.");
}

} // namespace aux
} // namespace wds
} // namespace bevarmejo

#endif // BEMELIB_WDS_UTILITY_QUANTITY_SERIES_HPP
