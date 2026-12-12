#include <cassert>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include "beme/wds/utility/global_times.hpp"

#include "beme/wds/utility/time_series.hpp"

namespace bevarmejo {

namespace log {
namespace fname {
static const std::string time_series= "time_series";
static const std::string duration= "duration_s";
static const std::string discard_time_series= "discard_time_series";
} // namespace fname 
} // namespace log 
 

namespace wds {
namespace aux {

// Constructors 

GlobalTimes::GlobalTimes() : 
    GlobalTimes(0l, 0l)
{ }

GlobalTimes::GlobalTimes(time::Instant a_duration_s) : 
    GlobalTimes(0l, a_duration_s) 
{ }

GlobalTimes::GlobalTimes(time::Instant a_shift_start_time_s, time::Instant a_duration_s) :
    m_shift_start_time_s(a_shift_start_time_s),
    m_duration_s(a_duration_s),
    m_constant(std::make_unique<TimeSeries>(*this)),
    m_results(std::make_unique<TimeSeries>(*this)),
    m_ud_time_series()
{
    beme_throw_if(m_duration_s < 0, std::invalid_argument,
        "Impossible to create the GlobalTimes object.",
        "Duration must be greater than or equal to 0.",
        "Duration: ", a_duration_s);
}

GlobalTimes::GlobalTimes(const GlobalTimes& other) :
    m_shift_start_time_s(other.m_shift_start_time_s),
    m_duration_s(other.m_duration_s),
    m_constant(std::make_unique<TimeSeries>(*this)),
    m_results(std::make_unique<TimeSeries>(*this, *other.m_results)),
    m_ud_time_series()
{
    for (const auto& [key, p_time_series] : other.m_ud_time_series) {
        m_ud_time_series[key] = std::make_unique<TimeSeries>(*this, *p_time_series);
    }
}

GlobalTimes::GlobalTimes(GlobalTimes&& other) :
    m_shift_start_time_s(other.m_shift_start_time_s),
    m_duration_s(other.m_duration_s),
    m_constant(std::make_unique<TimeSeries>(*this)),
    m_results(std::make_unique<TimeSeries>(*this, std::move(*other.m_results))),
    m_ud_time_series()
{
    for (auto& [key, p_time_series] : other.m_ud_time_series) {
        m_ud_time_series[key] = std::make_unique<TimeSeries>(*this, std::move(*p_time_series));
    }
}

GlobalTimes& GlobalTimes::operator=(const GlobalTimes& other) { 
    if (this == &other)
        return *this;

    m_shift_start_time_s = other.m_shift_start_time_s;

    m_duration_s = other.m_duration_s;

    // m_constant no need to copy because it's always the same
    
    // I can simply copy the results but creating a new object so that the old is destroyed with the unique_ptr substitution.
    m_results = std::make_unique<TimeSeries>(*this, other.m_results->time_steps());

    // Copying the others, I could reassign the timesteps to the same ones, delete the non existing in other and create 
    // new ones for the non existing in this, but it's easier to just clear and copy.
    m_ud_time_series.clear();
    m_ud_time_series.reserve(other.m_ud_time_series.size());

    for (const auto& [key, p_time_series] : other.m_ud_time_series) {
        // First allocate and then actully copy the TimeSteps.
        m_ud_time_series[key] = std::make_unique<TimeSeries>(*this);
        *m_ud_time_series[key] = *p_time_series;
    }

    return *this;
}

GlobalTimes& GlobalTimes::operator=(GlobalTimes&& other) { 
    if (this == &other)
        return *this;

    m_shift_start_time_s = other.m_shift_start_time_s;

    m_duration_s = other.m_duration_s;

    // m_constant no need to move because it's always the same

    *m_results = std::move(*other.m_results);

    // Moving the other time series, I can't simply move the map because the uniqeu_ptr<TimeSeries> would still have 
    // the old reference to the other GlobalTimes object. As in the copy assignment, I will clear and copy.

    m_ud_time_series.clear();
    m_ud_time_series.reserve(other.m_ud_time_series.size());

    for (auto& [key, p_time_series] : other.m_ud_time_series) {
        // First allocate and then actully move the TimeSteps.
        m_ud_time_series[key] = std::make_unique<TimeSeries>(*this);
        *m_ud_time_series[key] = std::move(*p_time_series);
    }

    return *this;
} 

// Getters 

time::Instant GlobalTimes::shift_start_time_s() const { 
    return m_shift_start_time_s;
}

time::Instant GlobalTimes::duration_s() const { 
    return m_duration_s; 
}

const wds::aux::TimeSeries& GlobalTimes::constant() const { 
    return *m_constant; 
}

wds::aux::TimeSeries& GlobalTimes::results() { 
    return *m_results; 
}

const wds::aux::TimeSeries& GlobalTimes::results() const { 
    return *m_results; 
}

std::size_t GlobalTimes::n_time_series() const { 
    return m_ud_time_series.size(); 
}

const wds::aux::TimeSeries& GlobalTimes::time_series(const std::string& name) const
{

    if (name == label::_CONSTANT_TS)
        return constant();

    if (name == label::_RESULTS_TS)
        return results();

    auto it = m_ud_time_series.find(name);
    beme_throw_if(it == m_ud_time_series.end(), std::invalid_argument,
        "Impossible to access the requested time series.",
        "Time series not found.",
        "TimeSeries name: ", name);
    
    return *it->second;
}

wds::aux::TimeSeries& GlobalTimes::time_series(const std::string& name)
{
    beme_throw_if(name == label::_CONSTANT_TS, std::invalid_argument,
        "Impossible to access the requested time series.",
        "Cannot access the constant time series from a non const GlobalTimes object.");
    
    if (name == label::_RESULTS_TS)
        return results();

    auto it= m_ud_time_series.find(name);
    beme_throw_if(it == m_ud_time_series.end(), std::invalid_argument,
        "Impossible to access the requested time series.",
        "Time series not found.",
        "TimeSeries name: ", name);
    
    return *it->second;
}

// Setters

void GlobalTimes::shift_start_time_s(const time::Instant a_shift_start_time_s)
{
    m_shift_start_time_s = a_shift_start_time_s;
}

void GlobalTimes::duration_s(const time::Instant a_duration_s)
{
    beme_throw_if(a_duration_s < 0, std::invalid_argument,
        "Impossible to set the duration of the GlobalTimes object.",
        "Duration must be greater than or equal to 0.",
        "Duration: ", a_duration_s);
                                                    
    m_duration_s = a_duration_s;
}

void GlobalTimes::discard_time_series(const std::string& name)
{
    beme_throw_if(name == label::_CONSTANT_TS || name == label::_RESULTS_TS, std::invalid_argument,
        "Impossible to discard the requested time series.",
        "Time series name is reserved and cannot be used.",
        "TimeSeries name: ", name);
                     
    auto it= m_ud_time_series.find(name);
    if (it == m_ud_time_series.end())
        return; // Nothing to do.

    m_ud_time_series.erase(it);
}

} // namespace aux
} // namespace wds
} // namespace bevarmejo
