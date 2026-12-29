#ifndef BEMELIB_UTILITY_PAGMO_SERIALIZERS_JSON_BEVARMEJO_ALLOWED_OBJECTS_HPP
#define BEMELIB_UTILITY_PAGMO_SERIALIZERS_JSON_BEVARMEJO_ALLOWED_OBJECTS_HPP

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <pagmo/algorithms/nsga2.hpp>
#include <pagmo/algorithms/nsga3.hpp>

#include "beme/io/json.hpp"
#include "beme/io/aliased_key.hpp"
#include "beme/io/keys/bemeopt.hpp"
#include "beme/utility/exceptions.hpp"
#include "beme/utility/string.hpp"

namespace bevarmejo::io::key::detail
{
static constexpr bevarmejo::io::AliasedKey cr{"Crossover probability", "cr"}; // "Crossover probability", "cr"
static constexpr bevarmejo::io::AliasedKey eta_c{"Distribution index for crossover", "eta_c"}; // "Distribution index for crossover", "eta_c"
static constexpr bevarmejo::io::AliasedKey m{"Mutation probability", "m"}; // "Mutation probability", "m"
static constexpr bevarmejo::io::AliasedKey eta_m{"Distribution index for mutation", "eta_m"}; // "Distribution index for mutation", "eta_m"
static constexpr auto divisions = bevarmejo::io::AliasedKey{"Reference direction divisions", "Divisions"}; // "Reference direction divisions", "Divisions"
static constexpr auto divisions_inner = bevarmejo::io::AliasedKey{"Reference direction inner divisions", "Divisions inner"}; // "Reference direction inner divisions", "Divisions inner"
static constexpr auto random_mating = bevarmejo::io::AliasedKey{"Random mating"}; // "Random mating"
static constexpr auto use_memory = bevarmejo::io::AliasedKey{"Inter-generational memory", "Use memory"}; // "Inter-generational memory", "Use memory"
static constexpr bevarmejo::io::AliasedKey seed{"Seed"}; // "Seed"
static constexpr bevarmejo::io::AliasedKey verbosity{"Verbosity"}; // "Verbosity"
} // namespace bevarmejo::io::key::detail

NLOHMANN_JSON_NAMESPACE_BEGIN
template <>
struct adl_serializer<pagmo::nsga2>
{

    static void to_json(Json &j, const pagmo::nsga2 &algo)
    {
        // Reset the json object, just in case.
        j = Json{};
   
        // Unfortuntaley, except for the verbosity, there are no methods to retrieve
        // the parameters of the algorithm. I need to parse them starting from the
        // extra info string.
        
        std::string extra_info = algo.get_extra_info();
        extra_info.erase(std::remove(extra_info.begin(), extra_info.end(), '\t'), extra_info.end());
        std::vector<std::string> key_value_strings = bevarmejo::split(extra_info, '\n');

        for (const auto& kv : key_value_strings)
        {
            // Extract the key (i.e., before the ':'), if no ':' is found, the key is the whole string
            const auto tokens = bevarmejo::split(kv, ':');
            const std::string& key = tokens[0];

            if (key == bevarmejo::io::key::detail::cr.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::detail::cr()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::eta_c.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::detail::eta_c()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::m.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::detail::m()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::eta_m.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::detail::eta_m()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::seed.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::detail::seed()] = std::stoull(tokens[1]); 
            }
            else if (key == bevarmejo::io::key::detail::verbosity.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::detail::verbosity()] = std::stoul(tokens[1]);
            }
            else if (key == bevarmejo::io::key::generations.as<bevarmejo::detail::text_case::SentenceCase>())
            {
                j[bevarmejo::io::key::generations()] = std::stoul(tokens[1]);
            }
            else
            {
                beme_throw(std::runtime_error,
                    "Cannot serialize the pagmo::nsga2",
                    "Unknown key is not supported.",
                    "AliasedKey : ", key);
            }
        }
    }

    static void from_json(const Json &j, pagmo::nsga2 &algo)
    {
        // The correct default behaviour is to use the default values implemented
        // in pagmo::nsga2.
        unsigned int gen = j.value(bevarmejo::io::key::generations.as_in(j), 1u);
        double cr = j.value(bevarmejo::io::key::detail::cr.as_in(j), 0.95);
        double eta_c = j.value(bevarmejo::io::key::detail::eta_c.as_in(j), 10.);
        double m = j.value(bevarmejo::io::key::detail::m.as_in(j), 0.01);
        double eta_m = j.value(bevarmejo::io::key::detail::eta_m.as_in(j), 50.);
        unsigned int seed = j.value(bevarmejo::io::key::detail::seed.as_in(j), pagmo::random_device::next());
        unsigned int verb = j.value(bevarmejo::io::key::detail::verbosity.as_in(j), 0u);

        algo = pagmo::nsga2(gen, cr, eta_c, m, eta_m, seed);
        algo.set_verbosity(verb);
    }

};

