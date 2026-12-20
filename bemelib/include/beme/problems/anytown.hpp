#ifndef BEMELIB_PROBLEMS_ANYTOWN_HPP
#define BEMELIB_PROBLEMS_ANYTOWN_HPP
//#define DEBUGSIM

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

// The two-phase formulations had another optimisation inside to optimise operations.
// Not implemented anymore.
// #include <pagmo/algorithms/nsga2.hpp>
// #include <pagmo/algorithm.hpp>
// #include <pagmo/population.hpp>
// #include <pagmo/island.hpp>

#include "beme/constants.hpp"
#include "beme/utility/io.hpp"
namespace bemeio = bevarmejo::io;

#include "beme/wds/water_distribution_system.hpp"
#include "beme/simulation/solvers/epanet/hydraulic.hpp"
#include "beme/problem/wds_problem.hpp"

namespace bevarmejo {

// Beginning of the Anytown data and problem definition.
// As this is a benchmark problem, i.e., fully specified, the default data are
// hard-coded (inline) in the `anytown/data.hpp` header file.
// Some of these values can be override, ideally all of them.

namespace anytown {

// Forward definition of the Problem class.
class Problem;

// Cumulative interventions across all EPANET networks and evaluations.
struct DVsCounters {
    using counter = unsigned long long;
    counter cleaned_pipes = 0;
    counter duplicated_pipes = 0;
    counter new_pipes = 0;
    counter new_tanks = 0;
};

inline constexpr std::size_t n_fireflow_tests = 19;

//==============================================================================
// Objective functions
//==============================================================================
//------------------------------------------------------------------------------
// Metrics computed in fitness, that the objective functions can use!
//------------------------------------------------------------------------------
struct CachedMetrics{
    double capex_existing_pipes = std::numeric_limits<double>::quiet_NaN();
	double capex_new_pipes = std::numeric_limits<double>::quiet_NaN();
	double capex_new_tanks = std::numeric_limits<double>::quiet_NaN();
	double capex = std::numeric_limits<double>::quiet_NaN();
    double opex_per_day = std::numeric_limits<double>::quiet_NaN();
	double share_unsuccess_steps_eps = std::numeric_limits<double>::quiet_NaN();
	double norm_mean_pressure_def_eps = std::numeric_limits<double>::quiet_NaN();
	double norm_max_velocity_dev_eps = std::numeric_limits<double>::quiet_NaN();
	double mean_tri_eps = std::numeric_limits<double>::quiet_NaN();
	double share_unsuccess_steps_mrs = std::numeric_limits<double>::quiet_NaN();
	double mean_mre_mrs = std::numeric_limits<double>::quiet_NaN();
	using values_ffs = std::array<double, n_fireflow_tests>;
	values_ffs share_unsuccess_steps_ffs = [] {
		values_ffs values;
		values.fill(std::numeric_limits<double>::quiet_NaN());
		return values;
	}();
	values_ffs total_w_demand_ffs = [] {
		values_ffs values;
		values.fill(std::numeric_limits<double>::quiet_NaN());
		return values;
	}();
	values_ffs total_w_consumption_ffs = [] {
		values_ffs values;
		values.fill(std::numeric_limits<double>::quiet_NaN());
		return values;
	}();
	double mean_ud_d_ratio_ffs = std::numeric_limits<double>::quiet_NaN();
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    CachedMetrics,
    capex_existing_pipes,
    capex_new_pipes,
    capex_new_tanks,
    capex,
    opex_per_day,
    share_unsuccess_steps_eps,
    norm_mean_pressure_def_eps,
    norm_max_velocity_dev_eps,
    mean_tri_eps,
    share_unsuccess_steps_mrs,
    mean_mre_mrs,
    share_unsuccess_steps_ffs,
    total_w_demand_ffs,
    total_w_consumption_ffs,
    mean_ud_d_ratio_ffs
)

//------------------------------------------------------------------------------
// 1. Net Present Cost
//------------------------------------------------------------------------------

// namespace fc1 {
// auto of_cost(
//     const std::vector<double>& dvs,
//     const Problem& prob,
//     CachedMetrics& cm
// ) -> double;
// }

auto compute_capex(
    const std::vector<double>& dvs,
    const Problem& prob,
    CachedMetrics& cm
) -> double;

//------------------------------------------------------------------------------
// 2. Reliability
// 
// Originally not defined, most Anytown papers used a second constrasting 
// objective. The most common is "Todini's reliability index" which measures 
// power surplus available at the demand nodes. As this problem has an Extended 
// Period Simulation, we integrate this metric throughout the day.
// 
// Since we will optimise this problem with nsga2, which allows only constraints
// that are linear with the decision variables, we combine the constraints
// inside the second objective function.
// We can combine the constraints and objectives into a new metric in many ways,
// each of these "formulations" creates a different objective space to navigate.
//------------------------------------------------------------------------------

// The enum class switches this behaviour.
enum class ReliabilityObjectiveFunctionFormulation
{
    TodRelIdxCombined,
    TodRelIdxHierarchical,
    MecSurMetHierarchical,
    FireUndDemHierarchical
}; // enum class ReliabilityObjectiveFunctionFormulation

// // `TodRelIdxCombined` formulation of the `ReliabilityObjectiveFunctionFormulation`:
// // Integrate the Todini reliability Index over the EPS's results and combine it
// // with the pressure constraint.
// namespace fr1 {
// auto of_reliability(const WDS& anytown) -> double;
// } // namespace fr1 (`TodRelIdxCombined`)

// // `TodRelIdxHierarchical` formulation of the `ReliabilityObjectiveFunctionFormulation`
// // between 2 and 1 solutions that fails in the hydraulic simulations (raise EPANET warnings)
// // between 1 and 0 solutions that work, but violates the constratints (minimum pressure and max velocity)
// // Between 0 and -1 solutions that fully satisfy the constraints, uses `TodRelIdxBase`.
// namespace fr2 {
// auto _of_reliability(
//     const WDS& anytown,
//     const bevarmejo::sim::solvers::epanet::HydSimResults &res,
//     double max_velocity_m_per_s,
//     std::size_t discrete_steps_failed_solutions,
//     std::size_t discrete_steps_unsati_solutions
// ) -> double;
// } // namespace fr2 (`TodRelIdxHierarchical`)

// // `MecSurMetHierarchical` formulation of the `ReliabilityObjectiveFunctionFormulation`
// namespace fr3 {
// auto _of_reliability(
//     const WDS& eps_wds,
//     const bevarmejo::sim::solvers::epanet::HydSimResults& eps_res,
//     const double max_velocity_m_per_s,
//     const std::size_t discrete_steps_failed_solutions,
//     const std::size_t discrete_steps_unsati_solutions,
//     WDS& mrs_wds,
//     const sim::solvers::epanet::HydSimSettings& mr_sim_settings
// ) -> double;
// } // namespace fr3 (`MecSurMetHierarchical`)

// // `FireUndDemHierarchical` formulation of the `ReliabilityObjectiveFunctionFormulation`
// namespace fr4 {
// auto _of_reliability(
//     const bevarmejo::sim::solvers::epanet::HydSimResults &eps_sim_res,
//     const std::size_t discrete_steps_failed_solutions,
//     const WDS& anytown,
//     const double max_velocity_m_per_s,
//     const std::size_t discrete_steps_unsati_solutions,
//     WDS& ff_wds,
//     sim::solvers::epanet::HydSimSettings ff_sim_settings,
//     std::string ff_inp_filename,
//     std::string base_inp_filename
// ) -> double;
// } // namespace fr4 (`FireUndDemHierarchical`)

//==============================================================================
// Decision variables
//==============================================================================

//------------------------------------------------------------------------------
// Existing pipes
// 
// Possible interventions:
//  - do nothing,
//  - clean, or
//  - duplicate with a given diameter.
// 
// Notes:
// A different cost is associated to acting on pipes in the city centre or in 
// the residential area.
// Cleaning a pipe updates its Hazen-Williams coefficient.
// Duplicating installs a new pipe identical to the one layed down but with the 
// the HW coefficient of a new pipe.
//------------------------------------------------------------------------------

struct exi_pipe_option {
    double diameter_in;
    double cost_dup_city_per_ft;
    double cost_dup_resi_per_ft;
    double cost_clean_city_per_ft;
    double cost_clean_resi_per_ft;        
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(exi_pipe_option, diameter_in, cost_dup_city_per_ft, cost_dup_resi_per_ft, cost_clean_city_per_ft, cost_clean_resi_per_ft)

// The way that this decision variable is coded can vary.
// The "FarmaniEtAl2005" approach is the one described in the "Farmani et al., 2005" paper.
// The "Combined" one is how I would have define it to simplify the search space.
enum class ExistingPipesFormulation {
    FarmaniEtAl2005,
    Combined
}; // enum class ExistingPipesFormulation

// ExistingPipesFormulation: "FarmaniEtAl2005"
namespace fep1 {
constexpr std::size_t dv_size = 2;
constexpr std::array<bool,dv_size> dv_continous_mask{false, false};
constexpr std::size_t n_dvs_disc = dv_size;

auto bounds_exis_pipes(
    InputOrderedRegistryView<WDS::Pipe> exis_pipes,
    const std::vector<bevarmejo::anytown::exi_pipe_option> &ep_opts
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_exis_pipes(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::exi_pipe_option> &ep_opts,
    DVsCounters::counter& cleaned_pipes,
    DVsCounters::counter& duplicated_pipes
);
auto cost_exis_pipes(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::exi_pipe_option> &ep_opts
) -> double;
void reset_dv_exis_pipes(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::unordered_map<std::string, double> &old_HW_coeffs
);
} // fep1

// ExistingPipesFormulation: "Combined"
namespace fep2 {
constexpr std::size_t dv_size = 1;
constexpr std::array<bool,dv_size> dv_continous_mask{false};
constexpr std::size_t n_dvs_disc = dv_size;

auto bounds_exis_pipes(
    InputOrderedRegistryView<WDS::Pipe> exis_pipes,
    const std::vector<bevarmejo::anytown::exi_pipe_option> &ep_opts
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_exis_pipes(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::exi_pipe_option> &ep_opts,
    DVsCounters::counter& cleaned_pipes,
    DVsCounters::counter& duplicated_pipes
);
auto cost_exis_pipes(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::exi_pipe_option> &ep_opts
) -> double;
void reset_dv_exis_pipes(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::unordered_map<std::string, double> &old_HW_coeffs
);
} // fep2

//------------------------------------------------------------------------------
// New pipes
//
// Possible interventions:
//  - select diameter (mandatory)
// 
// Notes:
// Since this action is mandatory, unlike existing pipes duplication, these pipes
// are already laid down in the '.inp' file we are using, with a "non-existing-pipe"
// diameter of 0.0001 ft.
//------------------------------------------------------------------------------

struct new_pipe_option {
    double diameter_in;
    double cost_per_ft;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(new_pipe_option, diameter_in, cost_per_ft)

// NewPipesFormulation: "Default" only existing one
namespace fnp1 {
constexpr std::size_t dv_size = 1;
constexpr std::array<bool,dv_size> dv_continous_mask{false};
constexpr std::size_t n_dvs_disc = dv_size;
auto bounds_new_pipes(
    InputOrderedRegistryView<WDS::Pipe> new_pipes,
    const std::vector<bevarmejo::anytown::new_pipe_option> &np_opts
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_new_pipes(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::new_pipe_option> &np_opts,
    DVsCounters::counter& new_pipes
);
auto cost_new_pipes(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::new_pipe_option> &np_opts
) -> double;
void reset_dv_new_pipes(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
);
} // fnp1

//------------------------------------------------------------------------------
// Pumps
// 
// Possible interventions:
// - decide the 24-hour pattern of the pumping station with hourly resolution
//------------------------------------------------------------------------------

// Pump Group Operationd Decision Variable
namespace pgo_dv {
constexpr std::size_t size = bevarmejo::k_hours_per_day;
constexpr std::array<bool,size> is_continous_mask{
    false, false, false, false, false, false,
    false, false, false, false, false, false,
    false, false, false, false, false, false,
    false, false, false, false, false, false
};
constexpr std::size_t n_discrete_dv = size;
auto bounds_pumps(
    InputExcludingRegistryView<WDS::Pump> pumps
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_pumps(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
);
auto cost_energy_per_day(
    const WDS& anytown
) -> double;
void reset_dv_pumps(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
);
} // pgo_dv

//------------------------------------------------------------------------------
// New tanks
// 
// Possinle interventions:
// - Install up two tanks and their complete specifications
// 
// Notes:
// The tanks' riser length is fixed, which means that the node elevation plus
// this length gives you the tank bottom. However, it has not always been
// interepreted like this.

struct tank_option {
    double volume_gal;
    double cost;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(tank_option, volume_gal, cost)

// This decision variable can be coded in many ways...
enum class NewTanksFormulation {
    Simple,
    FarmaniEtAl2005,
    LocVolRisDiamH2DRatio // Location, Volume, Riser diameter, Height-to-Diameter Ratio
}; // enum class NewTanksFormulation

// NewTanksFormulation: "Simple"
namespace fnt1 {
constexpr std::size_t dv_size = 2;
constexpr std::array<bool,dv_size> dv_continous_mask{false, false};
constexpr std::size_t n_dvs_disc = dv_size;
auto bounds_tanks(
    InputOrderedRegistryView<WDS::Junction> tank_locs,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_tanks(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    DVsCounters::counter& new_tanks
);
auto cost_tanks(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options
) -> double;
void reset_dv_tanks(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
);
} // fnt1

// FarmaniEtAl2005
namespace fnt2 {
constexpr std::size_t dv_size = 6;
constexpr std::array<bool,dv_size> dv_continous_mask{false, false, true, true, true, true};
constexpr std::size_t n_dvs_disc = 2;
constexpr double tank_hmax_ub_m = 250*MperFT; // new tank maximum hydraulic head level upper boundary for optimisation
constexpr double tank_hmax_lb_m = 200*MperFT; // same but lower boundary
constexpr double tank_hmin_ub_m = 240*MperFT;
constexpr double tank_hmin_lb_m = 180*MperFT;
constexpr double tank_diam_ub_m = 100*MperFT; // new tank's diameter upper boundary for optimization
constexpr double tank_diam_lb_m = 25*MperFT; // new tank's diameter lower boundary for optimization
constexpr double tank_safetyl_ub_m = 25*MperFT; // new tank's safety level upper boundary for optimization
constexpr double tank_safetyl_lb_m = 0*MperFT; // new tank's safety level lower boundary for optimization

auto bounds_tanks(
    InputOrderedRegistryView<WDS::Junction> tank_locs,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipe_options
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_tanks(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options,
    DVsCounters::counter& new_tanks
);
auto cost_tanks(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options
) -> double;
void reset_dv_tanks(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
);
} // fnt2

// LocVolRisDiamH2DRatio
namespace fnt3 {
constexpr std::size_t dv_size = 4;
constexpr std::array<bool,dv_size> dv_continous_mask{false, false, false, false};
constexpr std::size_t n_dvs_disc = dv_size;
constexpr double h2d_ratio_min = 0.9;
constexpr double h2d_ratio_max = 1.5;
constexpr double hd2_ratio_step = 0.1;
constexpr int h2d_ratio_steps = (h2d_ratio_max-h2d_ratio_min)/hd2_ratio_step;

auto bounds_tanks(
    InputOrderedRegistryView<WDS::Junction> tank_locs,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipe_options
) -> std::pair<std::vector<double>, std::vector<double>>;
void apply_dv_tanks(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options,
    DVsCounters::counter& new_tanks
);
auto cost_tanks(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options
) -> double;
void reset_dv_tanks(
    WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
);
}

// Definition of all possible problem formulations, based on the individual parts formulations.
enum class Formulation {
    rehab_f1,
    mixed_f1,
    opertns_f1,
    twoph_f1,
    rehab_f2,
    mixed_f2,
    rehab_f3,
    mixed_f3,
    rehab_f4,
    mixed_f4,
    rehab_f5,
    mixed_f5,
    rehab_f6,
    mixed_f6, // same as anytown_systol25::hyd_rel (except order of dvs)
    opertns_f2,
    systol_hr, // SysTol's problem formulation with hydraulic reliability
    systol_mr, // SysTol's problem formulation with mechanical reliability
    systol_fr, // SysTol's problem formulation with firefighting reliability
    systol_ar // SysTol's problem formulation with all three reliabilities
}; // enum class Formulation

//==============================================================================
// JSON serializers
//==============================================================================

namespace io::json::detail {
std::pair<Json,std::string> static_params(const bevarmejo::anytown::Problem &prob);
Json dynamic_params(const bevarmejo::anytown::Problem &prob);
}

//=============================================================================
// Profiling
//==============================================================================
enum class FitnessPhases : std::size_t {
    ApplyDv,
    ComputeMetrics,
    ComputeFitness,
    ResetDv,
    Count_
};

//==============================================================================
// PROBLEM
//==============================================================================

class Problem : public WDSProblem {

private:
    using inherithed = WDSProblem;

//==============================================================================
// Constructors, special member functions, and construction helpers
//==============================================================================
public:
    Problem() = default;
    Problem(
        std::string_view a_formulation,
        const Json& settings,
        const bemeio::Paths& lookup_paths
    );
    Problem(const Problem& other) = default;
    Problem(Problem&& other) noexcept = default;
    Problem& operator=(const Problem& rhs) = default;
    Problem& operator=(Problem&& rhs) noexcept = default;
    ~Problem() = default;

private:
    void load_networks(const Json& settings, const bemeio::Paths& lookup_paths);
    void load_other_data(const Json& settings, const bemeio::Paths& lookup_paths);

//==============================================================================
// Pagmo problem interface
//==============================================================================

//------------------------------------------------------------------------------
// Optional
//------------------------------------------------------------------------------
public:
    // Number of objective functions
    std::vector<double>::size_type get_nobj() const;

