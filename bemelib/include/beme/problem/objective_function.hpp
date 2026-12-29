#ifndef BEMELIB_PROBLEM_OBJECTIVE_FUNCTION_HPP
#define BEMELIB_PROBLEM_OBJECTIVE_FUNCTION_HPP

#include "beme/io/aliased_key.hpp"
#include "beme/io/json.hpp"
namespace bemeio = bevarmejo::io;

#include <memory>
#include <string_view>

namespace bevarmejo {

template <typename Metrics>
class ObjectiveFunction {
public:
    virtual std::string_view type() const noexcept = 0;

public:
    static constexpr auto key_time_reduction = bemeio::AliasedKey{"Time reduction"};

public:
    static constexpr std::string_view default_time_reduction = "mean";

public:
    virtual ~ObjectiveFunction() = default;

public:
    double operator()(const Metrics& cms) const {
        return this->compute(cms);
    }
    virtual double compute(const Metrics& cms) const = 0;
    virtual Json params_to_json() const = 0;
};

template <typename Objective, typename Metrics>
auto make_objective(const Json& params)
    -> std::shared_ptr<const ObjectiveFunction<Metrics>> {
    return std::make_shared<Objective>(params.get<Objective>());
}

} // namespace bevarmejo

#endif // BEMELIB_PROBLEM_OBJECTIVE_FUNCTION_HPP