template <>
struct adl_serializer<pagmo::nsga3> {

    static void to_json(Json &j, const pagmo::nsga3 &algo) {
        // Reset the json object, just in case.
        j = Json{};
   
        // Unfortuntaley, except for seed and verbosity, there are no methods to retrieve
        // the parameters of the algorithm. I need to parse them starting from the
        // extra info string.
        
        std::string extra_info = algo.get_extra_info();
        extra_info.erase(std::remove(extra_info.begin(), extra_info.end(), '\t'), extra_info.end());
        std::vector<std::string> key_value_strings = bevarmejo::split(extra_info, '\n');

        for (const auto& kv : key_value_strings) {
            // Extract the key (i.e., before the ':'), if no ':' is found, the key is the whole string
            const auto tokens = bevarmejo::split(kv, ':');
            const std::string& key = tokens[0];

            if (key == bevarmejo::io::key::detail::cr.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::cr()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::eta_c.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::eta_c()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::m.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::m()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::eta_m.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::eta_m()] = std::stod(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::divisions.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::divisions()] = std::stoull(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::divisions_inner.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::divisions_inner()] = std::stoull(tokens[1]);
            }
            else if (key == bevarmejo::io::key::detail::random_mating.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::random_mating()] = (tokens[1] == " true") ? true : false; // space is there too
            }
            else if (key == bevarmejo::io::key::detail::use_memory.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::use_memory()] = (tokens[1] == " true") ? true : false; // space is there too
            }
            else if (key == bevarmejo::io::key::detail::seed.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::seed()] = std::stoull(tokens[1]); 
            }
            else if (key == bevarmejo::io::key::detail::verbosity.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::detail::verbosity()] = std::stoul(tokens[1]);
            }
            else if (key == bevarmejo::io::key::generations.as<bevarmejo::detail::text_case::SentenceCase>()) {
                j[bevarmejo::io::key::generations()] = std::stoul(tokens[1]);
            }
            else {
                beme_throw(std::runtime_error,
                    "Cannot serialize the pagmo::nsga3",
                    "Unknown key is not supported.",
                    "AliasedKey : ", key);
            }
        }
    }

    static void from_json(const Json &j, pagmo::nsga3 &algo)
    {
        // Default values as implemented in pagmo::nsga3.
        unsigned int gen = j.value(bevarmejo::io::key::generations.as_in(j), 1u);
        double cr = j.value(bevarmejo::io::key::detail::cr.as_in(j), 1.0);
        double eta_c = j.value(bevarmejo::io::key::detail::eta_c.as_in(j), 30.);
        double m = j.value(bevarmejo::io::key::detail::m.as_in(j), 0.10);
        double eta_m = j.value(bevarmejo::io::key::detail::eta_m.as_in(j), 20.);
        std::size_t div = j.value(bevarmejo::io::key::detail::divisions.as_in(j), 12u);
        std::size_t div_inn = j.value(bevarmejo::io::key::detail::divisions_inner.as_in(j), 0u);
        bool rand_mating = j.value(bevarmejo::io::key::detail::random_mating.as_in(j), true);
        unsigned int seed = j.value(bevarmejo::io::key::detail::seed.as_in(j), pagmo::random_device::next());
        bool use_mem = j.value(bevarmejo::io::key::detail::use_memory.as_in(j), false);
        unsigned int verb = j.value(bevarmejo::io::key::detail::verbosity.as_in(j), 0u);

        algo = pagmo::nsga3(gen, cr, eta_c, m, eta_m, div, div_inn,
            rand_mating, seed, use_mem);
        algo.set_verbosity(verb);
    }

};

NLOHMANN_JSON_NAMESPACE_END

#endif // BEMELIB_UTILITY_PAGMO_SERIALIZERS_JSON_BEVARMEJO_ALLOWED_OBJECTS_HPP