    // Number of equality constraints
    std::vector<double>::size_type get_nec() const;

    // Number of INequality constraints
    std::vector<double>::size_type get_nic() const;

//------------------------------------------------------------------------------
// Mandatory
//------------------------------------------------------------------------------
public:
    // Implementation of the objective function.
    std::vector<double> fitness(const std::vector<double>& dvs) const;

    // Implementation of the box bounds.
    std::pair<std::vector<double>, std::vector<double>> get_bounds() const override;

//==============================================================================
// Anytown problem methods
protected:

//------------------------------------------------------------------------------
// Called in fitness()
    void _apply_dv(const std::vector<double>& dvs) const override;
    void _save_inps() const override;
    auto _compute_metrics(const std::vector<double>& dvs) const -> CachedMetrics;
    auto _compute_fitness(const CachedMetrics& cms) const -> std::vector<double>;
    void _reset_dv(const std::vector<double>& dvs) const override;

    // Helper to transform the decision variables from pagmo to beme format
    std::vector<bool> get_continuous_dvs_mask() const override;

//------------------------------------------------------------------------------
// Helpers
private:
    auto water_distribution_systems() const -> std::vector<std::shared_ptr<WDS>>;

//==============================================================================
// JSON serializers
private:
    friend void to_json(Json &j, const Problem &prob);
    friend void from_json(const Json &j, Problem &prob);
    friend void profiling_to_json(Json& j, const Problem &prob);

//^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
// Anytown problem data members for configurations
private:
    // Problem formulation, decides how the problem is configured.
    Formulation m_formulation;

//==============================================================================
// Objective functions
//==============================================================================

//------------------------------------------------------------------------------
// 1. Net Present Cost function doesn't have alternative formulations

