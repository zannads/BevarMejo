#ifndef BEMELIB_PROBLEMS_ANYTOWN_DATA_HPP
#define BEMELIB_PROBLEMS_ANYTOWN_DATA_HPP

#include <array>
#include <string>
#include <string_view>
#include <vector>

#include "beme/constants.hpp"
#include "beme/problems/anytown.hpp"

namespace bevarmejo::anytown::data {

inline const std::string problem_name = "anytown";

inline constexpr double treatment_plant_head_ft = 10.0;
inline constexpr double min_pressure_psi = 40.0;
inline constexpr double average_daily_flow_multiplier = 1.0;
inline constexpr double peak_flow_multiplier = 1.3;
inline constexpr double instantaneous_peak_flow_multiplier = 1.8;
inline constexpr double suggested_max_velocity_m_per_s = 1.5; // Not in the original problem.

inline constexpr double min_pressure_fireflow_psi = 20.0;
inline constexpr double fireflow_multiplier = peak_flow_multiplier;
inline constexpr double fireflow_duration_s = 7200;

// The original problem requires 500 gpm at each node, except node 90 (2500),
// nodes 75, 115 and 55 (1500), and nodes 120 and 160 (1000).
struct JunctionFireFlow {
    std::string_view junction_name;
    double flow_gpm;
    double flow_m3ps;
    double flow_lps;
};
inline constexpr std::array<JunctionFireFlow, n_fireflow_tests> fireflow_test_values{{
    { "1",  500.0, 0.0316, 31.6},
    { "2",  500.0, 0.0316, 31.6},
    { "3",  500.0, 0.0316, 31.6},
    { "4",  500.0, 0.0316, 31.6},
    { "5", 1500.0, 0.0946, 94.6}, // Original node 75
    { "6", 1500.0, 0.0946, 94.6}, // Original node 115
    { "7", 1500.0, 0.0946, 94.6}, // Original node 55
    { "8",  500.0, 0.0316, 31.6},
    { "9",  500.0, 0.0316, 31.6},
    {"10",  500.0, 0.0316, 31.6},
    {"11", 1000.0, 0.0631, 63.1}, // Original node 120
    {"12",  500.0, 0.0316, 31.6},
    {"13",  500.0, 0.0316, 31.6},
    {"14",  500.0, 0.0316, 31.6},
    {"15",  500.0, 0.0316, 31.6},
    {"16",  500.0, 0.0316, 31.6},
    {"17", 1000.0, 0.0631, 63.1}, // Original node 160
    {"18",  500.0, 0.0316, 31.6},
    {"19", 2500.0, 0.158, 158.0}  // Original node 90
}};

inline constexpr double energy_cost_kWh = 0.12; // Dollars per kWh.
inline constexpr double discount_rate = 0.12; // 12% per year.
inline constexpr double amortization_years = 20.0; // Years.

inline const std::string exis_pipes_subnet_name = "existing_pipes";
inline const std::vector<std::string> exis_pipes_el_names = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "11", "12", "17", "18", "19",
    "20", "21", "22", "23", "24", "26", "27", "28", "29", "30", "31", "32",
    "33", "34", "35", "36", "37", "38", "39", "40", "41"
};
inline const std::string city_pipes_subnet_name = "city_pipes";
inline const std::vector<std::string> city_pipes_el_names = {
    "2", "3", "4", "27", "28", "29", "30", "31", "32", "33", "34", "35", "37",
    "38", "41"
};
inline constexpr double coeff_HW_cleaned = 125.0;
inline constexpr double coeff_HW_new = 130.0;

inline const std::vector<exi_pipe_option> exi_pipe_options {
    { 6,  26.2,  14.2, 17.0, 12.0},
    { 8,  27.8,  19.8, 17.0, 12.0},
    {10,  34.1,  25.1, 17.0, 12.0},
    {12,  41.4,  32.4, 17.0, 13.0},
    {14,  50.2,  40.2, 18.2, 14.2},
    {16,  58.5,  48.5, 19.8, 15.5},
    {18,  66.2,  57.2, 21.6, 17.1},
    {20,  76.8,  66.8, 23.5, 20.2},
    {24, 109.2,  85.5, 30.1, 1000000},
    {30, 142.5, 116.1, 41.3, 1000000}
};

inline const std::string new_pipes_subnet_name = "new_pipes";
inline const std::vector<std::string> new_pipes_el_names = {
    "110", "113", "114", "115", "116", "125"
};
inline const std::vector<new_pipe_option> new_pipe_options {
    { 6,  12.8},
    { 8,  17.8},
    {10,  22.5},
    {12,  29.2},
    {14,  36.2},
    {16,  43.6},
    {18,  51.5},
    {20,  60.1},
    {24,  77.0},
    {30, 105.5}
};
inline constexpr double nonexisting_pipe_diam_ft = 0.0001;

// Default 24-hour pump group pattern, inspired by Siew et al., 2016.
inline constexpr std::array<double, bevarmejo::k_hours_per_day> pump_group_operations {
    3, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2,
    2, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 2
};

inline constexpr std::size_t max_n_installable_tanks = 2;
inline const std::string pos_tank_loc_subnet_name = "possible_tank_locations";
inline const std::vector<std::string> pos_tank_loc_el_names = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "15",
    "16", "18", "19"
};
inline constexpr double riser_length_ft = 101.0;
inline const std::vector<tank_option> tank_options {
    {  50000, 115000},
    { 100000, 145000},
    { 250000, 325000},
    { 500000, 425000},
    {1000000, 600000}
};
inline constexpr double min_w_level_tank_ft = 225.0;
inline constexpr double max_w_level_tank_ft = 250.0;
inline constexpr double bottom_height_tank_ft = 215.0; // Emergency volume below minimum.

} // namespace bevarmejo::anytown::data

#endif // BEMELIB_PROBLEMS_ANYTOWN_DATA_HPP
