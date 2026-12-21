#ifndef BEMELIB_PROBLEM_OBJECTIVE_FUNCTION_HPP
#define BEMELIB_PROBLEM_OBJECTIVE_FUNCTION_HPP

#include "beme/io/json.hpp"

#include <string_view>

namespace bevarmejo {

template <typename Metrics>
class ObjectiveFunction {
public:
    virtual std::string_view type() const noexcept = 0;

public:
    virtual ~ObjectiveFunction() = default;

public:
    double operator()(const Metrics& cms) const {
        return this->compute(cms);
    }
    virtual double compute(const Metrics& cms) const = 0;
    virtual Json params_to_json() const = 0;
};

} // namespace bevarmejo

#endif // BEMELIB_PROBLEM_OBJECTIVE_FUNCTION_HPP