    friend auto compute_capex(
        const std::vector<double> &dvs,
        const Problem& prob,
        CachedMetrics& cm
    ) -> double;
    // Fixed additional capital cost to add to the NPC (usually for operations-only problems)
    double m_additional_capital_cost;

//------------------------------------------------------------------------------
// 2. Reliability function
    ReliabilityObjectiveFunctionFormulation m_reliability_obj_func_formulation;
    // Value for the max pipe velocity constraint
    double m_max_velocity_m_per_s;
    // Controls in how many discrete steps is the objecive space of the 
    // Reliability function's formulation 2 divided for the failed solutions (2->1)
    std::size_t m_ds_failed_sols;
    // Controls in how many discrete steps is the objecive space of the 
    // Reliability function's formulation 2 divided for unsatisfied-constraints
    // solutions (1->0)
    std::size_t m_ds_unsati_sols;

//==============================================================================
// Decision variables
//==============================================================================

//------------------------------------------------------------------------------
// Design

    // Control whether the design decision variables must be optimised
    bool m_has_design; 

//------------------------------------------------------------------------------
// Existing pipes:

    ExistingPipesFormulation m_exi_pipes_formulation; // Formulation for the existing pipes dec. vars
    std::vector<bevarmejo::anytown::exi_pipe_option> m_exi_pipe_options; // Custom options for the existing pipes 
    // EPS baseline roughness, shared by all networks and used only for resets.
    std::unordered_map<std::string, double> m_old_HW_coeffs;

//------------------------------------------------------------------------------
// New pipes:

