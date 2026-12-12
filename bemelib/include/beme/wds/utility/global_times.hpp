#ifndef BEMELIB_WDS_UTILITY_GLOBAL_TIMES_HPP
#define BEMELIB_WDS_UTILITY_GLOBAL_TIMES_HPP


#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "beme/utility/exceptions.hpp"

#include "beme/utility/epanet/time.hpp"

namespace bevarmejo {

namespace time {
using time_t = bevarmejo::epanet::time_t;
using Instant= time_t;
using TimeSteps= std::vector<Instant>;

struct AbsoluteTime { };
struct RelativeTime { };

} // namespace time

namespace label {

static const std::string _CONSTANT_TS = "Constant";
static const std::string _RESULTS_TS = "Results";

} // namespace label 


namespace log {
namespace cname {
static const std::string global_times= "GlobalTimes";
} // namespace cname

namespace fname {
static const std::string create_time_series= "create_time_series";
} // namespace fname
    
} // namespace log

namespace wds {
namespace aux {

// Forward declaration because we will keep track of time series create from this class
class TimeSeries;

class GlobalTimes  {

public:
    using container= std::unordered_map<std::string, std::unique_ptr<TimeSeries>>;

private:
    time::Instant m_shift_start_time_s; // Shift for the start time of the simulation in seconds, but this is only for control rules and eventually for visualization. Simulations and times always start at 0.
    time::Instant m_duration_s;         // Duration of the simulation in seconds. This will be used for integration purposes in the time series.

    const std::unique_ptr<const TimeSeries> m_constant; // Special time series for constant values. Always existing and never changing.

    std::unique_ptr<TimeSeries> m_results; // Time series for the results of the simulations. Always existing and mutable by the user.

    container m_ud_time_series; // User defined time series.
    
public:
    // Constructors
    GlobalTimes();
    GlobalTimes(time::Instant a_duration_s);
    GlobalTimes(time::Instant a_shift_start_time_s, time::Instant a_duration_s);

    GlobalTimes(const GlobalTimes&);
    GlobalTimes(GlobalTimes&&);

    GlobalTimes& operator=(const GlobalTimes&);
    GlobalTimes& operator=(GlobalTimes&&);

    // Destructor default implementation
    ~GlobalTimes() = default;

// Getters
public:
    time::Instant shift_start_time_s() const;

    time::Instant duration_s() const;

    const TimeSeries& constant() const;

    TimeSeries& results();
    const TimeSeries& results() const;

    std::size_t n_time_series() const;

    TimeSeries& time_series(const std::string& name);
    const TimeSeries& time_series(const std::string& name) const;

// Setters
public:
    void shift_start_time_s(const time::Instant a_shift_start_time_s);

    void duration_s(const time::Instant a_duration_s);

    template <typename... Args>
    std::pair<container::iterator, bool> create_time_series(const std::string& name, Args&&... args)
    {
        beme_throw_if(name == label::_CONSTANT_TS || name == label::_RESULTS_TS, std::invalid_argument,
            "Impossible to create the requested time series.",
            "Time series name is reserved and cannot be used.",
            "Name: ", name);
        
        return m_ud_time_series.emplace(name, std::make_unique<TimeSeries>(*this, std::forward<Args>(args)...));
    }

    void discard_time_series(const std::string& name);

}; // class GlobalTimes

} // namespace aux
} // namespace wds
} // namespace bevarmejo

#endif // BEMELIB_WDS_UTILITY_GLOBAL_TIMES_HPP
