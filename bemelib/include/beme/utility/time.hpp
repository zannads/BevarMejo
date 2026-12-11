#ifndef BEMELIB_UTILITY_TIME_HPP
#define BEMELIB_UTILITY_TIME_HPP


#include <chrono>
#include <ctime>
#include <ratio> // So that with chrono I can define durations

#include "beme/utility/epanet/time.hpp"

namespace bevarmejo
{

using time_t = epanet::time_t;

}

#endif // BEMELIB_UTILITY_TIME_HPP