    // New Pipes don't have alternative formulations, but can have custom options:
    std::vector<bevarmejo::anytown::new_pipe_option> m_new_pipe_options;

//------------------------------------------------------------------------------
// New tanks:

    NewTanksFormulation m_new_tanks_formulation; // Formulation for the new tanks dec. vars
    std::vector<bevarmejo::anytown::tank_option> m_tank_options; // Custom options for the new tanks
    
//------------------------------------------------------------------------------
// Operations:

    // Control whether the operations must be optimised
    bool m_has_operations;

    // Operation decision variables formulations:

    // Pumps don't have alternative formulations

//------------------------------------------------------------------------------
// Special formulations
    // Formulation "two-loop", (or "twoph", "nested", ...) needs the following
    // data members:
    // Algorithm for the internal operation optimisation problem
    // pagmo::algorithm m_algo; 
    // Population to store candidate operations. It is mutable because it is 
    // necessary to invoke non-const functions on it, more precisely, setting a
    // new problem pointer every time the netwrok design changes.
    // mutable pagmo::population m_pop;

//------------------------------------------------------------------------------
// Extended period simulation:

    std::shared_ptr<bevarmejo::WaterDistributionSystem> m_wds_base_eps;
    std::string m_wds_base_eps_filename;
    sim::solvers::epanet::HydSimSettings m_eps_settings;

//------------------------------------------------------------------------------
// Mechanical reliability simulation:

    std::shared_ptr<bevarmejo::WaterDistributionSystem> m_wds_base_mrs;
    // Empty when MRS uses the EPS file with fallback simulation settings.
    std::string m_wds_base_mrs_filename;
    sim::solvers::epanet::HydSimSettings m_mrs_settings;

//------------------------------------------------------------------------------
// Firefighting simulations:

    std::shared_ptr<bevarmejo::WaterDistributionSystem> m_wds_base_ff;
    std::string m_wds_base_ff_filename;
    sim::solvers::epanet::HydSimSettings m_ffs_settings;

//------------------------------------------------------------------------------
// Profiling data members

    mutable std::array<
        bemeio::PhaseStats,
        static_cast<std::size_t>(FitnessPhases::Count_)
    > m_timings;
    mutable DVsCounters m_dvs_counters;

}; // class Problem

} // namespace anytown
} // namespace bevarmejo

#endif // BEMELIB_PROBLEMS_ANYTOWN_HPP