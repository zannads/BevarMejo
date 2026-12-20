#include <algorithm>
#include <iostream>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <pagmo/problem.hpp>
#include <pagmo/algorithms/nsga2.hpp>
#include <pagmo/algorithm.hpp>
#include <pagmo/population.hpp>
#include <pagmo/island.hpp>

#include "beme/utility/exceptions.hpp"
#include "beme/io/aliased_key.hpp"
#include "beme/io/fsys.hpp"
#include "beme/io/json.hpp"
#include "beme/io/labels.hpp"
#include "beme/io/streams.hpp"
namespace bemeio = bevarmejo::io;
#include "beme/constants.hpp"
#include "beme/econometric_functions.hpp"
#include "beme/hydraulic_functions.hpp"
#include "beme/evaluation/metrics/hydraulic_functions.hpp"

#include "beme/wds/water_distribution_system.hpp"
#include "beme/simulation/solvers/epanet/hydraulic.hpp"
#include "beme/problem/wds_problem.hpp"

#include "problems/anytown.hpp"

namespace bevarmejo {
namespace anytown {

namespace io::key {
static constexpr bemeio::AliasedKey eps_inp {"EPS inp"}; // "EPS inp"
static constexpr bemeio::AliasedKey eps_subnets {"EPS subnetworks"}; // "EPS subnetworks"
static constexpr bemeio::AliasedKey mrs_inp {"MRS inp"}; // "MRS inp"
static constexpr bemeio::AliasedKey ff_inp {"Fireflow inp"}; // "Fireflow inp"
static constexpr bemeio::AliasedKey exi_pipe_opts {"Existing pipe options"}; // "Existing pipe options"
static constexpr bemeio::AliasedKey new_pipe_opts {"New pipe options"}; // "New pipe options"
static constexpr bemeio::AliasedKey tank_opts {"Tank options"}; // "Tank options"
static constexpr bemeio::AliasedKey opers {"Pump group operations"}; // "Pump group operations"
static constexpr bemeio::AliasedKey max_vel{"Pipe max velocity"}; // "Pipe max velocity"
static constexpr bemeio::AliasedKey cap_cost{"Additional capital cost"}; // "Additional capital cost"
static constexpr bemeio::AliasedKey ds_fail_sols{"N ds failed sols"}; // "N ds failed sols"
static constexpr bemeio::AliasedKey ds_unsat_sols{"N ds unsati sols"}; // "N ds unsati sols" 
} // namespace key
// Values for the allowed formulations in the json file.
namespace io::value {
static const std::string rehab_f1 = "rehab::f1";
static const std::string mixed_f1 = "mixed::f1";
static const std::string opertns_f1 = "operations::f1";
static const std::string twoph_f1 = "twophases::f1";
static const std::string rehab_f2 = "rehab::f2";
static const std::string mixed_f2 = "mixed::f2";
static const std::string rehab_f3 = "rehab::f3";
static const std::string mixed_f3 = "mixed::f3";
static const std::string rehab_f4 = "rehab::f4";
static const std::string mixed_f4 = "mixed::f4";
static const std::string rehab_f5 = "rehab::f5";
static const std::string mixed_f5 = "mixed::f5";
static const std::string rehab_f6 = "rehab::f6";
static const std::string mixed_f6 = "mixed::f6";
static const std::string opertns_f2 = "operations::f2";
static const std::string systol_hr = "systol25::hyd_rel";
static const std::string systol_mr = "systol25::mec_rel";
static const std::string systol_fr = "systol25::fire_rel";
static const std::string systol_ar = "systol25::all_rel";
} // namespace io::value

// Extra information for the formulations.
namespace io::other {
static const std::string rehab_f1_exinfo =  "Anytown Rehabilitation Formulation 1\nOperations from input, pipes as in Farmani, Tanks as in Vamvakeridou-Lyroudia but discrete)\n";
static const std::string mixed_f1_exinfo =  "Anytown Mixed Formulation 1\nOperations as dv, pipes as in Farmani, Tanks as in Vamvakeridou-Lyroudia but discrete)\n";
static const std::string opertns_f1_exinfo = "Anytown Operations-only problem. Pure 24-h scheduling.\n";
static const std::string twoph_f1_exinfo = "Anytown Rehabilitation Formulation 1\nPipes as in Farmani, Tanks as in Vamvakeridou-Lyroudia but discrete, operations optimized internally)\n";
static const std::string rehab_f2_exinfo =  "Anytown Rehabilitation Formulation 2\nOperations from input, pipes as single dv, Tanks as in Vamvakeridou-Lyroudia (but discrete)\n";
static const std::string mixed_f2_exinfo =  "Anytown Mixed Formulation 2\nOperations as dv, pipes as single dv, Tanks as in Vamvakeridou-Lyroudia (but discrete)\n";
static const std::string rehab_f3_exinfo =  "Anytown Rehabilitation Formulation 3\nOperations from input, pipes as single dv, Tanks as before, of reliability formulation 2\n";
static const std::string mixed_f3_exinfo =  "Anytown Mixed Formulation 3\nOperations as dv, pipes as single dv, Tanks as before, of reliability formulation 2\n";
static const std::string rehab_f4_exinfo =  "Anytown Rehabilitation Formulation 4\nOperations from input, pipes as single dv, Tanks as before, of reliability formulation 3 (velocities)\n";
static const std::string mixed_f4_exinfo =  "Anytown Mixed Formulation 4\nOperations as dv, pipes as single dv, Tanks as before, of reliability formulation 3 (velocities)\n";
static const std::string rehab_f5_exinfo =  "Anytown Rehabilitation Formulation 5\nOperations from input, pipes as single dv, Tanks as Farmani, of reliability formulation 3 (velocities)\n";
static const std::string mixed_f5_exinfo =  "Anytown Mixed Formulation 5\nOperations as dv, pipes as single dv, Tanks as Farmani, of reliability formulation 3 (velocities)\n";
static const std::string rehab_f6_exinfo =  "Anytown Rehabilitation Formulation 6\nOperations from input, pipes as single dv, Tanks as LocVolRisDiamH2DRatio, of reliability formulation 3 (velocities)\n";
static const std::string mixed_f6_exinfo =  "Anytown Mixed Formulation 6\nOperations as dv, pipes as single dv, Tanks as LocVolRisDiamH2DRatio, of reliability formulation 3 (velocities)\n";
static const std::string opertns_f2_exinfo = "Anytown Operations-only problem. Pure 24-h scheduling. New objectives and cost as net present value.\n";
static const std::string systol_hr_exinfo = "Hydraulic Reliability and Operational Efficiency Perspective";
static const std::string systol_mr_exinfo = "Mechanical Reliability Perspective";
static const std::string systol_fr_exinfo = "Firefighting Reliability Perspective";
static const std::string systol_ar_exinfo = "All Reliability Perspectives";
} // namespace io::other

//==============================================================================
// Objective functions
//==============================================================================

//------------------------------------------------------------------------------
// 1. Net Present Cost
//------------------------------------------------------------------------------

auto compute_capex(
	const std::vector<double> &dvs,
	const Problem& prob,
	CachedMetrics& cm
) -> double {

    // Start counting from the user provided capital cost
	double capital_cost = prob.m_additional_capital_cost; 

	if( ! prob.m_has_design ) {
		return capital_cost;
	}

    auto curr_dv = dvs.begin();
    std::size_t subnet_size = 0;
    std::size_t gene_size = 0;
	double capex_comp = 0.0;

	// For each dv group I need to:
	// 1. get the gene size,
	// 2. apply the correct cost function
	// 3. move forwarde the curr_dv

//------------------------------------------------------------------------------
// Existing pipes:
	subnet_size = prob.m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name).size();
	switch (prob.m_exi_pipes_formulation) {
		case ExistingPipesFormulation::FarmaniEtAl2005:
			gene_size = fep1::dv_size*subnet_size;
			capex_comp = fep1::cost_exis_pipes(
				*(prob.m_wds_base_eps),
				curr_dv,
				curr_dv+gene_size,
				prob.m_exi_pipe_options
			);
			break;
		case ExistingPipesFormulation::Combined:
			gene_size = fep2::dv_size*subnet_size;
			capex_comp = fep2::cost_exis_pipes(
				*(prob.m_wds_base_eps),
				curr_dv,
				curr_dv+gene_size,
				prob.m_exi_pipe_options
			);
			break;
		default:
			beme_throw(std::logic_error, "Unhandled existing pipes formulation.",
				"Implement it.!"
			);
	}

	cm.capex_existing_pipes = capex_comp;
	capital_cost += capex_comp;
	curr_dv += gene_size;

//------------------------------------------------------------------------------
// New pipes:
	subnet_size = prob.m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name).size();
	gene_size = fnp1::dv_size*subnet_size;
	capex_comp = fnp1::cost_new_pipes(
		*(prob.m_wds_base_eps),
		curr_dv,
		curr_dv+gene_size,
		prob.m_new_pipe_options
	);

	cm.capex_new_pipes = capex_comp;
	capital_cost += capex_comp;
	curr_dv += gene_size;

//------------------------------------------------------------------------------
// New tanks:
	switch (prob.m_new_tanks_formulation) {
		case NewTanksFormulation::Simple:
			gene_size = fnt1::dv_size*max_n_installable_tanks;
			capex_comp = fnt1::cost_tanks(
				*(prob.m_wds_base_eps),
				curr_dv,
				curr_dv+gene_size,
				prob.m_tank_options,
				prob.m_new_pipe_options
			);
			break;
		case NewTanksFormulation::FarmaniEtAl2005:
			gene_size = fnt2::dv_size *max_n_installable_tanks;
			capex_comp = fnt2::cost_tanks(
				*(prob.m_wds_base_eps),
				curr_dv,
				curr_dv+gene_size,
				prob.m_tank_options,
				prob.m_new_pipe_options
			);
			break;
		case NewTanksFormulation::LocVolRisDiamH2DRatio:
			gene_size = fnt3::dv_size *max_n_installable_tanks;
			capex_comp = fnt3::cost_tanks(
				*(prob.m_wds_base_eps),
				curr_dv,
				curr_dv+gene_size,
				prob.m_tank_options,
				prob.m_new_pipe_options
			);
			break;
		default:
			beme_throw(std::logic_error, "Unhandled new tanks formulation.",
				"Implement it.!"
			);
	}

	cm.capex_new_tanks = capex_comp;
	capital_cost += capex_comp;
	curr_dv += gene_size;

	return capital_cost;
} // compute_capex


// auto fc1::of_cost(
// 	const std::vector<double> &dvs,
// 	const Problem& prob,
// 	CachedMetrics& cm
// ) -> double {

//     // Start counting from the user provided capital cost
// 	double capital_cost = prob.m_additional_capital_cost; 

//     auto curr_dv = dvs.begin();
//     std::size_t subnet_size = 0;
//     std::size_t gene_size = 0;

// 	if (prob.m_has_design) {
// 		// For each dv group I need to:
// 		// 1. get the gene size,
// 		// 2. apply the correct cost function
// 		// 3. move forwarde the curr_dv
        
// //------------------------------------------------------------------------------
// // Existing pipes:
//         subnet_size = prob.m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name).size();
// 		switch (prob.m_exi_pipes_formulation) {
// 			case ExistingPipesFormulation::FarmaniEtAl2005:
// 				gene_size = fep1::dv_size*subnet_size;
// 				capital_cost += fep1::cost_exis_pipes(
// 					*(prob.m_wds_base_eps),
// 					curr_dv,
// 					curr_dv+gene_size,
// 					prob.m_exi_pipe_options
// 				);
// 				break;
// 			case ExistingPipesFormulation::Combined:
// 				gene_size = fep2::dv_size*subnet_size;
// 				capital_cost += fep2::cost_exis_pipes(
// 					*(prob.m_wds_base_eps),
// 					curr_dv,
// 					curr_dv+gene_size,
// 					prob.m_exi_pipe_options
// 				);
// 				break;
// 			default:
//                 beme_throw(std::logic_error, "Unhandled existing pipes formulation.",
// 					"Implement it.!"
// 				);
// 		}
// 		curr_dv += gene_size;

// //------------------------------------------------------------------------------
// // New pipes:
// 		subnet_size = prob.m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name).size();
// 		gene_size = fnp1::dv_size*subnet_size;
// 		capital_cost += fnp1::cost_new_pipes(
// 			*(prob.m_wds_base_eps),
// 			curr_dv,
// 			curr_dv+gene_size,
// 			prob.m_new_pipe_options
// 		);
// 		curr_dv += gene_size;

// //------------------------------------------------------------------------------
// // New tanks:
// 		switch (prob.m_new_tanks_formulation) {
// 			case NewTanksFormulation::Simple:
// 				gene_size = fnt1::dv_size*max_n_installable_tanks;
// 				capital_cost += fnt1::cost_tanks(
// 					*(prob.m_wds_base_eps),
// 					curr_dv,
// 					curr_dv+gene_size,
// 					prob.m_tank_options,
// 					prob.m_new_pipe_options
// 				);
// 				break;
// 			case NewTanksFormulation::FarmaniEtAl2005:
// 				gene_size = fnt2::dv_size *max_n_installable_tanks;
// 				capital_cost += fnt2::cost_tanks(
// 					*(prob.m_wds_base_eps),
// 					curr_dv,
// 					curr_dv+gene_size,
// 					prob.m_tank_options,
// 					prob.m_new_pipe_options
// 				);
// 				break;
// 			case NewTanksFormulation::LocVolRisDiamH2DRatio:
// 				gene_size = fnt3::dv_size *max_n_installable_tanks;
// 				capital_cost += fnt3::cost_tanks(
// 					*(prob.m_wds_base_eps),
// 					curr_dv,
// 					curr_dv+gene_size,
// 					prob.m_tank_options,
// 					prob.m_new_pipe_options
// 				);
// 				break;
// 			default:
// 				beme_throw(std::logic_error, "Unhandled new tanks formulation.",
// 					"Implement it.!"
// 				);
// 		}
// 		curr_dv += gene_size;
//     } // if has_design

// //------------------------------------------------------------------------------
// // Operations:
// 	if (prob.m_has_operations) {
// 		gene_size = pgo_dv::size;
// 		// No cost function here we will take energy later independenlty of the 
// 		// fact that there is a dv or not
// 		curr_dv += gene_size;
// 	}
	
// 	double energy_cost_per_day = pgo_dv::cost_energy_per_day(*(prob.m_wds_base_eps));
// 	double yearly_energy_cost = energy_cost_per_day * bevarmejo::k_days_ina_year;
// 	double discount_rate = anytown::discount_rate;
// 	double amortization_years = anytown::amortization_years;
// 	if (prob.m_formulation == Formulation::opertns_f1) {
// 		// This formulation is the only one that was returning the cost per day instead
// 		// of the net present cost. This is equivalent to r = 0.0 1 year, and using the day value.
// 		yearly_energy_cost = energy_cost_per_day;
// 		discount_rate = 0.0;
// 		amortization_years = 1.0;
// 	}

// 	cm.capital_cost = capital_cost;
// 	cm.energy_cost_per_day = energy_cost_per_day;

// 	// since this function is named "cost", I return the opposite of the money I have to pay so it is positive as the word implies
// 	return 
// } // Problem::cost

//------------------------------------------------------------------------------
// 2. Reliability
//------------------------------------------------------------------------------

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ReliabilityObjectiveFunctionFormulation: "TodRelIdxBase"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••

auto mean_todini_resilience_index(
    const WDS& anytown,
    const double min_pressure_m
) -> double {
    const auto ir_daily = resilience_index_from_min_pressure(
        anytown,
        min_pressure_m
    );

	if (ir_daily.back().first == 0) {
        return ir_daily.value();
    }
    
    return  ir_daily.integrate_forward() / ir_daily.back().first;
}

auto mean_pressure_deficit(
	const WDS& a_wds,
    const double min_pressure_m
) -> double {
	const auto normdeficit_daily = pressure_deficiency(
        a_wds,
        min_pressure_m,
        /*relative=*/ true
    );
    const auto pressure_violation = normdeficit_daily.back().first == 0 ? 
        normdeficit_daily.value() : normdeficit_daily.integrate_forward() / normdeficit_daily.back().first;

	return pressure_violation;
}

namespace fr1 {
auto of_reliability(
	const double mean_tod_rel_idx_eps,
	const double norm_mean_pressure_def_eps
) -> double {

	// I want to maximize the resilience index
	double value = - mean_tod_rel_idx_eps;

	// ---------------------------------------------------
	// Constraints 
	// Ir goes from 0 to -1, and the algo tries to minimize going towards -1.
	// The constraint are here to reduce this effect. However, if reliability is 0, it means that the pressure constraint
	// is not satisfied and I still want to pass this info to the opt algo in some way. So if the reliability is 0, I 
	// pass the absolute value of the pressure deficit, which is positve, so the worse is the pressure deficit, the worse 
	// the objective. I don't even add the tanks because it is the least of my problems.
	// When there is a little bit of reliability, the pressure constraint can be normalized so I get a value from 0 to inf
	// and that is 1 when the pressure at the node is exactly zero. So if I multiply the reliability by 1 minus the 
	// normalized pressure deficit, I get a value that is the reliability when I satisfy the constraint, reduced by 
	// a little bit when some nodes have a pressurede deficit, and it even changes sign when the pressure deficit is
	// large (pdef > 1 i.e. p < 0). However, if the reliability is bigger than zero, i.e., the solution run correctly
	// also the mean_norm_daily_deficit is between 0 and 1 and it works perfectly as a weight.

	if (value >= 0.0) { // I consider invalid solutions (0.0) and solutions with negative reliability ???
		// reset reliability, forget about this
		// value = 0.0;
		// const auto normdeficit_daily = pressure_deficiency(anytown, bevarmejo::anytown::min_pressure_psi*MperFT/PSIperFT, /*relative=*/ true);
		// // just accumulate through the day, no need to average it out
		// for (const auto& [t, deficit] : normdeficit_daily) {
		// 	value += deficit;
		// }
		value = norm_mean_pressure_def_eps * (24 * 60 * 60 );
	}
	else {
		// const auto normdeficit_daily = pressure_deficiency(anytown, bevarmejo::anytown::min_pressure_psi*MperFT/PSIperFT, /*relative=*/ true);
		// t_prec = 0;
		// double pdef_prec = 0.0;
		// double mean_norm_daily_deficit = 0.0;
		// for (const auto& [t, deficit] : normdeficit_daily) {
		// 	mean_norm_daily_deficit += pdef_prec*(t - t_prec); // same as energy I need a "forward" weighted sum
		// 	t_prec = t;
		// 	pdef_prec = deficit;
		// }
		// t_total = t_prec; 
		// mean_norm_daily_deficit /= t_total;
		// // cum daily deficit is positive when the pressure is below the minimum, so minimize it means getting it to zero 
		// value *= (1-mean_norm_daily_deficit); // Ideally this is 0.0 when I satisfy the minimum pressure constraint

		/*if (mean_norm_daily_deficit < 1.0 ) {
			// Tanks constraint
			double tank_cnstr = tanks_operational_levels_use(m_anytown->tanks());
			fitv[1] *= (1-tank_cnstr); // tank constraint is 0.0 when I satisfy the tank constraints, and since it is between 0 and 1 I can use it as a weight.
		}*/

		value *= ( 1 - norm_mean_pressure_def_eps );
	}

	return value;
}
} // namespace fr1
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ReliabilityObjectiveFunctionFormulation: "TodRelIdxCombined"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
//bevarmejo::anytown::min_pressure_psi*MperFT/PSIperFT
auto share_unsuccessful_steps(
    const sim::solvers::epanet::HydSimResults& a_hsim_res
) -> double {
    const auto n_steps = a_hsim_res.size();
    const auto n_correct_steps = std::count(
        a_hsim_res.values().begin(),
        a_hsim_res.values().end(),
        0
    );

    if (n_correct_steps == n_steps) {
        return 0.0;
    }

    // Some steps failed, return the share.
	double n_failed_steps = n_steps - n_correct_steps;
    return n_failed_steps / (double)n_steps;
}

auto discretise(
	const double cvalue,
	const std::size_t discrete_steps_failed_solutions
) -> double {
    // Discretisation is off, just return it
    if (discrete_steps_failed_solutions == 0) {
        return cvalue;
    }

    // Discretise in n steps
    const double step = 1.0 / discrete_steps_failed_solutions;

    // Find which discrete step this continuous value falls into
    // We use ceiling to ensure values > (1 + k*step_size) map to the next
    // higher discrete level
    const int dstep = std::ceil(cvalue / step);

    // Clamp to valid range [1, discrete_steps_failed_solutions] and convert back to [1, 2] range
    const int clamped_step = std::max(1, std::min(dstep, (int)discrete_steps_failed_solutions));

    return (double)clamped_step / (double)discrete_steps_failed_solutions;
    
} // discretise

auto max_velocity_violation(
	const WDS& a_wds,
	const double max_velocity_m_per_s
) -> double {
	
	double observed_max_velocity = 0.0;
    for (const auto& [id, pipe] : a_wds.pipes())
    {
        for (const auto& vel : pipe.velocity().values())
        {
            if (vel > observed_max_velocity)
            {
                observed_max_velocity = vel;
            }
        }
    }
    double velocity_violation = (observed_max_velocity <= max_velocity_m_per_s) ?
        0.0 : (observed_max_velocity - max_velocity_m_per_s) / max_velocity_m_per_s;

	return velocity_violation;
}

// auto _hierarchical_part_b(
//     const WDS& anytown,
//     const double min_pressure_m,
//     const double max_velocity_m_per_s,
//     const std::size_t discrete_steps_unsati_solutions
// ) -> double {
    
// 	const auto pressure_violation = mean_pressure_deficit(
// 		anytown,
// 		min_pressure_m
// 	);
// 	const auto velocity_violation = worst_velocity_violation(
// 		anytown,
// 		max_velocity_m_per_s
// 	);

//     // We must do the average of the violations because we want it to be at 0 when both are at 0.
//     auto total_violation = (pressure_violation+velocity_violation) / 2.0;


//     return total_violation;
// } // _hierarchical_part_b

// auto _hierarchical(
//     const sim::solvers::epanet::HydSimResults& eps_sim_res,
//     const std::size_t discrete_steps_failed_solutions,
//     const WDS& anytown,
//     const double min_pressure_m,
//     const double max_velocity_m_per_s,
//     const std::size_t discrete_steps_unsati_solutions
// ) -> double {

//     auto value = share_unsuccessful_steps(
//         eps_sim_res,
//         discrete_steps_failed_solutions
//     );
    
//     if (value > 0.0) {
//         return 1.0 + value;
//     }

//     value = _hierarchical_part_b(
//         anytown,
//         min_pressure_m,
//         max_velocity_m_per_s,
//         discrete_steps_unsati_solutions
//     );

//     return value;
// } // _hierarchical

// auto fr1::_of_reliability(
// 	const WDS &anytown
// ) -> double
// {

// 	double value = 0.0;

// 	// Resilience index 
// 	const auto ir_daily = resilience_index_from_min_pressure(anytown, bevarmejo::anytown::min_pressure_psi*MperFT/PSIperFT);
	
// 	unsigned long t_prec = 0;
// 	double ir_prec = 0.0;
// 	for (const auto& [t, ir] : ir_daily) {
// 		value += ir_prec*(t - t_prec); // same as energy I need a "forward" weighted sum
// 		t_prec = t;
// 		ir_prec = ir;
// 	}
// 	auto& t_total = t_prec; // at the end of the loop t_prec is the last time step
// 	value /= t_total;
// 	value = -value; // I want to maximize the resilience index

// 	// ---------------------------------------------------
// 	// Constraints 
// 	// Ir goes from 0 to -1, and the algo tries to minimize going towards -1.
// 	// The constraint are here to reduce this effect. However, if reliability is 0, it means that the pressure constraint
// 	// is not satisfied and I still want to pass this info to the opt algo in some way. So if the reliability is 0, I 
// 	// pass the absolute value of the pressure deficit, which is positve, so the worse is the pressure deficit, the worse 
// 	// the objective. I don't even add the tanks because it is the least of my problems.
// 	// When there is a little bit of reliability, the pressure constraint can be normalized so I get a value from 0 to inf
// 	// and that is 1 when the pressure at the node is exactly zero. So if I multiply the reliability by 1 minus the 
// 	// normalized pressure deficit, I get a value that is the reliability when I satisfy the constraint, reduced by 
// 	// a little bit when some nodes have a pressurede deficit, and it even changes sign when the pressure deficit is
// 	// large (pdef > 1 i.e. p < 0). However, if the reliability is bigger than zero, i.e., the solution run correctly
// 	// also the mean_norm_daily_deficit is between 0 and 1 and it works perfectly as a weight.

// 	if (value >= 0.0) { // I consider invalid solutions (0.0) and solutions with negative reliability ???
// 		// reset reliability, forget about this
// 		value = 0.0;
// 		const auto normdeficit_daily = pressure_deficiency(anytown, bevarmejo::anytown::min_pressure_psi*MperFT/PSIperFT, /*relative=*/ true);
// 		// just accumulate through the day, no need to average it out
// 		for (const auto& [t, deficit] : normdeficit_daily) {
// 			value += deficit;
// 		}
// 	}
// 	else {
// 		const auto normdeficit_daily = pressure_deficiency(anytown, bevarmejo::anytown::min_pressure_psi*MperFT/PSIperFT, /*relative=*/ true);
// 		t_prec = 0;
// 		double pdef_prec = 0.0;
// 		double mean_norm_daily_deficit = 0.0;
// 		for (const auto& [t, deficit] : normdeficit_daily) {
// 			mean_norm_daily_deficit += pdef_prec*(t - t_prec); // same as energy I need a "forward" weighted sum
// 			t_prec = t;
// 			pdef_prec = deficit;
// 		}
// 		t_total = t_prec; 
// 		mean_norm_daily_deficit /= t_total;
// 		// cum daily deficit is positive when the pressure is below the minimum, so minimize it means getting it to zero 
// 		value *= (1-mean_norm_daily_deficit); // Ideally this is 0.0 when I satisfy the minimum pressure constraint

// 		/*if (mean_norm_daily_deficit < 1.0 ) {
// 			// Tanks constraint
// 			double tank_cnstr = tanks_operational_levels_use(m_anytown->tanks());
// 			fitv[1] *= (1-tank_cnstr); // tank constraint is 0.0 when I satisfy the tank constraints, and since it is between 0 and 1 I can use it as a weight.
// 		}*/
// 	}

// 	return value;
// }

auto hierarchical_impl(
	const double share_unsuccess_steps_eps,
	const std::size_t discrete_parts_unsuccess_eps,
	const double norm_mean_pressure_def_eps,
	const double norm_max_velocity_dev_eps,
	const std::size_t discrete_parts_unsati_eps
) -> double {

	if( share_unsuccess_steps_eps > 0.0 ) {
		return 1.0 + discretise(
			share_unsuccess_steps_eps,
			discrete_parts_unsuccess_eps
		);
	}

	auto value = (norm_mean_pressure_def_eps + norm_max_velocity_dev_eps) / 2.0;
	
	if( value > 0.0 ) {
		return discretise(
			value,
			discrete_parts_unsati_eps
		);
	}

	return value;
}

namespace fr2 {
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ReliabilityObjectiveFunctionFormulation: `TodRelIdxHierarchical`
//
// It is divided in 3 parts:
//  - A : [2 -> 1]
//    Unfeasible solutions in the EPS: share of unfeasible timesteps.
//       `discrete_parts_failed_solutions` controls the discretisation of the
//       objective space (0 turns it off).
// - B: [1 -> 0]
//    Feasible solutions in the EPS: EPS constraint violations:
//      - total normalized pressure deficit
//      - max velocity normalized deviation
//       `discrete_parts_unsati_solutions` controls the discretisation of the
//       objective space (0 turns it off).
//  - C: [0 -> -1]
//    Opposite of Mean Todini Reliability index of the EPS.
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
auto of_reliability(
	const double share_unsuccess_steps_eps,
	const std::size_t discrete_parts_unsuccess_eps,
	const double norm_mean_pressure_def_eps,
	const double norm_max_velocity_dev_eps,
	const std::size_t discrete_parts_unsati_eps,
	const double mean_tod_rel_idx_eps
) -> double {

	auto value = hierarchical_impl(
		share_unsuccess_steps_eps,
		discrete_parts_unsuccess_eps,
		norm_mean_pressure_def_eps,
		norm_max_velocity_dev_eps,
		discrete_parts_unsati_eps
	);

	if( value > 0.0 ) {
		return value;
	}

	return - mean_tod_rel_idx_eps;
}
} // namespace fr2

auto mean_mre(
    const WDS& a_wds,
    const sim::solvers::epanet::HydSimResults &a_mrs_res
) -> double {

    // If simulation failed or raised some warnings, hard pass
    if (!sim::solvers::epanet::is_successful(a_mrs_res)) {
        return 0.0;
    }

    const auto mre = eval::metrics::PaezFilion::mechanical_reliability_estimator(
        a_wds
    );

    if (mre.back().first == 0) {
        return mre.value();
    }

    return mre.integrate_forward() / mre.back().first;
}

namespace fr3 {
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ReliabilityObjectiveFunctionFormulation: `MecSurMetHierarchical`
//
// It is divided in 3 parts:
//  - A : [2 -> 1]
//    Unfeasible solutions in the EPS: share of unfeasible timesteps.
//       `discrete_parts_failed_solutions` controls the discretisation of the
//       objective space (0 turns it off).
// - B: [1 -> 0]
//    Feasible solutions in the EPS: EPS constraint violations:
//      - total normalized pressure deficit
//      - max velocity normalized deviation
//       `discrete_parts_unsati_solutions` controls the discretisation of the
//       objective space (0 turns it off).
//  - C: [0 -> -1]
//    Opposite of Mean Mechanical Reliability Estimator (MRE) of the Mechanical 
//    Reliability Simulation (MRS).
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
auto of_reliability(
	const double share_unsuccess_steps_eps,
	const std::size_t discrete_parts_unsuccess_eps,
	const double norm_mean_pressure_def_eps,
	const double norm_max_velocity_dev_eps,
	const std::size_t discrete_parts_unsati_eps,
	const double share_unsuccess_steps_mrs,
	const double mean_mre_mrs
) -> double {

	auto value = hierarchical_impl(
		share_unsuccess_steps_eps,
		discrete_parts_unsuccess_eps,
		norm_mean_pressure_def_eps,
		norm_max_velocity_dev_eps,
		discrete_parts_unsati_eps
	);

	if( value > 0.0 ) {
		return value;
	}

	if( share_unsuccess_steps_mrs > 0.0 ) {
		return 0.0;
	}

	return - mean_mre_mrs;
}
} // namespace fr3

auto apply_fireflow_scenario(
	WDS& a_wds,
	const JunctionFireFlow& a_ff_test
) -> void {
	// Let's find where to apply it. We also assume that every Anytown node 
	// has 1 demand only (let's check to make sure we don't mess it up).
	// This will also help us in removing the demand after the simulation.
	auto ph = a_wds.ph();
	auto& junc = a_wds.junction(std::string(a_ff_test.junction_name));
	assert(junc.demands().size() == 1);
	assert([&]() -> bool {
		int n_demands = 0;
		int errorcode = EN_getnumdemands(ph, junc.EN_index(), &n_demands);
		return errorcode == 0 && n_demands == 1;  // Success code AND exactly one demand
	}());

	int errorcode = EN_adddemand(ph, junc.EN_index(),
		a_ff_test.flow_gpm, "", "beme_fireflow"
	);
}

auto reset_fireflow_scenario(
	WDS& a_wds,
	const JunctionFireFlow& a_ff_test
) -> void {

	auto ph = a_wds.ph();
	auto& junc = a_wds.junction(std::string(a_ff_test.junction_name));

	assert([&]() -> bool {
		int dem_idx = 0;
		int errorcode = EN_getdemandindex(ph, junc.EN_index(), "beme_fireflow", &dem_idx);
		return errorcode == 0 && dem_idx == 2;
	}());
	int errorcode = EN_deletedemand(ph, junc.EN_index(), 2);
	assert(errorcode <= 100);
}

auto mean_cons_dem_ratio(
	CachedMetrics::values_ffs unsuccess_shares,
	CachedMetrics::values_ffs consumptions,
	CachedMetrics::values_ffs demands
) -> double {
	double value = 0.0;

	// We are assuming equal probability for each scenario as Anytown doesn't 
    // provide this data.
    constexpr double pi = 1.0/anytown::fireflow_test_values.size();

	for (auto i = 0; i < fireflow_test_values.size(); ++i) {
		if( unsuccess_shares[i] > 0.0)
			continue;

		value += pi * consumptions[i] / demands[i];
	}

	return value;
}

namespace fr4 {
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ReliabilityObjectiveFunctionFormulation: `FireUndDemHierarchical`
//
// It is divided in 3 parts:
//  - A : [2 -> 1]
//    Unfeasible solutions in the EPS: share of unfeasible timesteps.
//       `discrete_parts_failed_solutions` controls the discretisation of the
//       objective space (0 turns it off).
// - B: [1 -> 0]
//    Feasible solutions in the EPS: EPS constraint violations:
//      - total normalized pressure deficit
//      - max velocity normalized deviation
//       `discrete_parts_unsati_solutions` controls the discretisation of the
//       objective space (0 turns it off).
//  - C: [0 -> -1]
//    Opposite of the Mean of ratio between the network's total Delivered Demand
//    (Sum of user's consumptions) and the network's total Demand.
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
auto of_reliability(
	const double share_unsuccess_steps_eps,
	const std::size_t discrete_parts_unsuccess_eps,
	const double norm_mean_pressure_def_eps,
	const double norm_max_velocity_dev_eps,
	const std::size_t discrete_parts_unsati_eps,
	const CachedMetrics::values_ffs& share_unsuccess_steps_ffs,
	const CachedMetrics::values_ffs& total_w_consumption_ffs,
	const CachedMetrics::values_ffs& total_w_demand_ffs
) -> double {

	auto value = hierarchical_impl(
		share_unsuccess_steps_eps,
		discrete_parts_unsuccess_eps,
		norm_mean_pressure_def_eps,
		norm_max_velocity_dev_eps,
		discrete_parts_unsati_eps
	);

	if( value > 0.0 ) {
		return value;
	}

	value = mean_cons_dem_ratio(
		share_unsuccess_steps_ffs,
		total_w_consumption_ffs,
		total_w_demand_ffs
	);
	
	return - value;
}
} // namespace fr4

// auto fr2::_of_reliability(
// 	const WDS& anytown,
// 	const bevarmejo::sim::solvers::epanet::HydSimResults& res,
// 	double max_velocity_m_per_s,
//     std::size_t discrete_steps_failed_solutions,
//     std::size_t discrete_steps_unsati_solutions
// ) -> double
// {
// 	const auto value = _hierarchical(
//         res,
//         discrete_steps_failed_solutions,
//         anytown,
//         anytown::min_pressure_psi*MperFT/PSIperFT,
//         max_velocity_m_per_s,
//         discrete_steps_unsati_solutions
//     );

//     if (value > 0.0) {
//         return value;
//     }

//     return - mean_todini_resilience_index(
//         anytown,
//         anytown::min_pressure_psi*MperFT/PSIperFT
//     );
// }

// auto fr3::_of_reliability(
//     const WDS& eps_wds,
//     const bevarmejo::sim::solvers::epanet::HydSimResults &eps_res,
//     const double max_velocity_m_per_s,
//     const std::size_t discrete_steps_failed_solutions,
//     const std::size_t discrete_steps_unsati_solutions,
// 	WDS& mrs_wds,
// 	const sim::solvers::epanet::HydSimSettings& mr_sim_settings
// ) -> double {
//     const auto value = _hierarchical(
//         eps_res,
//         discrete_steps_failed_solutions,
//         eps_wds,
//         anytown::min_pressure_psi*MperFT/PSIperFT,
//         max_velocity_m_per_s,
//         discrete_steps_unsati_solutions
//     );

//     if (value > 0.0) {
//         return value;
//     }

// 	const auto mr_sim_res = sim::solvers::epanet::solve_hydraulics(
// 		mrs_wds,
// 		mr_sim_settings
// 	);

//     return - mean_mre(mrs_wds, mr_sim_res);
// }

// auto mean_fireflow_undelivered_demand(
//     WDS& a_ff_anytown,
//     sim::solvers::epanet::HydSimSettings a_ff_sim_settings,
//     std::string a_ff_inp_filename,
//     std::string a_base_inp_filename
// ) -> double {
    
//     // We calculate the firefighting reliability as the expected value of the 
//     // ratio of supply over demand. For each scenario, we calculate the 
//     // aggregated values of supply i.e. integrate demand and supply over time.
    
//     // We are assuming equal probability for each scenario as Anytown doesn't 
//     // provide this data.
//     constexpr double pi = 1.0/anytown::fireflow_test_values.size();
    
//     // Because of these assumptions, we can calculate it in real time...
//     // Let's note that if a simulation fails, we regard the entire simulation 
//     // as failed to not make the EA exploit weird behaviours that could emerge.
//     double ff_rel = 0.0;
    
//     unsigned int ff_test_idx = 0;
//     for (const auto& ff_test : anytown::fireflow_test_values)
//     {
//         // 1. Apply the additional demand;
//         // 2. simulate;
//         // 3. extract the values of total supply and demand, add the 
//         //    contribution to the reliability;
//         // 4. remove the additional demand.

//         // Let's find where to apply it. We also assume that every Anytown node 
//         // has 1 demand only (let's check to make sure we don't mess it up).
//         // This will also help us in removing the demand after the simulation.
//         auto ph = a_ff_anytown.ph();
//         auto& junc = a_ff_anytown.junction(std::string(ff_test.junction_name));
//         assert(junc.demands().size() == 1);
//         assert([&]() -> bool {
//             int n_demands = 0;
//             int errorcode = EN_getnumdemands(ph, junc.EN_index(), &n_demands);
//             return errorcode == 0 && n_demands == 1;  // Success code AND exactly one demand
//         }());

//         // Add a constand demand equal to the required fire flow.
//         // I don't have the interface to add the demand to my class yet.
//         int errorcode = EN_adddemand(ph, junc.EN_index(),
//             ff_test.flow_gpm, "", "beme_fireflow");

//         // 2. --------------------
//         const auto results = sim::solvers::epanet::solve_hydraulics(
//             a_ff_anytown,
//             a_ff_sim_settings
//         );
//         if (!a_base_inp_filename.empty()) {
//             auto orig_filename_stem = fsys::path(a_ff_inp_filename).stem().string();
		
// 	        auto out_file = fsys::current_path()/fsys::path(
//                 a_base_inp_filename + 
//                 bemeio::other::sep_beme_filenames +
//                 orig_filename_stem +
//                 bemeio::other::sep_beme_filenames +
//                 "FF-" + std::string(ff_test.junction_name) + 
//                 bemeio::other::sep_beme_filenames +
//                 "0" +
//                 bemeio::other::ext_inp
//             );

//             int errco = EN_saveinpfile(a_ff_anytown.ph(), out_file.string().c_str());
//             assert(errco <= 100);

//             bevarmejo::io::stream_out(std::cout,
//                 "EPANET '.inp' file saved in: ",
//                 out_file.string(),
//                 "\n"
//             );
//         }
        
//         // 3. --------------------
//         // Extract the values, but only if it was actually fully feasible. Otherwise, highest penalty (aka + 0, aka do nothing)
//         // It should not happen because it is PDA, but anyway...
//         if (sim::solvers::epanet::is_successful(results))
//         {
//             auto total_d = eval::metrics::total_water_demand(a_ff_anytown);
//             auto total_c= eval::metrics::total_water_consumption(a_ff_anytown);

//             ff_rel += pi*total_c.integrate_forward()/total_d.integrate_forward();
//         }

//         // 4. -------------------
//         // We just make sure in debug mode that it always adds it as the second one...
//         assert([&]() -> bool {
//             int dem_idx = 0;
//             int errorcode = EN_getdemandindex(ph, junc.EN_index(), "beme_fireflow", &dem_idx);
//             return errorcode == 0 && dem_idx == 2;
//         }());
//         errorcode = EN_deletedemand(ph, junc.EN_index(), 2);
//         assert(errorcode <= 100);
//     }

//     return ff_rel;
// }

// auto fr4::_of_reliability(
//     const bevarmejo::sim::solvers::epanet::HydSimResults &eps_sim_res,
//     const std::size_t discrete_steps_failed_solutions,
//     const WDS& anytown,
//     const double max_velocity_m_per_s,
//     const std::size_t discrete_steps_unsati_solutions,
//     WDS& ff_wds,
//     sim::solvers::epanet::HydSimSettings ff_sim_settings,
//     std::string ff_inp_filename,
//     std::string base_inp_filename
// ) -> double {
//     const auto value = _hierarchical(
//         eps_sim_res,
//         discrete_steps_failed_solutions,
//         anytown,
//         anytown::min_pressure_psi*MperFT/PSIperFT,
//         max_velocity_m_per_s,
//         discrete_steps_unsati_solutions
//     );

//     if (value > 0.0) {
//         return value;
//     }

//     return - mean_fireflow_undelivered_demand(
//         ff_wds,
//         ff_sim_settings,
//         ff_inp_filename,
//         base_inp_filename
//     );
// }

//==============================================================================
// Decision variables
//==============================================================================

//------------------------------------------------------------------------------
// Existing pipes
//------------------------------------------------------------------------------

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ExistingPipesFormulation: "FarmaniEtAl2005"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
auto fep1::bounds_exis_pipes(
	InputOrderedRegistryView<WDS::Pipe> exis_pipes,
	const std::vector<bevarmejo::anytown::exi_pipe_option> &pipes_alt_costs
) -> std::pair<std::vector<double>, std::vector<double>>
{
// Structure of the decision variables:
// [35 pipes x [action, pra]
// action: 3 options -> 0 - do nothing, 1 duplicate, 2 - clean 
// pra: 10 alternative in pipe_rehab_cost -> 0 - 9 

	assert(exis_pipes.size() == 35);
	assert(pipes_alt_costs.size() == 10);

	auto dv_size= 2ul*exis_pipes.size();
	double n_pra= pipes_alt_costs.size();

	std::vector<double> lb(dv_size, 0.0);
	std::vector<double> ub(dv_size, 0.0);
	for (std::size_t i = 0; i < dv_size; i+=2)
	{
		ub[i] = 2.0;
		ub[i+1] = n_pra-1;
	}

	return std::make_pair(lb, ub);
}

void fep1::apply_dv_exis_pipes(
	WDS& anyt_wds,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::exi_pipe_option> &pipes_alt_costs,
	DVsCounters::counter& cleaned_pipes,
	DVsCounters::counter& duplicated_pipes)
{
	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anyt_wds.subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name))
	{
		std::size_t action_type = *curr_dv++;
		std::size_t alt_option = *curr_dv++;

		if (action_type == 0) // no action
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "No action for pipe ", id, "\n");
#endif
		}
		else if (action_type == 1) // clean
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "Cleaned pipe ", id, "\n");
#endif
			int errorcode = EN_setlinkvalue(anyt_wds.ph(), pipe.EN_index(), EN_ROUGHNESS, bevarmejo::anytown::coeff_HW_cleaned);	
			assert(errorcode <= 100);

			pipe.roughness(bevarmejo::anytown::coeff_HW_cleaned);
			++cleaned_pipes;
		}
		else if (action_type == 2) // duplicate
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "Duplicated pipe ", id, " with diam ", pipes_alt_costs.at(alt_option).diameter_in, "in (", pipes_alt_costs.at(alt_option).diameter_in*MperFT/12, " mm)\n");
#endif
			// Ideally I would just need to modify my network object and then
			// this changed would be refelected automatically on the EPANET 
			// project. However, this requires some work, so I will do it the 
			// old way where I manually modify the EN_Project first and then
			// knowing the object is there I will simply fetch the data from it.

			// DUPLICATE on EPANET project
			// retrieve the old property of the already existing pipe
			int out_node1_idx = 0;
			int out_node2_idx = 0;
			int errorcode = EN_getlinknodes(anyt_wds.ph(), pipe.EN_index(), &out_node1_idx, &out_node2_idx);
			assert(errorcode <= 100);

			std::string out_node1_id = epanet::get_node_id(anyt_wds.ph(), out_node1_idx);
			std::string out_node2_id = epanet::get_node_id(anyt_wds.ph(), out_node2_idx);
			
			// create the new pipe
			// new name is Dxx where xx is the original pipe name
			auto dup_pipe_id = std::string("D")+id;
			int dup_pipe_idx = 0;
			errorcode = EN_addlink(anyt_wds.ph(), dup_pipe_id.c_str(), EN_PIPE, out_node1_id.c_str(), out_node2_id.c_str(), &dup_pipe_idx);
			assert(errorcode <= 100);
			
			// change the new pipe properties:
			// 1. diameter =  row dvs[i*2+1] column diameter of m_pipes_alt_costs
			// 2. roughness = coeff_HV_new
			// 3. length  = value of link_idx
			double diameter_in = pipes_alt_costs.at(alt_option).diameter_in;
			errorcode = EN_setlinkvalue(anyt_wds.ph(), dup_pipe_idx, EN_DIAMETER, diameter_in);
			assert(errorcode <= 100);
			// errorcode = EN_setlinkvalue(anyt_wds.ph(), dup_pipe_idx, EN_ROUGHNESS, coeff_HW_new);
			// assert(errorcode <= 100);
			double link_length = 0.0;
			errorcode = EN_getlinkvalue(anyt_wds.ph(), pipe.EN_index(), EN_LENGTH, &link_length);
			assert(errorcode <= 100);
			errorcode = EN_setlinkvalue(anyt_wds.ph(), dup_pipe_idx, EN_LENGTH, link_length);
			assert(errorcode <= 100);

			// DUPLICATE on my network object
			auto& new_pipe = anyt_wds.duplicate<WDS::Pipe>(id, dup_pipe_id);
			anyt_wds.cache_indices();
			anyt_wds.id_sequence(label::_temp_elems).push_back(dup_pipe_id);

			new_pipe.diameter(pipes_alt_costs.at(alt_option).diameter_in*MperFT/12*1000);
			new_pipe.roughness(bevarmejo::anytown::coeff_HW_new);
			++duplicated_pipes;
		}
	}
	assert(curr_dv == end_dv);
	return;
}

auto fep1::cost_exis_pipes(
	const WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::exi_pipe_option> &pipes_alt_costs
) -> double
{
	double capital_cost = 0.0;

	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anytown.subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name))
	{
		std::size_t action_type = *curr_dv++;
		std::size_t alt_option = *curr_dv++;

		if (action_type == 0) // no action
			continue;
		
		bool city = anytown.id_sequence(city_pipes_subnet_name).contains(id);
		double pipe_cost_per_ft = 0.0;

		if (action_type == 1) // clean
		{
			// The cost per unit of length is a function of the diameter of the pipe.
			// Therefore, I have to search for the diameter in the table.
			double pipe_diam = pipe.diameter().value();
			auto it = std::find_if(pipes_alt_costs.begin(), pipes_alt_costs.end(), 
				[&pipe_diam](const auto& pac) { 
					return std::abs(pac.diameter_in*MperFT/12*1000 - pipe_diam) < 0.0001; 
				});

			// Check I actually found it 
			assert(it != pipes_alt_costs.end());

			if (city)
				pipe_cost_per_ft = it->cost_clean_city_per_ft;
			else
				pipe_cost_per_ft = it->cost_clean_resi_per_ft;
		}
		else // if (action_type == 2) // duplicate
		{
			if (city) 
				pipe_cost_per_ft = pipes_alt_costs.at(alt_option).cost_dup_city_per_ft;
			else
				pipe_cost_per_ft = pipes_alt_costs.at(alt_option).cost_dup_resi_per_ft;
		} 

		capital_cost += pipe_cost_per_ft/MperFT * pipe.length().value(); 
		// again I save the length in mm, but the table is in $/ft
	}

	assert(curr_dv == end_dv);
	return capital_cost;
}

void fep1::reset_dv_exis_pipes(
	WDS &anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::unordered_map<std::string, double> &old_HW_coeffs)
{
	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anytown.subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name))
	{	
		std::size_t action_type = *curr_dv++;
		std::size_t alt_option = *curr_dv++;

		if (action_type == 0) // no action
		{
			continue;
		}

		else if (action_type == 1) // clean
		{
			// reset the HW coefficients
			int errorcode = EN_setlinkvalue(anytown.ph(), pipe.EN_index(), EN_ROUGHNESS, old_HW_coeffs.at(id));
			assert(errorcode <= 100);

			pipe.roughness(old_HW_coeffs.at(id));
		}

		else // if (action_type == 2) // duplicate
		{
			// duplicate pipe has been named Dxx where xx is the original pipe name
			auto dup_pipe_id = std::string("D")+id;

			int errorcode = EN_deletelink(anytown.ph(), anytown.pipe(dup_pipe_id).EN_index(), EN_UNCONDITIONAL);
			assert(errorcode <= 100);

			anytown.id_sequence(label::_temp_elems).erase(dup_pipe_id);
			anytown.uninstall_pipe(dup_pipe_id);
			anytown.cache_indices();
		}
	}
	
	assert(curr_dv == end_dv);
	return;
}

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// ExistingPipesFormulation: "Combined"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••

auto fep2::bounds_exis_pipes(
	InputOrderedRegistryView<WDS::Pipe> exis_pipes,
	const std::vector<bevarmejo::anytown::exi_pipe_option> &pipes_alt_costs
) -> std::pair<std::vector<double>, std::vector<double>>
{
// Structure of the decision variables:
// [35 pipes x action]
// action: 2+pra options -> 0 - do nothing, 1 - clean, 2- pra
// pra: 10 alternative in pipe_rehab_cost -> 0 - 9 

	assert(exis_pipes.size() == 35);
	assert(pipes_alt_costs.size() == 10);

	auto dv_size= exis_pipes.size();
	double n_actions= 2+pipes_alt_costs.size();

	return std::make_pair(std::vector<double>(dv_size, 0), std::vector<double>(dv_size, n_actions-1));
}

void fep2::apply_dv_exis_pipes(
	WDS& anyt_wds,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::exi_pipe_option> &pipes_alt_costs,
	DVsCounters::counter& cleaned_pipes,
	DVsCounters::counter& duplicated_pipes)
{
	auto curr_dv = start_dv;

	for (auto&& [id, pipe] : anyt_wds.subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name))
	{
		std::size_t dv = *curr_dv++;
		std::size_t alt_option = dv-2; // -2 because the first two options are no action and clean
		
		if (dv == 0)
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "No action for pipe ", id, "\n");
#endif
		}
		else if (dv == 1) // clean
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "Cleaned pipe ", id, "\n");
#endif
			int errorcode = EN_setlinkvalue(anyt_wds.ph(), pipe.EN_index(), EN_ROUGHNESS, bevarmejo::anytown::coeff_HW_cleaned);
			assert(errorcode <= 100);

			pipe.roughness(bevarmejo::anytown::coeff_HW_cleaned);
			++cleaned_pipes;
		}
		else //  dv >= 2 // duplicate
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "Duplicated pipe ", id, " with diam ", pipes_alt_costs.at(alt_option).diameter_in, "in (", pipes_alt_costs.at(alt_option).diameter_in*MperFT/12, " mm)\n");
#endif
			// DUPLICATE on EPANET project
			// retrieve the old property of the already existing pipe
			int out_node1_idx = 0;
			int out_node2_idx = 0;
			int errorcode = EN_getlinknodes(anyt_wds.ph(), pipe.EN_index(), &out_node1_idx, &out_node2_idx);
			assert(errorcode <= 100);

			std::string out_node1_id = epanet::get_node_id(anyt_wds.ph(), out_node1_idx);
			std::string out_node2_id = epanet::get_node_id(anyt_wds.ph(), out_node2_idx);
			
			// create the new pipe
			// new name is Dxx where xx is the original pipe name
			auto new_link_id = std::string("D")+id;
			int dup_pipe_idx = 0;
			errorcode = EN_addlink(anyt_wds.ph(), new_link_id.c_str(), EN_PIPE, out_node1_id.c_str(), out_node2_id.c_str(), &dup_pipe_idx);
			assert(errorcode <= 100);
			
			// change the new pipe properties:
			// 1. diameter =  row dvs[i]-2 column diameter of m_pipes_alt_costs
			// 2. roughness = coeff_HV_new
			// 3. length  = value of link_idx
			double diameter_in = pipes_alt_costs.at(alt_option).diameter_in;
			errorcode = EN_setlinkvalue(anyt_wds.ph(), dup_pipe_idx, EN_DIAMETER, diameter_in);
			assert(errorcode <= 100);
			// errorcode = EN_setlinkvalue(anyt_wds.ph(), dup_pipe_idx, EN_ROUGHNESS, coeff_HW_new);
			// assert(errorcode <= 100);
			double link_length = 0.0;
			errorcode = EN_getlinkvalue(anyt_wds.ph(), pipe.EN_index(), EN_LENGTH, &link_length);
			assert(errorcode <= 100);
			errorcode = EN_setlinkvalue(anyt_wds.ph(), dup_pipe_idx, EN_LENGTH, link_length);
			assert(errorcode <= 100);


			// DUPLICATE on my network object
			auto& new_pipe = anyt_wds.duplicate<WDS::Pipe>(id, new_link_id);
			anyt_wds.cache_indices();
			anyt_wds.id_sequence(label::_temp_elems).push_back(new_link_id);

			new_pipe.diameter(pipes_alt_costs.at(alt_option).diameter_in*MperFT/12*1000);
			new_pipe.roughness(bevarmejo::anytown::coeff_HW_new);
			++duplicated_pipes;
		}
	}
	assert(curr_dv == end_dv);
	return;
}

auto fep2::cost_exis_pipes(
	const WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::exi_pipe_option> &pipes_alt_costs
) -> double
{
	double capital_cost = 0.0;
	
	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anytown.subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name))
	{
		std::size_t action_type = *curr_dv++;
		std::size_t alt_option = action_type-2; // -2 because the first two options are no action and clean

		if (action_type == 0) // no action
			continue;

		bool city = anytown.id_sequence(city_pipes_subnet_name).contains(id);
		double pipe_cost_per_ft = 0.0;

		if (action_type == 1) // clean
		{
			double pipe_diam = pipe.diameter().value();
			auto it = std::find_if(pipes_alt_costs.begin(), pipes_alt_costs.end(), 
				[&pipe_diam](const auto& pac) { 
					return std::abs(pac.diameter_in*MperFT/12*1000 - pipe_diam) < 0.0001; 
				});

			assert(it != pipes_alt_costs.end());
				
			if (city)
				pipe_cost_per_ft = it->cost_clean_city_per_ft;
			else
				pipe_cost_per_ft = it->cost_clean_resi_per_ft;
		}
		else // if (dv >= 2) duplicate
		{
			if (city) 
				pipe_cost_per_ft = pipes_alt_costs.at(alt_option).cost_dup_city_per_ft;
			else
				pipe_cost_per_ft = pipes_alt_costs.at(alt_option).cost_dup_resi_per_ft;
		} 

		capital_cost += pipe_cost_per_ft/MperFT * pipe.length().value(); 
	}

	assert(curr_dv == end_dv);
	return capital_cost;
}

void fep2::reset_dv_exis_pipes(
	WDS &anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::unordered_map<std::string, double> &old_HW_coeffs)
{
	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anytown.subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name))
	{
		std::size_t dv = *curr_dv++;
		std::size_t alt_option = dv-2; // -2 because the first two options are no action and clean

		if (dv == 0)
		{
			continue;
		}

		else if (dv == 1) // clean
		{
			// reset the HW coefficients
			int errorcode = EN_setlinkvalue(anytown.ph(), pipe.EN_index(), EN_ROUGHNESS, old_HW_coeffs.at(id));
			assert(errorcode <= 100);

			pipe.roughness(old_HW_coeffs.at(id));
		}

		else // if (dv >= 2) // duplicate
		{
			// duplicate pipe has been named Dxx where xx is the original pipe name
			auto dup_pipe_id = std::string("D")+id;

			int errorcode = EN_deletelink(anytown.ph(), anytown.pipe(dup_pipe_id).EN_index(), EN_UNCONDITIONAL);
			assert(errorcode <= 100);

			anytown.id_sequence(label::_temp_elems).erase(dup_pipe_id);
			anytown.uninstall_pipe(dup_pipe_id);
			anytown.cache_indices();
		}
	}
	
	assert(curr_dv == end_dv);
	return;
}

//------------------------------------------------------------------------------
// New pipes
//------------------------------------------------------------------------------

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// NewPipesFormulation: "Default"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••

auto fnp1::bounds_new_pipes(
	InputOrderedRegistryView<WDS::Pipe> new_pipes,
	const std::vector<bevarmejo::anytown::new_pipe_option> &pipes_alt_costs
) -> std::pair<std::vector<double>, std::vector<double>>
{
// Structure of the decision variables:
// 6 pipes x [pra]
// pra: 10 alternative in pipe_rehab_cost -> 0 - 9 
	assert(new_pipes.size() == 6);
	assert(pipes_alt_costs.size() == 10);

	auto dv_size= new_pipes.size();
	double n_pra= pipes_alt_costs.size();

	std::vector<double> lb(dv_size, 0.0);
	std::vector<double> ub(dv_size, n_pra-1);

    return std::make_pair(lb, ub);
}

void fnp1::apply_dv_new_pipes(
	WDS &anyt_wds,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::new_pipe_option> &pipes_alt_costs,
	DVsCounters::counter& new_pipes)
{
    auto curr_dv = start_dv;

	for (auto&& [id, pipe] : anyt_wds.subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name))
	{
		std::size_t alt_option = *curr_dv++;	

		double diameter_in = pipes_alt_costs.at(alt_option).diameter_in;
		int errorcode = EN_setlinkvalue(anyt_wds.ph(), pipe.EN_index(), EN_DIAMETER, diameter_in);
		assert(errorcode <= 100);

		pipe.diameter(diameter_in*MperFT/12*1000); //save in mm
		++new_pipes;

#ifdef DEBUGSIM
		std::cout << "New pipe with ID " << id << " installed with diam of " << diameter_in << " in (" <<diameter_in*MperFT/12*1000 <<" mm)\n";
#endif
	}

	assert(curr_dv == end_dv);
	return;
}

auto fnp1::cost_new_pipes(
	const WDS &anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::new_pipe_option> &pipes_alt_costs
) -> double
{
	// 6 pipes x [prc]
	// This must be installed, thus minimum cost will never be 0.
	double capital_cost = 0.0;
	
	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anytown.subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name))
	{
		std::size_t alt_option = *curr_dv++;
		
		double pipe_cost_per_ft = pipes_alt_costs.at(alt_option).cost_per_ft;
		capital_cost += pipe_cost_per_ft/MperFT * pipe.length().value();
	}

	assert(curr_dv == end_dv);
	return capital_cost;
}

void fnp1::reset_dv_new_pipes(
	WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv)
{
	auto curr_dv = start_dv;
	for (auto&& [id, pipe] : anytown.subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name))
	{
		int errorcode = EN_setlinkvalue(anytown.ph(), pipe.EN_index(), EN_DIAMETER, bevarmejo::anytown::nonexisting_pipe_diam_ft);
		assert(errorcode <= 100);

		pipe.diameter(bevarmejo::anytown::nonexisting_pipe_diam_ft); // it's ok also in ft because its' super small small
	}
}

//------------------------------------------------------------------------------
// New tanks
//------------------------------------------------------------------------------

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// NewTanksFormulation: "Simple"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••

auto fnt1::bounds_tanks(
	InputOrderedRegistryView<WDS::Junction> tank_locs,
	const std::vector<bevarmejo::anytown::tank_option> &tank_option
) -> std::pair<std::vector<double>, std::vector<double>>
{
// Structure of the decision variables:
// 2 tanks x [tpl, tvol]
// tpl: tank possible location nodes (plus 0, do nothing) -> 0 - x
// tvol: 5 discrete tank volume possible -> 0 - 4 (to be transformed in continuous between the limits)

	assert(tank_locs.size() == 17);
	assert(tank_option.size() == 5);

	auto dv_size= 2*bevarmejo::anytown::max_n_installable_tanks;
	double n_tpl= tank_locs.size();
	double n_tvol= tank_option.size();

	std::vector<double> lb(dv_size, 0.0);
	std::vector<double> ub(dv_size, 0.0);
	for (std::size_t i = 0; i < dv_size; i+=2)
	{
		ub[i] = n_tpl; // 0 is a valid option, so no minus one
		ub[i+1] = n_tvol-1;
	}

	return std::make_pair(lb, ub);
}

auto fnt1::apply_dv_tanks(
	WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::tank_option> &tank_option,
	DVsCounters::counter& new_tanks
) -> void
{
	// You can't store multiple tanks in the same location, so I need to keep track of the ones I have already installed.
	std::unordered_set<std::size_t> already_installed_tanks;

	auto curr_dv = start_dv;
	for(std::size_t i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		std::size_t action_type = *curr_dv++;
		std::size_t tank_vol_option = *curr_dv++;
		std::size_t new_tank_loc_shift = action_type-1; // -1 because the first option is no action.
		
		// Safety check that I don't install the second tank on a location where there is already one.
		if (action_type == 0 || (i > 0 && already_installed_tanks.count(new_tank_loc_shift) != 0))
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "No action for tank T"+std::to_string(i)+".\n");
#endif
			continue;
		}
		// else if (action_type > 1) // install
		
		auto&& [junction_id, junction] = *(anytown.subnetwork_with_order<WDS::Junction>("possible_tank_locations").begin() + new_tank_loc_shift);

		// I should create a new tank at that position and with that volume
		double tank_volume_gal = tank_option.at(tank_vol_option).volume_gal;
		double tank_volume_m3 = tank_volume_gal * bevarmejo::k_m3_per_gal;
		
		auto new_tank_id = std::string("T")+std::to_string(i);
		auto& new_tank = anytown.insert_tank(new_tank_id);

		// elevation , min and max level are the same as in the original tanks
		// Ideally same coordinates of the junction, but I move it slightly in case I want to save the result to file and visualize it
		// diameter from volume divided by the fixed ratio
		auto&& [orig_tank_id, orig_tank] = *(anytown.tanks().begin());

		new_tank.elevation(orig_tank.elevation());
		new_tank.initial_level(orig_tank.min_level().value());
		new_tank.min_level(orig_tank.min_level().value());
		new_tank.min_volume(orig_tank.min_volume().value());
		new_tank.x_coord(junction.x_coord());
		new_tank.y_coord(junction.y_coord()+bevarmejo::anytown::riser_length_ft);
		
		// We assume d = h for a cilindrical tank, thus V = \pi d^2 /4 * h = \pi d^3 / 4
		// given that this is a fixed value we could actually have it as a parameter to reduce computational expenses. 
		double diam_m = std::pow(tank_volume_m3*4.0/k_pi, 1.0/3.0); // TODO: fix based on whatever ratio I want
		new_tank.diameter(diam_m);
		double max_lev = diam_m;
		new_tank.max_level(max_lev);

		// do it again in EPANET
		int new_tank_idx = 0; 
		int errco = EN_addnode(anytown.ph(), new_tank_id.c_str(), EN_TANK, &new_tank_idx);
		assert(errco <= 100);

		errco = EN_setcoord(anytown.ph(), new_tank_idx, new_tank.x_coord(), new_tank.y_coord());
		assert(errco <= 100);

		errco = EN_settankdata(anytown.ph(), new_tank_idx, 
			orig_tank.elevation()/MperFT, 
			orig_tank.min_level().value()/MperFT, 
			orig_tank.min_level().value()/MperFT, 
			max_lev/MperFT, 
			diam_m/MperFT, 
			orig_tank.min_volume().value()/M3perFT3, 
			"");
		assert(errco <= 100);

		// The riser has a well defined length, diameter could be a dv, but I fix it to 16 inches for now
		auto riser_id = std::string("Ris_")+std::to_string(i);

		// In v24.12.0, we changed the direction because the riser RISES from 
		// the junction to the tank. This produces slightly different results.
		auto& riser = anytown.install_pipe(riser_id, junction_id, new_tank_id);

		riser.diameter(16.0*MperFT/12*1000);
		riser.length(bevarmejo::anytown::riser_length_ft*MperFT);
		riser.roughness(bevarmejo::anytown::coeff_HW_new);

		// do it again in EPANET
		int riser_idx = 0;
		errco = EN_addlink(anytown.ph(), riser_id.c_str(), EN_PIPE, junction_id.c_str(), new_tank_id.c_str(), &riser_idx);
		assert(errco <= 100);

		errco = EN_setpipedata(anytown.ph(), riser_idx,
			bevarmejo::anytown::riser_length_ft,
			16.0,
			bevarmejo::anytown::coeff_HW_new,
			0.0
		);
		assert(errco <= 100);

		anytown.cache_indices();
		assert(riser.EN_index() != 0 && riser.EN_index() == riser_idx);

		// add them to the "TBR" net and the already installed tanks
		anytown.id_sequence(label::_temp_elems).push_back(new_tank_id);
		anytown.id_sequence(label::_temp_elems).push_back(riser_id);
		already_installed_tanks.insert(new_tank_loc_shift);
		++new_tanks;
#ifdef DEBUGSIM
		bemeio::stream_out(std::cout, "Installed tank at node ", junction_id, 
		" with volume ", tank_volume_gal, " gal(", tank_volume_m3, " m^3)", 
		" Elev ", new_tank.elevation(),
		" Min level ", new_tank.min_level().value(),
		" Max lev ", new_tank.max_level().value(),
		" Diam ", diam_m, "\n");
#endif
	}
	
	assert(curr_dv == end_dv);
	return;
}

auto fnt1::cost_tanks(
	const WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::tank_option> &tank_option,
	const std::vector<bevarmejo::anytown::new_pipe_option> &pipes_alt_costs
) -> double
{
	double capital_cost = 0.0;
	std::unordered_set<std::size_t> already_installed_tanks;

	auto curr_dv = start_dv;
	for(std::size_t i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		std::size_t action_type = *curr_dv++;
		std::size_t tank_vol_option = *curr_dv++;
		std::size_t new_tank_loc_shift = action_type-1;

		if (action_type == 0 || (i > 0 && already_installed_tanks.count(new_tank_loc_shift) != 0))
		{
			continue;
		}

		// I don't care where I place it, the cost is always dependent on the volume [dv+1]
		// In this version I can only choose the specific volume from the table and not intermediate values.
		// I also need to account for the cost of the riser pipe (in this case 16 ft so option 5)
		double tank_cost = tank_option.at(tank_vol_option).cost;
		capital_cost += tank_cost;
		
		capital_cost += pipes_alt_costs.at(5).cost_per_ft*bevarmejo::anytown::riser_length_ft;

		already_installed_tanks.insert(new_tank_loc_shift);
	}

	assert(curr_dv == end_dv);
	return capital_cost;
}

void fnt1::reset_dv_tanks(
	WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv)
{
	std::unordered_set<std::size_t> already_installed_tanks;

	auto curr_dv = start_dv;
	for(std::size_t i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		std::size_t action_type = *curr_dv++;
		std::size_t tank_vol_option = *curr_dv++;
		std::size_t new_tank_loc_shift = action_type-1;
		
		if (action_type == 0 || (i > 0 && already_installed_tanks.count(new_tank_loc_shift) != 0))
		{
			continue;
		}
		// else if (action_type > 1) // install
		auto new_tank_id = std::string("T")+std::to_string(i);
		auto riser_id = std::string("Ris_")+std::to_string(i);

		// remove the new tank and the the riser is automatically deleted 
		int errorcode = EN_deletenode(anytown.ph(), anytown.tank(new_tank_id).EN_index(), EN_UNCONDITIONAL);
		assert(errorcode <= 100);

		anytown.id_sequence(label::_temp_elems).erase(new_tank_id);
		anytown.id_sequence(label::_temp_elems).erase(riser_id);
		anytown.remove_tank(new_tank_id);
		anytown.cache_indices();

		already_installed_tanks.insert(new_tank_loc_shift);
	}

	assert(curr_dv == end_dv);
	return;
}

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// NewTanksFormulation: "FarmaniEtAl2005"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••

auto fnt2::bounds_tanks(
	InputOrderedRegistryView<WDS::Junction> tank_locs,
	const std::vector<bevarmejo::anytown::tank_option> &tank_options,
	const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipe_options
) -> std::pair<std::vector<double>, std::vector<double>>
{
	assert(tank_locs.size() == 17);
	assert(tank_options.size() == 5);
	assert(new_pipe_options.size() == 10);

	auto dv_size = fnt2::dv_size*bevarmejo::anytown::max_n_installable_tanks;
	double n_tpl = tank_locs.size(); // number of tanks possible locations
	double n_rpd = new_pipe_options.size(); // number of risers possible diameters
	
	std::vector<double> lb(dv_size, 0.0);
	std::vector<double> ub(dv_size, 0.0);
	
	// The order is (see apply_dv) 
	for (auto i = 0; i < max_n_installable_tanks; ++i)
	{
		auto j = i*fnt2::dv_size;
		// riser possible diameters + do nothing option
		lb[0+j] = 0.0;
		ub[0+j] = n_rpd;
		// Tanks location index
		lb[1+j] = 0.0;
		ub[1+j] = n_tpl-1;
		// diameter
		lb[2+j] = fnt2::tank_diam_lb_m;
		ub[2+j] = fnt2::tank_diam_ub_m;
		// overflow elev
		lb[3+j] = fnt2::tank_hmax_lb_m;
		ub[3+j] = fnt2::tank_hmax_ub_m;
		// min elev 
		lb[4+j] = fnt2::tank_hmin_lb_m;
		ub[4+j] = fnt2::tank_hmin_ub_m;
		// safety level
		lb[5+j] = fnt2::tank_safetyl_lb_m;
		ub[5+j] = fnt2::tank_safetyl_ub_m;
	}

	return std::make_pair(std::move(lb), std::move(ub));
}

auto fnt2::apply_dv_tanks(
	WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options,
	DVsCounters::counter& new_tanks
) -> void
{
	// We are assuming a cylindrical tank
	// The decision variable is split like this:
	// 1. (discrete) index for the pipe alternative costs indicating the riser diameter. Also do nothing option to turn off the tank
	// 2. (discrete) index for the tank location with check that one is not installed there yet
	// 3. (continuous) tank diameter [D]
	// 4. (continuous) overflow elevation [Hmax]
	// 5. (continuous) minimum normal day elevation [Hmin]
	// 6. (continuous) bottom of the tank [Elevtion = 5. - 6.] 
	// We do it twice because we can install 2

	// You can't store multiple tanks in the same location, so I need to keep track of the ones I have already installed.
	std::unordered_set<std::size_t> already_installed_tanks;

	auto curr_dv = start_dv;
	for (std::size_t i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		std::size_t riser_dv = *curr_dv++;
		std::size_t new_tank_loc_shift = *curr_dv++;
		double tank_diam_m = *curr_dv++;
		double tank_hmax_m = *curr_dv++;
		double tank_hmin_m = *curr_dv++;
		double tank_safetyl_m = *curr_dv++;
		// Hmax, Hmin are in m from the zero of the z axis. So compareable with the head.
		// hsafety is a relative measure in meters.
		// They are connected from this relationship:
		// Elevation = tank_hmin_m - tank_safetyl_m
		// Min level = tank_safetyl_m (because this starts from the elevation)
		// Tank operational height = tank_hmax_m-tank_hmin_m
		// Max level = tank_safetyl_m + tank op height

		// We install a tank if the riser option is not 0 (do nothing) and we haven't installed a tank in that location already (so we can't find it in the container)
		bool install_tank = (riser_dv != 0 && already_installed_tanks.find(new_tank_loc_shift) == already_installed_tanks.end());

		if (!install_tank)
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "No action for tank T"+std::to_string(i)+".\n");
#endif
			continue;
		}
		// else we need to install the tank

		auto&& [junction_id, junction] = *(anytown.subnetwork_with_order<WDS::Junction>("possible_tank_locations").begin() + new_tank_loc_shift);

		auto new_tank_id = std::string("T")+std::to_string(i);
		auto& new_tank = anytown.insert_tank(new_tank_id);

		new_tank.elevation(tank_hmin_m-tank_safetyl_m);
		new_tank.initial_level(tank_safetyl_m);
		new_tank.min_level(tank_safetyl_m);
		double min_vol = k_pi*tank_diam_m*tank_diam_m/4.0*new_tank.min_level().value();
		new_tank.min_volume(min_vol);
		new_tank.x_coord(junction.x_coord());
		new_tank.y_coord(junction.y_coord()+bevarmejo::anytown::riser_length_ft);
		new_tank.diameter(tank_diam_m);
		double operational_tank_height = tank_hmax_m-tank_hmin_m;
		// Since tank_hmax_lb < tank_hmin_ub, it could happen that the tank is ill formed.
		if (operational_tank_height < 0)
		{
			operational_tank_height = fnt2::tank_hmax_ub_m-tank_hmin_m;
		}
		new_tank.max_level(operational_tank_height+tank_safetyl_m);

		// do it again in EPANET
		int new_tank_idx = 0; 
		int errco = EN_addnode(anytown.ph(), new_tank_id.c_str(), EN_TANK, &new_tank_idx);
		assert(errco <= 100);

		errco = EN_setcoord(anytown.ph(), new_tank_idx, new_tank.x_coord(), new_tank.y_coord());
		assert(errco <= 100);

		errco = EN_settankdata(anytown.ph(), new_tank_idx, 
			new_tank.elevation()/MperFT, 
			new_tank.min_level().value()/MperFT, 
			new_tank.min_level().value()/MperFT, 
			new_tank.max_level().value()/MperFT, 
			new_tank.diameter().value()/MperFT, 
			new_tank.min_volume().value()/M3perFT3, 
			"");
		assert(errco <= 100);

		// The riser has a well defined length, diameter could be a dv, but I fix it to 16 inches for now
		auto riser_id = std::string("Ris_")+std::to_string(i);

		auto& riser = anytown.install_pipe(riser_id, junction_id, new_tank_id);
		
		double riser_diam_mm = new_pipes_options.at(riser_dv-1).diameter_in*MperFT/12*1000;
		riser.diameter(riser_diam_mm);
		riser.length(bevarmejo::anytown::riser_length_ft*MperFT);
		riser.roughness(bevarmejo::anytown::coeff_HW_new);

		// do it again in EPANET
		int riser_idx = 0;
		errco = EN_addlink(anytown.ph(), riser_id.c_str(), EN_PIPE, junction_id.c_str(), new_tank_id.c_str(), &riser_idx);
		assert(errco <= 100);

		errco = EN_setpipedata(anytown.ph(), riser_idx,
			bevarmejo::anytown::riser_length_ft,
			new_pipes_options.at(riser_dv-1).diameter_in,
			bevarmejo::anytown::coeff_HW_new,
			0.0
		);
		assert(errco <= 100);

		anytown.cache_indices();
		assert(riser.EN_index() != 0 && riser.EN_index() == riser_idx);

		// add them to the "TBR" net and the already installed tanks
		anytown.id_sequence(label::_temp_elems).push_back(new_tank_id);
		anytown.id_sequence(label::_temp_elems).push_back(riser_id);
		already_installed_tanks.insert(new_tank_loc_shift);
		++new_tanks;
#ifdef DEBUGSIM
		bemeio::stream_out(std::cout, "Installed tank at node ", junction_id, 
		" with: ",
		" Elev ", new_tank.elevation(),
		" Min level ", new_tank.min_level().value(),
		" Max lev ", new_tank.max_level().value(),
		" Diam ", tank_diam_m, "\n");
#endif
	}

	assert(curr_dv == end_dv);
	return;
}

auto fnt2::cost_tanks(
	const WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::tank_option> &tank_options,
	const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options
) -> double
{
	assert(tank_options.size()>2); // otherwise I can't make the interpolation
	assert(new_pipes_options.size() > 1);

	// Simply look for the installed tanks and figure out how much they cost

	double capital_cost = 0.0;
	auto& temp_elems = anytown.id_sequence(label::_temp_elems);

	for (std::size_t i = bevarmejo::anytown::max_n_installable_tanks; i; --i)
	{
		auto t = i-1;
		auto new_tank_id = std::string("T")+std::to_string(t);
		auto riser_id = std::string("Ris_")+std::to_string(t);

		if (temp_elems.contains(new_tank_id)) //  we can assume it also correctly contains riser_id
		{
			// To compute the cost I need the volume of the tank and the diameter of the riser.
			// Then, I use this to get the cost out of tank options and new_pipe_options
			double vol_gal = anytown.tank(new_tank_id).max_volume().value() / bevarmejo::k_m3_per_gal;

			// I need to interpolate it on the tank_options...
			// I should make sure it is in crescent order by volume
			// Extrapolate using boundary slopes for values outside the range.
			// Use linear interpolation between nearest two points.

			auto interp = [](const tank_option& a, const tank_option& b, double vol_gal) {
				double delta_vol = b.volume_gal - a.volume_gal;
				if (delta_vol == 0.0) return (a.cost + b.cost) / 2.0; // avoid div-by-zero
				double t = (vol_gal - a.volume_gal) / delta_vol;
				return a.cost + t * (b.cost - a.cost);
			};

			if (vol_gal < tank_options.front().volume_gal)
			{
				capital_cost += interp(tank_options[0], tank_options[1], vol_gal);
			}
			else if (vol_gal > tank_options.back().volume_gal)
			{
				auto last = tank_options.size() - 1;
				capital_cost += interp(tank_options[last-1], tank_options[last], vol_gal);
			}
			else
			{
				auto it = std::lower_bound(
					tank_options.begin(), tank_options.end(), vol_gal,
					[](const tank_option& t, double v) {
						return t.volume_gal < v;
					});
			
				capital_cost += interp(*(it - 1), *it, vol_gal);
			}
			
			// The riser diameter is defined by the first decison variable (once you removed the do-nothing option)
			std::size_t pos = 0 + t*fnt2::dv_size;
			std::size_t riser_diam_option_idx = *(start_dv+pos)-1.0;

			capital_cost += new_pipes_options.at(riser_diam_option_idx).cost_per_ft*bevarmejo::anytown::riser_length_ft;
		}
	}

	return capital_cost;
}

auto fnt2::reset_dv_tanks(
	WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
) -> void
{
	auto& temp_elems = anytown.id_sequence(label::_temp_elems);
	for (std::size_t i = max_n_installable_tanks; i; --i)
	{
		auto new_tank_id = std::string("T")+std::to_string(i-1);
		auto riser_id = std::string("Ris_")+std::to_string(i-1);

		if (temp_elems.contains(new_tank_id)) //  we can assume it also correctly contains riser_id
		{
			// remove the new tank and the the riser is automatically deleted 
			int errorcode = EN_deletenode(anytown.ph(), anytown.tank(new_tank_id).EN_index(), EN_UNCONDITIONAL);
			assert(errorcode <= 100);

			temp_elems.erase(new_tank_id);
			temp_elems.erase(riser_id);
			anytown.remove_tank(new_tank_id); // also removing the links too
			anytown.cache_indices();
		}
	}
}

//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••
// NewTanksFormulation: "LocVolRisDiamH2DRatio"
//••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••••

auto anytown::fnt3::bounds_tanks(
    InputOrderedRegistryView<WDS::Junction> tank_locs,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipe_options
) -> std::pair<std::vector<double>, std::vector<double>>
{
    std::size_t dv_size = anytown::fnt3::dv_size*bevarmejo::anytown::max_n_installable_tanks;
    std::vector<double> lb(dv_size, 0.0);
	std::vector<double> ub(dv_size, 0.0);

    // The order is (see apply_dv) 
	for (auto i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		auto j = i*anytown::fnt3::dv_size;
		// Tanks location index + do nothing option
		lb[0+j] = 0.0;
		ub[0+j] = anytown::pos_tank_loc_el_names.size();
		// Tanks volume index
		lb[1+j] = 0.0;
		ub[1+j] = tank_options.size()-1;
		// Riser diameter index
		lb[2+j] = 0;
		ub[2+j] = new_pipe_options.size()-1;
		// Heigh-to-diameter ratio index
		lb[3+j] = 0;
		ub[3+j] = anytown::fnt3::h2d_ratio_steps;
	}

	return std::make_pair(std::move(lb), std::move(ub));
}

auto anytown::fnt3::apply_dv_tanks(
	WDS& a_anytown_sys,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
	const std::vector<bevarmejo::anytown::tank_option> &tank_options,
	const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options,
	DVsCounters::counter& new_tanks
) -> void
{
	// We assume:
	// a. a cylindrical tank: Area = d^2/4*pi
	// b. operational levels fixed
	// c. riser length fixed -> tank elevation = junction elevation + riser_length
	// d. safety volume = (min oper level - tank elevation ) * Area
	// Therefore the tanks specifications are:
	// 1. (discrete) Location: index of the tank location with check that one is not installed there yet. Also do nothing option to turn off the tank
	// 2. (discrete) Volume: index of the tank volume options
	// 3. (discrete) Riser Diameter: index for the pipe options indicating the riser diameter
	// 4. (discrete) Height-to-Diameter ratio

	// You can't store multiple tanks in the same location, so I need to keep track of the ones I have already installed.
	std::unordered_set<std::size_t> already_installed_tanks;

	auto curr_dv = start_dv;
	for (std::size_t i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		std::size_t tank_loc_dv = *curr_dv++;
		std::size_t tank_vol_opt_idx = *curr_dv++;
		std::size_t riser_diam_opt_idx = *curr_dv++;
		std::size_t h2d_ratio_opt_idx = *curr_dv++;

        // This tells you if and where you would like to insall the tank
		bool install_tank = (tank_loc_dv != 0 );
        std::size_t tank_loc_shift = install_tank ? tank_loc_dv-1 : anytown::pos_tank_loc_el_names.size();
        // However, you need to adjust for already installed tanks
        install_tank = install_tank && (already_installed_tanks.find(tank_loc_shift) == already_installed_tanks.end());

        if (!install_tank)
		{
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "No action for tank T"+std::to_string(i)+".\n");
#endif
			continue;
		}

		// If we are here, we need to install the tank and now we know all the specifications
        // or at least we could calculate them.
        
        // Elevation is completely defined from the elevation of the node/hunction where it is installed
        // plus the fixed riser length
        auto&& [junction_id, junction] = *(a_anytown_sys.subnetwork_with_order<WDS::Junction>(bevarmejo::anytown::pos_tank_loc_subnet_name).begin() + tank_loc_shift);
        double elev_m = junction.elevation() + bevarmejo::anytown::riser_length_ft*MperFT;

        // The volume is selected from the dvs and together with the ratio we can
        // calculate the diameter and height.
		double vol_m3 = tank_options.at(tank_vol_opt_idx).volume_gal* bevarmejo::k_m3_per_gal;
        // We assume h = a*d for a cilindrical tank, thus V = \pi d^2 /4 * h =  \pi d^3 /4 * a
        // a is the height-to-diameter ratio
        double h2d_ratio = anytown::fnt3::h2d_ratio_min + h2d_ratio_opt_idx*anytown::fnt3::hd2_ratio_step;

		double diam_m = std::pow(vol_m3*4.0/k_pi/h2d_ratio, 1.0/3.0);
        double height_m = h2d_ratio * diam_m;
        double top_lev_m = elev_m+height_m;

        // Operational levels are fixed by the water utility. However, we need to
        // make sure that they are between the physical levels of the tank.
        double min_ope_lev_m = bevarmejo::anytown::min_w_level_tank_ft*MperFT; // Min ope level in absolute m from the ground
        double max_ope_lev_m = bevarmejo::anytown::max_w_level_tank_ft*MperFT; // Max ope level in absolute m from the ground

        // Fix ope levels to make sure that they are both not above the top_level

        // approach 1: tank doesn't match the operational levels, so we discard it.
        // approach 2: that tank operational levels for this tank are adjusted.
        bool strict_ope_levels = true;

        if (strict_ope_levels)
        {
            if ((min_ope_lev_m >= top_lev_m || max_ope_lev_m > top_lev_m))
            {
#ifdef DEBUGSIM
			bemeio::stream_out(std::cout, "No action for tank T"+std::to_string(i)+" because out of operational levels boundaries.\n");
#endif
			continue;
            }
        }
        else
        {
            if (min_ope_lev_m >= top_lev_m)
            {
                min_ope_lev_m = elev_m + height_m*0.2857142857; // Where the 0.28... is the ratio in the original tanks...
                max_ope_lev_m = top_lev_m;
            }
            else if (max_ope_lev_m > top_lev_m )
            {
                max_ope_lev_m = top_lev_m;
            }
        }
        
		auto new_tank_id = std::string("T")+std::to_string(i);
		auto& new_tank = a_anytown_sys.insert_tank(new_tank_id);

        new_tank.elevation(elev_m);
        new_tank.diameter(diam_m);
        new_tank.min_volume(k_pi*diam_m*diam_m/4.0*(min_ope_lev_m-elev_m));

        new_tank.min_level(min_ope_lev_m-elev_m);
        new_tank.max_level(max_ope_lev_m-elev_m);
        new_tank.initial_level(min_ope_lev_m-elev_m);
        
        new_tank.x_coord(junction.x_coord());
		new_tank.y_coord(junction.y_coord()+bevarmejo::anytown::riser_length_ft);

        // do it again in EPANET
        int new_tank_idx = 0; 
		int errco = EN_addnode(a_anytown_sys.ph(), new_tank_id.c_str(), EN_TANK, &new_tank_idx);
		assert(errco <= 100);

		errco = EN_setcoord(a_anytown_sys.ph(), new_tank_idx, new_tank.x_coord(), new_tank.y_coord());
		assert(errco <= 100);

		errco = EN_settankdata(a_anytown_sys.ph(), new_tank_idx, 
			new_tank.elevation()/MperFT, 
			new_tank.min_level().value()/MperFT, 
			new_tank.min_level().value()/MperFT, 
			new_tank.max_level().value()/MperFT, 
			new_tank.diameter().value()/MperFT, 
			new_tank.min_volume().value()/M3perFT3, 
			"");
		assert(errco <= 100);
        
        // The riser has a well defined length, but the diameter is a dv.
		auto riser_id = std::string("Ris_")+std::to_string(i);

		auto& riser = a_anytown_sys.install_pipe(riser_id, junction_id, new_tank_id);
		
		double riser_diam_mm = new_pipes_options.at(riser_diam_opt_idx).diameter_in*MperFT/12*1000;
		riser.diameter(riser_diam_mm);
		riser.length(bevarmejo::anytown::riser_length_ft*MperFT);
		riser.roughness(bevarmejo::anytown::coeff_HW_new);

		// do it again in EPANET
		int riser_idx = 0;
		errco = EN_addlink(a_anytown_sys.ph(), riser_id.c_str(), EN_PIPE, junction_id.c_str(), new_tank_id.c_str(), &riser_idx);
		assert(errco <= 100);

		errco = EN_setpipedata(a_anytown_sys.ph(), riser_idx,
			bevarmejo::anytown::riser_length_ft,
			new_pipes_options.at(riser_diam_opt_idx).diameter_in,
			bevarmejo::anytown::coeff_HW_new,
			0.0
		);
		assert(errco <= 100);

		a_anytown_sys.cache_indices();
		assert(riser.EN_index() != 0 && riser.EN_index() == riser_idx);

		// add them to the "TBR" net and the already installed tanks
		a_anytown_sys.id_sequence(label::_temp_elems).push_back(new_tank_id);
		a_anytown_sys.id_sequence(label::_temp_elems).push_back(riser_id);
		already_installed_tanks.insert(tank_loc_shift);
		++new_tanks;
#ifdef DEBUGSIM
		bemeio::stream_out(std::cout, "Installed tank at node ", junction_id, 
		" with volume ", tank_options.at(tank_vol_opt_idx).volume_gal, " gal(", vol_m3, " m^3)", 
		" Elev ", new_tank.elevation(),
		" Min level ", new_tank.min_level().value(),
		" Max lev ", new_tank.max_level().value(),
		" Diam ", diam_m, "\n");
#endif
    }

	assert(curr_dv == end_dv);
	return;
}

auto anytown::fnt3::cost_tanks(
    const WDS& anytown,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv,
    const std::vector<bevarmejo::anytown::tank_option> &tank_options,
    const std::vector<bevarmejo::anytown::new_pipe_option> &new_pipes_options
) -> double
{
    // The cost of installing a tank is independent of the location and needs to
    // take into account only two aspects: its volume and the riser cost.
    // I count the cost of the tank even if it was not installed, so that solutions
    // with a double tank or a ill tank (which don't install the tank in apply_dv
    // for hydraulic motivation) are more expensive than their same counterpart 
    // where the tank is not installed because the OA doesn't want to.
    
    double capital_cost = 0.0;
	
	auto curr_dv = start_dv;
	for(std::size_t i = 0; i < bevarmejo::anytown::max_n_installable_tanks; ++i)
	{
		std::size_t tank_loc_dv = *curr_dv++;
		std::size_t tank_vol_opt_idx = *curr_dv++;
		std::size_t riser_diam_opt_idx = *curr_dv++;
		auto h2d_ratio = *curr_dv++;

		if (tank_loc_dv == 0) { continue; }

		capital_cost += tank_options.at(tank_vol_opt_idx).cost;
		
		capital_cost += new_pipes_options.at(riser_diam_opt_idx).cost_per_ft*bevarmejo::anytown::riser_length_ft;
	}

	assert(curr_dv == end_dv);
	return capital_cost;
}

auto anytown::fnt3::reset_dv_tanks(
    WDS& a_anytown_sys,
    std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv
) -> void
{
    auto& temp_elems = a_anytown_sys.id_sequence(label::_temp_elems);
	for (std::size_t i = max_n_installable_tanks; i; --i)
	{
		auto new_tank_id = std::string("T")+std::to_string(i-1);
		auto riser_id = std::string("Ris_")+std::to_string(i-1);

		if (temp_elems.contains(new_tank_id)) //  we can assume it also correctly contains riser_id
		{
			// remove the new tank and the the riser is automatically deleted 
			int errorcode = EN_deletenode(a_anytown_sys.ph(), a_anytown_sys.tank(new_tank_id).EN_index(), EN_UNCONDITIONAL);
			assert(errorcode <= 100);

			temp_elems.erase(new_tank_id);
			temp_elems.erase(riser_id);
			a_anytown_sys.remove_tank(new_tank_id); // also removing the links too
			a_anytown_sys.cache_indices();
		}
	}
}

//------------------------------------------------------------------------------
// Pumps
//------------------------------------------------------------------------------

auto pgo_dv::bounds_pumps(
	InputExcludingRegistryView<WDS::Pump> pumps
) -> std::pair<std::vector<double>, std::vector<double>>
{
// Structure of the decision variables:
// 24 hours x [npr]
// npr: 4 options indicate the number of pumps running -> 0 - 3
	assert(pumps.size() == 3);

	auto dv_size= 24;
	double n_npr= 3.0;

	std::vector<double> lb(dv_size, 0.0);
	std::vector<double> ub(dv_size, n_npr);

	return std::make_pair(lb, ub);
}

void pgo_dv::apply_dv_pumps(
	WDS& anyt_wds,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv)
{
	// A pump is on only if the dv at that time instant is >= i
	std::size_t i = 0;
	for (auto&& [id, pump] : anyt_wds.pumps()) {
		auto pattern_idx = pump.speed_pattern()->EN_index();

		auto curr_dv = start_dv;
		for (auto t=1; t <= pgo_dv::size; ++t, ++curr_dv ) {
			double value = 0.0;
			if (*curr_dv > (double)i) {
				value = 1.0;	
			}

			int errorcode = EN_setpatternvalue(
				anyt_wds.ph(),
				pattern_idx,
				t,
				value
			);
			assert(errorcode <= 100);
		}
		assert(curr_dv == end_dv);

		++i;
	}

	return;
}

auto pgo_dv::cost_energy_per_day(
	const WDS &anytown
) -> double
{
    double total_ene_cost_per_day = 0.0;
	for (const auto& [id, pump] : anytown.pumps() )
	{
		unsigned long t_prec = 0;
		double power_kW_prec = 0.0;
		// at time t, I should multiply the instant energy at t until t+1, or with this single for loop shift by one all indeces
		for (const auto& [t, power_kW] : pump.instant_energy() )
		{
			total_ene_cost_per_day += power_kW_prec * (t - t_prec)/bevarmejo::k_sec_per_hour * bevarmejo::anytown::energy_cost_kWh ; 
			t_prec = t;
			power_kW_prec = power_kW;
		}
	}
	return total_ene_cost_per_day;
}

void pgo_dv::reset_dv_pumps(
	WDS& anytown,
	std::vector<double>::const_iterator start_dv,
    std::vector<double>::const_iterator end_dv)
{
	// This dection variable always overwrite the data, so there is no need to 
	// revert its changes.
	return;
}

//==============================================================================
// Constructors, special member functions, and construction helpers
//==============================================================================

Problem::Problem(
    std::string_view a_formulation_str,
    const Json& settings,
    const bemeio::Paths &lookup_paths
) :
    inherithed(),
    m_formulation(),
    m_additional_capital_cost(0.0),
    m_reliability_obj_func_formulation(),
    m_max_velocity_m_per_s(std::numeric_limits<double>::infinity()),
    m_ds_failed_sols(0),
    m_ds_unsati_sols(0),
    m_has_design(false),
    m_exi_pipes_formulation(),
    m_exi_pipe_options(anytown::exi_pipe_options),
    m_old_HW_coeffs(),
    m_new_pipe_options(anytown::new_pipe_options),
    m_new_tanks_formulation(),
    m_tank_options(anytown::tank_options),
    m_has_operations(false),
    // m_algo(),
    // m_pop(),
    m_wds_base_eps(),
    m_wds_base_eps_filename(),
    m_eps_settings(),
	m_wds_base_mrs(),
	m_wds_base_mrs_filename(),
    m_mrs_settings(),
    m_wds_base_ff(),
    m_wds_base_ff_filename(),
    m_ffs_settings(),
    m_timings(),
	m_dvs_counters()
{
    if (a_formulation_str == io::value::rehab_f1) {
        m_formulation = Formulation::rehab_f1;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::FarmaniEtAl2005;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = false;
        extra_info(io::other::rehab_f1_exinfo);
    }
    else if (a_formulation_str == io::value::mixed_f1) {
        m_formulation = Formulation::mixed_f1;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::FarmaniEtAl2005;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = true;
        extra_info(io::other::mixed_f1_exinfo);
    }
    else if (a_formulation_str == io::value::opertns_f1) {
        m_formulation = Formulation::opertns_f1;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined;
        m_has_design = false;
        m_has_operations = true;
        extra_info(io::other::opertns_f1_exinfo);
    }
    else if (a_formulation_str == io::value::twoph_f1) {
        m_formulation = Formulation::twoph_f1;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::FarmaniEtAl2005;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = false;
        extra_info(io::other::twoph_f1_exinfo);
        beme_throw(std::invalid_argument, "Impossible to construct the anytown Problem.",
            "Formulation 1 of two-phase problem is not supported anymore.");
    }
    else if (a_formulation_str == io::value::rehab_f2) {
        m_formulation = Formulation::rehab_f2;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = false;
        extra_info(io::other::rehab_f2_exinfo);
    }
    else if (a_formulation_str == io::value::mixed_f2) {
        m_formulation = Formulation::mixed_f2;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = true;
        extra_info(io::other::mixed_f2_exinfo);
    }
    else if (a_formulation_str == io::value::rehab_f3) {
        m_formulation = Formulation::rehab_f3;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = false;
        extra_info(io::other::rehab_f3_exinfo);
    }
    else if (a_formulation_str == io::value::mixed_f3) {
        m_formulation = Formulation::mixed_f3;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = true;
        extra_info(io::other::mixed_f3_exinfo);
    }
    else if (a_formulation_str == io::value::rehab_f4) {
        m_formulation = Formulation::rehab_f4;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = false;
        extra_info(io::other::rehab_f4_exinfo);
    }
    else if (a_formulation_str == io::value::mixed_f4) {
        m_formulation = Formulation::mixed_f4;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::Simple;
        m_has_operations = true;
        extra_info(io::other::mixed_f4_exinfo);
    }
    else if (a_formulation_str == io::value::rehab_f5) {
        m_formulation = Formulation::rehab_f5;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::FarmaniEtAl2005;
        m_has_operations = false;
        extra_info(io::other::rehab_f5_exinfo);
    }
    else if (a_formulation_str == io::value::mixed_f5) {
        m_formulation = Formulation::mixed_f5;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::FarmaniEtAl2005;
        m_has_operations = true;
        extra_info(io::other::mixed_f5_exinfo);
    }
    else if (a_formulation_str == io::value::rehab_f6) {
        m_formulation = Formulation::rehab_f6;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::LocVolRisDiamH2DRatio;
        m_has_operations = false;
        extra_info(io::other::rehab_f6_exinfo);
    }
    else if (a_formulation_str == io::value::mixed_f6) {
        m_formulation = Formulation::mixed_f6;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::LocVolRisDiamH2DRatio;
        m_has_operations = true;
        extra_info(io::other::mixed_f6_exinfo);
    }
    else if (a_formulation_str == io::value::opertns_f2) {
        m_formulation = Formulation::opertns_f2;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = false;
        m_has_operations = true;
        extra_info(io::other::opertns_f2_exinfo);
    }
    else if (a_formulation_str == io::value::systol_hr) {
        m_formulation = Formulation::systol_hr;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::LocVolRisDiamH2DRatio;
        m_has_operations = true;
        extra_info(io::other::systol_hr_exinfo);
    }
    else if (a_formulation_str == io::value::systol_mr) {
        m_formulation = Formulation::systol_mr;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::MecSurMetHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::LocVolRisDiamH2DRatio;
        m_has_operations = false;
        extra_info(io::other::systol_mr_exinfo);
    }
    else if (a_formulation_str == io::value::systol_fr) {
        m_formulation = Formulation::systol_fr;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::FireUndDemHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::LocVolRisDiamH2DRatio;
        m_has_operations = false;
        extra_info(io::other::systol_fr_exinfo);
    }
    else if (a_formulation_str == io::value::systol_ar) {
        m_formulation = Formulation::systol_ar;
        m_reliability_obj_func_formulation = ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical;
        m_has_design = true;
        m_exi_pipes_formulation = ExistingPipesFormulation::Combined;
        m_new_tanks_formulation = NewTanksFormulation::LocVolRisDiamH2DRatio;
        m_has_operations = true;
        extra_info(io::other::systol_ar_exinfo);
    }
    else {
        beme_throw(std::invalid_argument, "Impossible to construct the anytown Problem.",
            "The provided Anytown formulation is not yet implemented.");
    }

    name(
        bemeio::other::nsp_beme +
        bemeio::other::sep_namespaces +
        problem_name + 
        bemeio::other::sep_namespaces +
        std::string(a_formulation_str)
    );

    load_networks(settings, lookup_paths);

	load_other_data(settings, lookup_paths);
	
	// We have "configured" the formulations for the various parts, we can pass this info to the adapter
	reconfigure_adapter();

} // Problem::Problem

void Problem::load_networks(
    const Json& settings, 
    const bemeio::Paths& lookup_paths
) {
    assert(settings != nullptr && io::key::eps_inp.exists_in(settings));
    auto a_inp_filepath = settings.at(io::key::eps_inp.as_in(settings)).get<fsys::path>();

    // TODO:  check if newer versions of EPANET don't have this bug anymore
    // EPANET does not load correctly the curve type, so we fix it here
    m_wds_base_eps = std::make_shared<WDS>(
        bemeio::locate_file</*log = */true>(a_inp_filepath, lookup_paths),
        [](EN_Project ph) {
            // change curve ID 2 to a pump curve
            assert(ph != nullptr);
            std::string curve_id = "2";
            int curve_idx = 0;
            int errorcode = EN_getcurveindex(ph, curve_id.c_str(), &curve_idx);
            assert(errorcode <= 100);
    
            errorcode = EN_setcurvetype(ph, curve_idx, EN_PUMP_CURVE);
            assert(errorcode <= 100);
        }
    );
    // The EPANET object was correctly created so the filepath was correct
    m_wds_base_eps_filename = a_inp_filepath.string();

    for (const auto& [id, pipe] : m_wds_base_eps->pipes()) {
        m_old_HW_coeffs.emplace(id, pipe.roughness().value());
    }

    const auto validate_HW_coeffs = [this](
        const WDS& network, const std::string& filename
    ) {
        for (const auto& [id, pipe] : network.pipes()) {
            const auto baseline = m_old_HW_coeffs.find(id);
            beme_throw_if(
                baseline == m_old_HW_coeffs.end(),
                std::invalid_argument,
                "Impossible to load the Anytown network.",
                "Pipe ID is missing from the EPS network.",
                "Input file: ", filename, ", pipe ID: ", id
            );
            beme_throw_if(
                pipe.roughness().value() != baseline->second,
                std::invalid_argument,
                "Impossible to load the Anytown network.",
                "Pipe HW coefficients must match the EPS baseline.",
                "Input file: ", filename, ", pipe ID: ", id,
                ", EPS HW coefficient: ", baseline->second,
                ", network HW coefficient: ", pipe.roughness().value()
            );
        }
    };

    // Some subnetworks are mandatory for the problem to work (existing pipes,
    // new pipes, etc). However, these subnetworks can be overwrite by the user 
    // data. Thus, we first upload all subnetworks defined inside the `at_subnets`
    // key of the settings. Then, check missing mandatory subnetwork and add
    // them with their default values.
    
    // Load the sequences of names for the subnetworks
	if (io::key::eps_subnets.exists_in(settings)) {
		// This field accepts an object with the data itself, i.e., pairs
        // ("key", vector of IDs), or a vector of strings, where strings are the
        // file path from which to upload.
        
        auto j_names = Json{};
		bemeio::expand_if_filepaths(
			settings.at(io::key::eps_subnets.as_in(settings)),
			lookup_paths,
			j_names
		);

		for (const auto& [seq_name, names_in_seq] : j_names.items()) {
			m_wds_base_eps->submit_id_sequence(
                seq_name,
                names_in_seq.get<std::vector<std::string>>());
		}
	}
	
	// Lambda to check if a mandatory ID sequence was added.
	auto has_id_sequence = [this](const auto& subnet_name) -> bool {
		for (auto&& id_seq : m_wds_base_eps->id_sequences()) {
			if (id_seq.name == subnet_name) {
				return true;
			}
		}
		return false;
	};

	if (!has_id_sequence(anytown::city_pipes_subnet_name)) {
		m_wds_base_eps->submit_id_sequence(
            anytown::city_pipes_subnet_name,
            anytown::city_pipes_el_names);
	}
	if (!has_id_sequence(anytown::exis_pipes_subnet_name)) {
		m_wds_base_eps->submit_id_sequence(
            anytown::exis_pipes_subnet_name,
            anytown::exis_pipes_el_names);
	}
	if (!has_id_sequence(anytown::new_pipes_subnet_name)) {
		m_wds_base_eps->submit_id_sequence(
            anytown::new_pipes_subnet_name,
            anytown::new_pipes_el_names);
	}
	if (!has_id_sequence(anytown::pos_tank_loc_subnet_name)) {
		m_wds_base_eps->submit_id_sequence(
            anytown::pos_tank_loc_subnet_name,
            anytown::pos_tank_loc_el_names);
	}

	// Custom made subnetworks for the temporary elements 
	if (
		m_formulation != Formulation::opertns_f1 &&
		m_formulation != Formulation::opertns_f2
	) {
		m_wds_base_eps->submit_id_sequence(label::_temp_elems);
	}

    // Prepare the simulation settings.
	long h_step = 0;
    int errorcode = EN_gettimeparam(m_wds_base_eps->ph(), EN_HYDSTEP, &h_step);
    assert(errorcode < 100);
    long horizon = 0;
    errorcode = EN_gettimeparam(m_wds_base_eps->ph(), EN_DURATION, &horizon);
    assert(errorcode < 100);

	m_eps_settings.resolution(h_step).horizon(horizon);

    long r_step = 0;
    errorcode = EN_gettimeparam(m_wds_base_eps->ph(), EN_REPORTSTEP, &r_step);
    assert(errorcode < 100);

    m_eps_settings.report_resolution(r_step);

    if (
        m_formulation == Formulation::systol_mr ||
        m_formulation == Formulation::systol_ar
    ) {
		bool use_file_time_p = false;
		if(io::key::mrs_inp.exists_in(settings)) {
			a_inp_filepath = settings.at(io::key::mrs_inp.as_in(settings)).get<fsys::path>();
			m_wds_base_mrs_filename = a_inp_filepath.string();
			use_file_time_p = true;
		}

		m_wds_base_mrs = std::make_shared<WDS>(
			bemeio::locate_file</*log = */true>(a_inp_filepath, lookup_paths),
			[](EN_Project ph) {
				// change curve ID 2 to a pump curve
				assert(ph != nullptr);
				std::string curve_id = "2";
				int curve_idx = 0;
				int errorcode = EN_getcurveindex(ph, curve_id.c_str(), &curve_idx);
				assert(errorcode <= 100);

				errorcode = EN_setcurvetype(ph, curve_idx, EN_PUMP_CURVE);
				assert(errorcode <= 100);
			}
		);

        validate_HW_coeffs(*m_wds_base_mrs, a_inp_filepath.string());

		for (const auto& [name, sequence] : m_wds_base_eps->id_sequences()) {
			m_wds_base_mrs->submit_id_sequence(name, sequence);
		}

		// Without an explicit MRS file, simulate peak demand instantaneously.
		double mrs_dem_mult = bevarmejo::anytown::peak_flow_multiplier;
		horizon = 0;

		if( use_file_time_p ) {
			int errorcode = EN_gettimeparam(m_wds_base_mrs->ph(), EN_HYDSTEP, &h_step);
			assert(errorcode < 100);
			errorcode = EN_gettimeparam(m_wds_base_mrs->ph(), EN_DURATION, &horizon);
			assert(errorcode < 100);
			errorcode = EN_gettimeparam(m_wds_base_mrs->ph(), EN_REPORTSTEP, &r_step);
			assert(errorcode < 100);
			errorcode = EN_getoption(m_wds_base_mrs->ph(), EN_DEMANDMULT, &mrs_dem_mult);
			assert(errorcode < 100);
		}
		m_mrs_settings.demand_multiplier(mrs_dem_mult)
			.report_resolution(r_step)
			.resolution(h_step)
			.horizon(horizon);
    }

    if (
        m_formulation == Formulation::systol_fr ||
        m_formulation == Formulation::systol_ar
    ) {
        // Upload the second network and do more or less the same actions
        assert(io::key::ff_inp.exists_in(settings));
        a_inp_filepath = settings.at(io::key::ff_inp.as_in(settings)).get<fsys::path>();

        m_wds_base_ff = std::make_shared<WDS>(
            bemeio::locate_file</*log = */true>(a_inp_filepath, lookup_paths),
            [](EN_Project ph) {
                // change curve ID 2 to a pump curve
                assert(ph != nullptr);
                std::string curve_id = "2";
                int curve_idx = 0;
                int errorcode = EN_getcurveindex(ph, curve_id.c_str(), &curve_idx);
                assert(errorcode <= 100);
        
                errorcode = EN_setcurvetype(ph, curve_idx, EN_PUMP_CURVE);
                assert(errorcode <= 100);
            }
        );

        m_wds_base_ff_filename = a_inp_filepath.string();
        validate_HW_coeffs(*m_wds_base_ff, m_wds_base_ff_filename);

		for (const auto& [name, sequence] : m_wds_base_eps->id_sequences()) {
			m_wds_base_ff->submit_id_sequence(name, sequence);
		}

        errorcode = EN_gettimeparam(m_wds_base_ff->ph(), EN_HYDSTEP, &h_step);
        assert(errorcode < 100);
        errorcode = EN_gettimeparam(m_wds_base_ff->ph(), EN_DURATION, &horizon);
        assert(errorcode < 100);
        errorcode = EN_gettimeparam(m_wds_base_ff->ph(), EN_REPORTSTEP, &r_step);
        assert(errorcode < 100);

        // We don't put the 1.3 multiplier because we expect the inp file to 
        // have done that already. Otherwise, we would need to add the fireflow
        // divided by 1.3.
        m_ffs_settings.report_resolution(r_step)
            .pressure_driven_analysis(
				0.0,
				anytown::min_pressure_fireflow_psi/PSIperFT*MperFT,
				0.5
			)
            .resolution(h_step)
            .horizon(horizon);
    }
} // Problem::load_networks

void Problem::load_other_data(
    const Json& settings,
    const bemeio::Paths& lookup_paths
) {
	// Optional values modifying the problem's behaviour.
	// They are all default initialized in the Problem constructor, but can be
    // overwritten by the settings file.
	
	assert(settings != nullptr);

	if (io::key::exi_pipe_opts.exists_in(settings)) {
		auto j = Json{};
		bemeio::expand_if_filepath(
			settings.at(io::key::exi_pipe_opts.as_in(settings)),
			lookup_paths,
			j
		);
		
		m_exi_pipe_options = j.get<std::vector<anytown::exi_pipe_option>>();
	}

	if (io::key::new_pipe_opts.exists_in(settings)) {
		auto j = Json{};
		bemeio::expand_if_filepath(
			settings.at(io::key::new_pipe_opts.as_in(settings)),
			lookup_paths,
			j
		);
	
		m_new_pipe_options = j.get<std::vector<anytown::new_pipe_option>>();
	}
	
	if (io::key::tank_opts.exists_in(settings)) {
		auto j = Json{};
		bemeio::expand_if_filepath(
			settings.at(io::key::tank_opts.as_in(settings)),
			lookup_paths,
			j
		);
		
		m_tank_options = j.get<std::vector<anytown::tank_option>>();
	}

	if (!m_has_operations && m_formulation != Formulation::twoph_f1)
	{
		auto operations = std::vector<double> (
			pump_group_operations.begin(),
			pump_group_operations.end()
		);

		if (io::key::opers.exists_in(settings)) {
			auto j = Json{}; // Json for the operations
			bemeio::expand_if_filepath(
				settings.at(io::key::opers.as_in(settings)),
				lookup_paths,
				j
			);

			operations = j.get<std::vector<double>>();
			assert(operations.size() == pgo_dv::size);
		}

		// Set up the operations if it doesn't need to optimize them.
		auto set_pump_group_opers = [&operations](WDS& a_wds) {
			assert(a_wds.n_pumps() == 3);
			for (int i = 0; i < 3; ++i) {
				// no need to go through the pumps, I know the pattern ID
				int pattern_idx = 0;
				int errorcode = EN_getpatternindex(
					a_wds.ph(),
					std::to_string(i+2).c_str(),
					&pattern_idx
				);
				assert(errorcode <= 100);

				std::vector<double> temp(pgo_dv::size, 0.0);
				for (int j = 0; j < pgo_dv::size; ++j) {
					temp[j] = operations[j] > i ? 1.0 : 0.0;
				}

				errorcode = EN_setpattern(
					a_wds.ph(),
					pattern_idx,
					temp.data(), temp.size()
				);
				assert(errorcode <= 100);
			}
		};
		set_pump_group_opers(*m_wds_base_eps);
		if (m_wds_base_mrs && m_wds_base_mrs_filename.empty()) {
            set_pump_group_opers(*m_wds_base_mrs);
        }
    }

	if (io::key::max_vel.exists_in(settings)) {
		m_max_velocity_m_per_s = settings[io::key::max_vel.as_in(settings)];
	}

	if (io::key::cap_cost.exists_in(settings)) {
		m_additional_capital_cost = settings[io::key::cap_cost.as_in(settings)];
	}

	if (io::key::ds_fail_sols.exists_in(settings)) {
		m_ds_failed_sols = settings[io::key::ds_fail_sols.as_in(settings)];
	}

	if (io::key::ds_unsat_sols.exists_in(settings)) {
		m_ds_unsati_sols = settings[io::key::ds_unsat_sols.as_in(settings)];
	}

	if (m_formulation == Formulation::twoph_f1) {
		/*
		// Prepare the internal optimization problem 
		assert(settings.contains("Internal optimization") && settings["Internal optimization"].contains("UDA")
		&& settings["Internal optimization"].contains("UDP") && settings["Internal optimization"].contains("Population") );
		auto uda = settings["Internal optimization"]["UDA"];
		auto udp = settings["Internal optimization"]["UDP"];
		auto udpop = settings["Internal optimization"]["Population"];

		// this is nasty but as of now it will work // I am not passing any info for now 
		assert(udpop.contains(label::_report_gen_sh));
		assert(uda.contains(label::_name) && uda[label::_name] == "nsga2");
		m_algo = pagmo::algorithm( bevarmejo::Nsga2( Json{ {label::_report_gen_sh, udpop[label::_report_gen_sh] } } ) );

		assert(udp.contains(label::_name) && udp[label::_name] == "bevarmejo::anytown::operations::f1" && udp.contains(label::_params));
		pagmo::problem prob{ Problem(Formulation::opertns_f1, udp[label::_params], lookup_paths)};
		
		assert(udpop.contains(label::_size));
		m_pop = pagmo::population( prob, udpop[label::_size].get<unsigned int>()-2u ); // -2 because I will manually add the two extreme solutions (the bounds)
		m_pop.push_back(prob.get_bounds().first); // all zero operations not running 
		m_pop.push_back(prob.get_bounds().second); // all operations running at max
		*/
	}

} // Problem::load_other_data()

//==============================================================================
// Decision variables
//==============================================================================
void Problem::_apply_dv(const std::vector<double>& dvs) const {
	bemeio::ScopedPhase _{
		m_timings[static_cast<std::size_t>(FitnessPhases::ApplyDv)]
	};
	
    for (const auto& wds : water_distribution_systems()) {
        wds->cache_indices();
    }

    // Select a method and size for each gene, then apply the same DV slice to
    // each network. Gene sizes come from the EPS network, so all networks must
    // have the same subnetworks in the same order.
    
    using DvIterator = std::vector<double>::const_iterator;
    using ApplyGene = std::function<void(WDS&, DvIterator, DvIterator)>;

    ApplyGene gene_method;
    auto curr_dv = dvs.begin();
    std::size_t subnet_size = 0;
    std::size_t gene_size = 0;

    if (m_has_design) {
//------------------------------------------------------------------------------
// Existing pipes:
            subnet_size = m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name).size();
            switch (m_exi_pipes_formulation) {
                case ExistingPipesFormulation::FarmaniEtAl2005:
                    gene_size = fep1::dv_size*subnet_size;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fep1::apply_dv_exis_pipes(
                            network,
                            first,
                            last,
                            m_exi_pipe_options,
                            m_dvs_counters.cleaned_pipes,
                            m_dvs_counters.duplicated_pipes
                        );
                    };
                    break;
                
                case ExistingPipesFormulation::Combined:
                    gene_size = fep2::dv_size*subnet_size;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fep2::apply_dv_exis_pipes(
                            network,
                            first,
                            last,
                            m_exi_pipe_options,
                            m_dvs_counters.cleaned_pipes,
                            m_dvs_counters.duplicated_pipes
                        );
                    };
                    break;
                
                default:
                    beme_throw(std::logic_error, "Unhandled existing pipes formulation.",
                        "Implement the missing case.");
            }

            for (const auto& wds : water_distribution_systems()) {
                gene_method(*wds, curr_dv, curr_dv+gene_size);
            }
            curr_dv += gene_size;

//------------------------------------------------------------------------------
// New pipes:
            subnet_size = m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name).size();
            gene_size = fnp1::dv_size*subnet_size;
            gene_method = [this](
                WDS& network, DvIterator first, DvIterator last
            ) {
                fnp1::apply_dv_new_pipes(
                    network,
                    first,
                    last,
                    m_new_pipe_options,
                    m_dvs_counters.new_pipes
                );
            };

            for (const auto& wds : water_distribution_systems()) {
                gene_method(*wds, curr_dv, curr_dv+gene_size);
            }
            curr_dv += gene_size;

//------------------------------------------------------------------------------
// New tanks:
            switch (m_new_tanks_formulation) {
                case NewTanksFormulation::Simple:
                    gene_size = fnt1::dv_size*max_n_installable_tanks;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fnt1::apply_dv_tanks(
                            network,
                            first,
                            last,
                            m_tank_options,
                            m_dvs_counters.new_tanks
                        );
                    };
                    break;

                case NewTanksFormulation::FarmaniEtAl2005:
                    gene_size = fnt2::dv_size*max_n_installable_tanks;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fnt2::apply_dv_tanks(
                            network,
                            first,
                            last,
                            m_new_pipe_options,
                            m_dvs_counters.new_tanks
                        );
                    };
                    break;

                case NewTanksFormulation::LocVolRisDiamH2DRatio:
                    gene_size = fnt3::dv_size*max_n_installable_tanks;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fnt3::apply_dv_tanks(
                            network,
                            first,
                            last,
                            m_tank_options,
                            m_new_pipe_options,
                            m_dvs_counters.new_tanks
                        );
                    };
                    break;

                default:
                    beme_throw(std::logic_error, "Unhandled new tanks formulation.",
                        "Implement the missing case.");
            }

            for (const auto& wds : water_distribution_systems()) {
                gene_method(*wds, curr_dv, curr_dv+gene_size);
            }
            curr_dv += gene_size;

            if (m_wds_base_ff) {
                // Allow fireflow simulations to use the emergency tank volume.
                // EPANET treats minimum level and volume as independent values.
                m_wds_base_ff->cache_indices();
                auto& temp_elems = m_wds_base_ff->id_sequence(label::_temp_elems);
                for (std::size_t i = max_n_installable_tanks; i; --i) {
                    auto tank_id = std::string("T") + std::to_string(i-1);
                    if (temp_elems.contains(tank_id)) {
                        auto& tank = m_wds_base_ff->tank(tank_id);
                        int errorcode = EN_setnodevalue(
                            m_wds_base_ff->ph(), tank.EN_index(), EN_MINLEVEL, 0.0
                        );
                        beme_throw_if_EN_error(errorcode, "Impossible to adjust fireflow tank.",
                            "Could not set the minimum level.", "Tank ID: ", tank_id);

                        errorcode = EN_setnodevalue(
                            m_wds_base_ff->ph(), tank.EN_index(), EN_MINVOLUME, 0.0
                        );
                        beme_throw_if_EN_error(errorcode, "Impossible to adjust fireflow tank.",
                            "Could not set the minimum volume.", "Tank ID: ", tank_id);

                        tank.min_level(0.0);
                        tank.min_volume(0.0);
                    }
                }
            }
	} // if has design

//------------------------------------------------------------------------------
// Operations:
    if (m_has_operations) {
		gene_size = pgo_dv::size;
        gene_method = [this](
            WDS& network, DvIterator first, DvIterator last
        ) {
            pgo_dv::apply_dv_pumps(
                network,
                first,
                last
            );
        };

        // Operations are only applied to the EPS network!
        gene_method(*m_wds_base_eps, curr_dv, curr_dv+gene_size);

		// Except when the WDS for MRS comes from the same inp...
		if(
			m_wds_base_mrs != nullptr && 
			m_wds_base_mrs_filename.empty()
		) {
			gene_method(*m_wds_base_mrs, curr_dv, curr_dv+gene_size);
		}

		curr_dv += gene_size;
	}

} // Problem::apply_dv

/* LEGACY CODE FROM twoph
if(m_formulation == Formulation::twoph_f1)
{
    // Forward these changes also to the internal optimization problem
    auto udp = m_pop.get_problem().extract<bevarmejo::anytown::Problem>();
    assert(udp != nullptr);
    udp->m_anytown = this->m_anytown;

    // I need to force the re-evaluation of the current solutions in the population
    // So I create a "new population", that has the same elements of the previous one,
    // but now, since the problem has changed, it will re-evaluate the solutions.
    // I will then replace the old population with the new one.
    // Super light to copy the internal problem as it only has the internal shared pointer to the network
    pagmo::population new_pop( *udp *//*, pop_size = 0, seed = m_pop.get_seed() */
    /*
    ); 
    for (const auto& dv: m_pop.get_x()) {
        new_pop.push_back(dv);
    }
    m_pop = std::move(new_pop);

    // Run the internal optimization problem which evolve n solutions m times
    m_pop = m_algo.evolve(m_pop);

    // The best solution is the one that minimizes the second objective function
    // of the internal optimization problem (Pressure deficit). Ideally, after a
    // while this is like a Single Objective problem trying to minimize cost.
    auto dvs_internal = m_pop.get_x();
    auto fvs_internal = m_pop.get_f();
    std::vector<std::size_t> idx(fvs_internal.size());
    std::iota(idx.begin(), idx.end(), 0u);
    std::sort(idx.begin(), idx.end(), [&fvs_internal] (auto a, auto b) {return fvs_internal[a][1] < fvs_internal[b][1];});
    
    // To calculate the reliability index, since I lost the results in the internal optimization
    // I have to apply the selected pattern to the network and run the simulation again. 
    apply_dv_pumps(*m_anytown, m_pop.get_x().at(idx.front()));
    return;	
}
*/

auto Problem::_save_inps() const -> void {
	auto orig_filename_stem = fsys::path(m_wds_base_eps_filename).stem().string();
		
	auto out_file = fsys::current_path()/fsys::path(
		inp_base_filename() +
		bemeio::other::sep_beme_filenames +
		orig_filename_stem +
		bemeio::other::sep_beme_filenames +
		"EPS" +
		bemeio::other::sep_beme_filenames +
		"0" +
		bemeio::other::ext_inp
	);

	sim::solvers::epanet::save_inp(
		*m_wds_base_eps,
		m_eps_settings,
		out_file
	);

	if(
		m_formulation == Formulation::systol_mr ||
		m_formulation == Formulation::systol_ar
	) {
		if( ! m_wds_base_mrs_filename.empty() ) {
			orig_filename_stem = fsys::path(m_wds_base_mrs_filename).stem().string();
		}

		out_file = fsys::current_path()/fsys::path(
			inp_base_filename() +
			bemeio::other::sep_beme_filenames +
			orig_filename_stem +
			bemeio::other::sep_beme_filenames +
			"MRS" +
			bemeio::other::sep_beme_filenames +
			"0" +
			bemeio::other::ext_inp
		);

		sim::solvers::epanet::save_inp(
			*m_wds_base_mrs,
			m_mrs_settings,
			out_file
		);
	}

	if (
		m_formulation == Formulation::systol_fr ||
		m_formulation == Formulation::systol_ar
	) {

		orig_filename_stem = fsys::path(m_wds_base_ff_filename).stem().string();

		for (const auto& ff_test : anytown::fireflow_test_values) {

			out_file = fsys::current_path()/fsys::path(
                inp_base_filename() + 
                bemeio::other::sep_beme_filenames +
                orig_filename_stem +
                bemeio::other::sep_beme_filenames +
                "FF-" + std::string(ff_test.junction_name) + 
                bemeio::other::sep_beme_filenames +
                "0" +
                bemeio::other::ext_inp
            );

			apply_fireflow_scenario(*m_wds_base_ff, ff_test);

			sim::solvers::epanet::save_inp(
				*m_wds_base_ff,
				m_ffs_settings,
				out_file
			);

			reset_fireflow_scenario(*m_wds_base_ff, ff_test);
		}
	}
}

auto Problem::_compute_metrics(
	const std::vector<double>& dvs
) const -> CachedMetrics {
	
	bemeio::ScopedPhase _{
		m_timings[static_cast<std::size_t>(FitnessPhases::ComputeMetrics)]
	};

	CachedMetrics cms{};

	const auto eps_res = sim::solvers::epanet::solve_hydraulics(
		*m_wds_base_eps,
		m_eps_settings
	);

	cms.capex = compute_capex(dvs, *this, cms);

	cms.opex_per_day = pgo_dv::cost_energy_per_day(*m_wds_base_eps);
	
	cms.share_unsuccess_steps_eps = share_unsuccessful_steps(eps_res);

	if (cms.share_unsuccess_steps_eps > 0.0)
		return cms;

	cms.norm_mean_pressure_def_eps = mean_pressure_deficit(
		*m_wds_base_eps,
		anytown::min_pressure_psi*MperFT/PSIperFT
	);

	cms.norm_max_velocity_dev_eps = max_velocity_violation(
		*m_wds_base_eps,
		m_max_velocity_m_per_s
	);

	cms.mean_tri_eps = mean_todini_resilience_index(
		*m_wds_base_eps,
		anytown::min_pressure_psi*MperFT/PSIperFT
	);

	if (
		cms.norm_mean_pressure_def_eps > 0.0 ||
		cms.norm_max_velocity_dev_eps > 0.0
	) {
		return cms;
	}

	if (
		m_formulation == Formulation::systol_mr ||
		m_formulation == Formulation::systol_ar
	) {
		const auto mrs_res = sim::solvers::epanet::solve_hydraulics(
			*m_wds_base_mrs,
			m_mrs_settings
		);

		cms.share_unsuccess_steps_mrs = share_unsuccessful_steps(mrs_res);

		cms.mean_mre_mrs = mean_mre(*m_wds_base_mrs, mrs_res);
	}

	if (
		m_formulation == Formulation::systol_fr ||
		m_formulation == Formulation::systol_ar
	) {
		unsigned int ff_test_idx = 0;
		for (const auto& ff_test : anytown::fireflow_test_values) {
			// 1. Apply the additional demand;
			// 2. simulate;
			// 3. extract the values of total supply and demand, add the 
			//    contribution to the reliability;
			// 4. remove the additional demand.

			apply_fireflow_scenario(*m_wds_base_ff, ff_test);

			const auto ffs_res = sim::solvers::epanet::solve_hydraulics(
				*m_wds_base_ff,
				m_ffs_settings
			);
			
			cms.share_unsuccess_steps_ffs[ff_test_idx] = share_unsuccessful_steps(
				ffs_res
			);

			cms.total_w_demand_ffs[ff_test_idx] = eval::metrics::total_water_demand(
				*m_wds_base_ff
			).integrate_forward();
				
			cms.total_w_consumption_ffs[ff_test_idx] = eval::metrics::total_water_consumption(
				*m_wds_base_ff
			).integrate_forward();

			reset_fireflow_scenario(*m_wds_base_ff, ff_test);

			ff_test_idx += 1;
		}
	}

	return cms;
}

auto Problem::_compute_fitness(
	const CachedMetrics& cms
) const -> std::vector<double> {
	bemeio::ScopedPhase _{
		m_timings[static_cast<std::size_t>(FitnessPhases::ComputeFitness)]
	};

	std::vector<double> fv(
        get_nobj()+get_nec()+get_nic(),
        std::numeric_limits<double>::max()
    );

	if( m_formulation == Formulation::opertns_f1 ) {
		fv[0] = cms.opex_per_day;
	}
	else {
		fv[0] = -bevarmejo::net_present_value(
			cms.capex,
			anytown::discount_rate,
			- cms.opex_per_day * k_days_ina_year,
			anytown::amortization_years
		);
	}

	// Second objective is the of_reliability, based on the formulation
	switch (m_reliability_obj_func_formulation) {
		case ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined:
			fv[1] = fr1::of_reliability(
				cms.mean_tri_eps,
				cms.norm_mean_pressure_def_eps
			);
			break;

		case ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical:
			fv[1] = fr2::of_reliability(
				cms.share_unsuccess_steps_eps,
				m_ds_failed_sols,
				cms.norm_mean_pressure_def_eps,
				cms.norm_max_velocity_dev_eps,
				m_ds_unsati_sols,
				cms.mean_tri_eps
			);
			break;

		case ReliabilityObjectiveFunctionFormulation::MecSurMetHierarchical: 
			fv[1] = fr3::of_reliability(
				cms.share_unsuccess_steps_eps,
				m_ds_failed_sols,
				cms.norm_mean_pressure_def_eps,
				cms.norm_max_velocity_dev_eps,
				m_ds_unsati_sols,
				cms.share_unsuccess_steps_mrs,
				cms.mean_mre_mrs
			);
			break;
		
		case ReliabilityObjectiveFunctionFormulation::FireUndDemHierarchical:
			fv[1] = fr4::of_reliability(
				cms.share_unsuccess_steps_eps,
				m_ds_failed_sols,
				cms.norm_mean_pressure_def_eps,
				cms.norm_max_velocity_dev_eps,
				m_ds_unsati_sols,
				cms.share_unsuccess_steps_ffs,
				cms.total_w_consumption_ffs,
				cms.total_w_demand_ffs
			);
			break;
		
		default:
			beme_throw(std::logic_error, "Unhandled reliability objective function formulation.",
				"Implement the missing case.");
	} // switch second objective

	if( m_formulation == Formulation::systol_ar ) {
		if( fv[1] > 0.0 ) {
			fv[2] = 0.0;
			fv[3] = 0.0;
		}
		else {
			fv[2] = - cms.mean_mre_mrs;

			fv[3] = - mean_cons_dem_ratio(
				cms.share_unsuccess_steps_ffs,
				cms.total_w_consumption_ffs,
				cms.total_w_demand_ffs
			);
		}
	}

	return fv;
}

auto Problem::_reset_dv(const std::vector<double>& dvs) const -> void {
	bemeio::ScopedPhase _{
		m_timings[static_cast<std::size_t>(FitnessPhases::ResetDv)]
	};

    for (const auto& wds : water_distribution_systems()) {
        wds->cache_indices();
    }

    using DvIterator = std::vector<double>::const_iterator;
    using ResetGene = std::function<void(WDS&, DvIterator, DvIterator)>;

    ResetGene gene_method;
    auto curr_dv = dvs.begin();
    std::size_t subnet_size = 0;
    std::size_t gene_size = 0;

    if (m_has_design) {
//------------------------------------------------------------------------------
// Existing pipes:
            subnet_size = m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name).size();
            switch (m_exi_pipes_formulation) {
                case ExistingPipesFormulation::FarmaniEtAl2005:
                    gene_size = fep1::dv_size*subnet_size;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fep1::reset_dv_exis_pipes(
                            network,
                            first,
                            last,
                            m_old_HW_coeffs
                        );
                    };
                    break;

                case ExistingPipesFormulation::Combined:
                    gene_size = fep2::dv_size*subnet_size;
                    gene_method = [this](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fep2::reset_dv_exis_pipes(
                            network,
                            first,
                            last,
                            m_old_HW_coeffs
                        );
                    };
                    break;

                default:
                    beme_throw(std::logic_error, "Unhandled existing pipes formulation.",
                        "Implement the missing case.");
            }

            for (const auto& wds : water_distribution_systems()) {
                gene_method(*wds, curr_dv, curr_dv+gene_size);
            }
            curr_dv += gene_size;

//------------------------------------------------------------------------------
// New pipes:
            subnet_size = m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name).size();
            gene_size = fnp1::dv_size*subnet_size;
            gene_method = [](
                WDS& network, DvIterator first, DvIterator last
            ) {
                fnp1::reset_dv_new_pipes(network, first, last);
            };

            for (const auto& wds : water_distribution_systems()) {
                gene_method(*wds, curr_dv, curr_dv+gene_size);
            }
            curr_dv += gene_size;

//------------------------------------------------------------------------------
// New tanks:
            switch (m_new_tanks_formulation) {
                case NewTanksFormulation::Simple:
                    gene_size = fnt1::dv_size*max_n_installable_tanks;
                    gene_method = [](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fnt1::reset_dv_tanks(network, first, last);
                    };
                    break;

                case NewTanksFormulation::FarmaniEtAl2005:
                    gene_size = fnt2::dv_size*max_n_installable_tanks;
                    gene_method = [](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fnt2::reset_dv_tanks(network, first, last);
                    };
                    break;

                case NewTanksFormulation::LocVolRisDiamH2DRatio:
                    gene_size = fnt3::dv_size*max_n_installable_tanks;
                    gene_method = [](
                        WDS& network, DvIterator first, DvIterator last
                    ) {
                        fnt3::reset_dv_tanks(network, first, last);
                    };
                    break;

                default:
                    beme_throw(std::logic_error, "Unhandled new tanks formulation.",
                        "Implement the missing case.");
            }

            for (const auto& wds : water_distribution_systems()) {
                gene_method(*wds, curr_dv, curr_dv+gene_size);
            }
            curr_dv += gene_size;
    } // if has design

//------------------------------------------------------------------------------
// Operations:
    if (m_has_operations) {
		gene_size = pgo_dv::size;
        gene_method = [](
            WDS& network, DvIterator first, DvIterator last
        ) {
            pgo_dv::reset_dv_pumps(network, first, last);
        };

        // Operations are only reset on the EPS network! 
        gene_method(*m_wds_base_eps, curr_dv, curr_dv+gene_size);

		// Except when the WDS for MRS comes from the same inp...
		if(
			m_wds_base_mrs != nullptr && 
			m_wds_base_mrs_filename.empty()
		) {
			gene_method(*m_wds_base_mrs, curr_dv, curr_dv+gene_size);
		}

		curr_dv += gene_size;
	}
} // Problem::reset_dv

auto Problem::get_continuous_dvs_mask() const -> std::vector<bool> {
    auto mask = std::vector<bool>();

    if (m_has_design) {
        // Existing pipes
        std::size_t subnet_size = m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name).size();
        for (std::size_t i = 0; i < subnet_size; ++i) {
            switch (m_exi_pipes_formulation)
            {
                case ExistingPipesFormulation::FarmaniEtAl2005:
                    mask.insert(mask.end(),
                        fep1::dv_continous_mask.begin(),
                        fep1::dv_continous_mask.end()
                    );
                    break;
                case ExistingPipesFormulation::Combined:
                    mask.insert(mask.end(),
                        fep2::dv_continous_mask.begin(),
                        fep2::dv_continous_mask.end()
                    );
                    break;
                default:
                    beme_throw(std::logic_error, "Unhandled existing pipes formulation.",
                        "Implement the missing case.");
            }
        }

        // New pipes
        subnet_size = m_wds_base_eps->subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name).size();
        for (std::size_t i = 0; i < subnet_size; ++i) {
            mask.insert(mask.end(),
                fnp1::dv_continous_mask.begin(),
                fnp1::dv_continous_mask.end()
            );
        }

        // New tanks
        for (std::size_t i = 0; i < max_n_installable_tanks; ++i) {
            switch (m_new_tanks_formulation)
            {
                case NewTanksFormulation::Simple:
                    mask.insert(mask.end(),
                        fnt1::dv_continous_mask.begin(),
                        fnt1::dv_continous_mask.end()
                    );
                    break;
                case NewTanksFormulation::FarmaniEtAl2005:
                    mask.insert(mask.end(),
                        fnt2::dv_continous_mask.begin(),
                        fnt2::dv_continous_mask.end()
                    );
                    break;
                case NewTanksFormulation::LocVolRisDiamH2DRatio:
                    mask.insert(mask.end(),
                        fnt3::dv_continous_mask.begin(),
                        fnt3::dv_continous_mask.end()
                    );
                    break;
                default:
                    beme_throw(std::logic_error, "Unhandled new tanks formulation.",
                        "Implement the missing case.");
            }
        }
    }

    if (m_has_operations) {
        mask.insert(mask.end(),
            pgo_dv::is_continous_mask.begin(),
            pgo_dv::is_continous_mask.end()
        );
    }

    return mask;
}

auto Problem::water_distribution_systems() const -> std::vector<std::shared_ptr<WDS>> {
    std::vector<std::shared_ptr<WDS>> nets{m_wds_base_eps};
	if (m_wds_base_mrs) {
		nets.push_back(m_wds_base_mrs);
	}
    if (m_wds_base_ff) {
        nets.push_back(m_wds_base_ff);
    }
    return nets;
}

//==============================================================================
// Pagmo problem interface
//==============================================================================

//------------------------------------------------------------------------------
// Optional
//------------------------------------------------------------------------------

auto Problem::get_nobj() const -> std::vector<double>::size_type {
    if (m_formulation == Formulation::systol_ar) {
        return 4ul;
    }

    return 2ul;
}

auto Problem::get_nec() const -> std::vector<double>::size_type {
	return 0ul;
}

auto Problem::get_nic() const -> std::vector<double>::size_type {
	return 0ul;
}

//------------------------------------------------------------------------------
// Mandatory
//------------------------------------------------------------------------------
auto Problem::fitness(
	const std::vector<double>& pagmo_dv
) const -> std::vector<double> {
    // First thing first reconvert back from the pagmo ordering to the beme one.
    // Then, we can apply the dvs to the object.
	const auto dvs = adapter().from_pagmo_to_beme(pagmo_dv);

    apply_dv(dvs);

	const auto cm = _compute_metrics(dvs);

	const auto fv = _compute_fitness(cm);

    // // First objective is always cost for all formulations.
	// fitv[0] = fc1::of_cost(dvs, *this, cm);
	
	// // Second objective is the of_reliability, based on the formulation
	// switch (m_reliability_obj_func_formulation) {

    // case ReliabilityObjectiveFunctionFormulation::TodRelIdxCombined:
    //     fitv[1] = fr1::of_reliability(*m_wds_base_eps);
    //     break;

    // case ReliabilityObjectiveFunctionFormulation::TodRelIdxHierarchical:
    //     fitv[1] = fr2::of_reliability(
    //         *m_wds_base_eps,
    //         eps_results,
    //         m_max_velocity_m_per_s,
    //         m_ds_failed_sols,
    //         m_ds_unsati_sols
    //     );
    //     break;

    // case ReliabilityObjectiveFunctionFormulation::MecSurMetHierarchical: 
    //     fitv[1] = fr3::of_reliability(
    //         *m_wds_base_eps,
    //         eps_results,
    //         m_max_velocity_m_per_s,
    //         m_ds_failed_sols,
    //         m_ds_unsati_sols,
	// 		*m_wds_base_mrs,
	// 		m_mrs_settings
    //     );
    //     break;
    
    // case ReliabilityObjectiveFunctionFormulation::FireUndDemHierarchical: {
    //     fitv[1] = fr4::of_reliability(
    //         eps_results,
    //         m_ds_failed_sols,
    //         *m_wds_base_eps,
    //         m_max_velocity_m_per_s,
    //         m_ds_unsati_sols,
    //         *m_wds_base_ff,
    //         m_ffs_settings,
    //         m_wds_base_ff_filename,
    //         inp_base_filename()
    //     );
    //     break;
    // }
    // default:
    //     beme_throw(std::logic_error, "Unhandled reliability objective function formulation.",
    //         "Implement the missing case.");
    // }

    // if (m_formulation == Formulation::systol_ar) {
	// 	if (fitv[1] > 0.0) {
	// 		fitv[2] = 0.0;
	// 		fitv[3] = 0.0;
	// 	}
	// 	else {
	// 		const auto mrsim_results = sim::solvers::epanet::solve_hydraulics(
	// 			*m_wds_base_mrs,
	// 			m_mrs_settings
	// 		);
			
	// 		fitv[2] = - mean_mre(*m_wds_base_mrs, mrsim_results);

	// 		fitv[3] = - mean_fireflow_undelivered_demand(
	// 			*m_wds_base_ff,
	// 			m_ffs_settings,
	// 			m_wds_base_ff_filename,
	// 			inp_base_filename()
	// 		);
	// 	}
    // }
	// }

	save_metrics(cm);

	reset_dv(dvs);
	
    return fv;
}

auto Problem::get_bounds() const -> std::pair<std::vector<double>, std::vector<double>> {
	std::vector<double> lb;
	std::vector<double> ub;

	const auto append_bounds= [&lb, &ub](auto&& bounds_func, auto&&... args) {
		auto [lower, upper] = bounds_func(std::forward<decltype(args)>(args)...);
		lb.insert(lb.end(), lower.begin(), lower.end());
		ub.insert(ub.end(), upper.begin(), upper.end());
	};

	if (m_has_design) {
        if (m_exi_pipes_formulation == ExistingPipesFormulation::FarmaniEtAl2005) {
            append_bounds(fep1::bounds_exis_pipes,
                std::as_const(*m_wds_base_eps).subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name),
                m_exi_pipe_options
            );
        }
	    else if (m_exi_pipes_formulation == ExistingPipesFormulation::Combined) {
		    append_bounds(fep2::bounds_exis_pipes,
                std::as_const(*m_wds_base_eps).subnetwork_with_order<WDS::Pipe>(exis_pipes_subnet_name),
                m_exi_pipe_options
            );
        } else {
            beme_throw(std::logic_error, "Unhandled existing pipes formulation.",
                "Implement the missing case.");
        }
	
		append_bounds(fnp1::bounds_new_pipes,
			std::as_const(*m_wds_base_eps).subnetwork_with_order<WDS::Pipe>(new_pipes_subnet_name),
			m_new_pipe_options
		);
	
        if (m_new_tanks_formulation == NewTanksFormulation::Simple) {
            append_bounds(fnt1::bounds_tanks,
                std::as_const(*m_wds_base_eps).subnetwork_with_order<WDS::Junction>(pos_tank_loc_subnet_name),
                m_tank_options
            );
        }
        else if (m_new_tanks_formulation == NewTanksFormulation::FarmaniEtAl2005) {
            append_bounds(fnt2::bounds_tanks,
                std::as_const(*m_wds_base_eps).subnetwork_with_order<WDS::Junction>(pos_tank_loc_subnet_name),
                m_tank_options,
                m_new_pipe_options
            );
	    }
        else if (m_new_tanks_formulation == NewTanksFormulation::LocVolRisDiamH2DRatio) {
            append_bounds(fnt3::bounds_tanks,
                std::as_const(*m_wds_base_eps).subnetwork_with_order<WDS::Junction>(pos_tank_loc_subnet_name),
                m_tank_options,
                m_new_pipe_options
            );
	    } else {
            beme_throw(std::logic_error, "Unhandled new tanks formulation.",
                "Implement the missing case.");
        }
    } // if has design

    if (m_has_operations) {
		append_bounds(pgo_dv::bounds_pumps,
			std::as_const(*m_wds_base_eps).pumps()
		);
	}

	// We added the bound in the beme order, so now we use the adpater to map 
    // them to the pagmo order.
	return {
        adapter().from_beme_to_pagmo(lb),
        adapter().from_beme_to_pagmo(ub)
    };
}    

//==============================================================================
// JSON serializers
//==============================================================================

void to_json(Json& j, const bevarmejo::anytown::Problem &prob)
{
	// Reset, just in case.
	j = Json{};

	j[io::key::exi_pipe_opts()] = prob.m_exi_pipe_options;
	j[io::key::new_pipe_opts()] = prob.m_new_pipe_options;
	j[io::key::tank_opts()] = prob.m_tank_options;

	if (!prob.m_has_operations && prob.m_formulation != Formulation::twoph_f1)
	{
		// I need to merge the pumping patterns
		std::vector<double> pumpgroup_pattern(24, 0.0);
		for (const auto& [id, pump] : prob.m_wds_base_eps->pumps()) {
			auto pump_pattern_idx = pump.speed_pattern()->EN_index();
			for (std::size_t i = 1; i <= 24; ++i) {
				double val = 0.0;
				int errorcode = EN_getpatternvalue(prob.m_wds_base_eps->ph(), pump_pattern_idx, i, &val);
				pumpgroup_pattern[i-1] += val;
			}
		}
		j[io::key::opers()] = pumpgroup_pattern;
	}
		
	j[io::key::eps_inp()] = prob.m_wds_base_eps_filename;
	if (prob.m_wds_base_ff) {
		j[io::key::ff_inp()] = prob.m_wds_base_ff_filename;
	}
	if (
		prob.m_wds_base_mrs != nullptr &&
		!prob.m_wds_base_mrs_filename.empty()
	) {
		j[io::key::mrs_inp()] = prob.m_wds_base_mrs_filename;
	}

	j[io::key::eps_subnets()] = Json{};
	for (const auto& [name, sequence] : prob.m_wds_base_eps->id_sequences()) {
		j[io::key::eps_subnets()][name] = sequence;
	}

	// Remove the temporary elements
	j[io::key::eps_subnets()].erase(label::_temp_elems);

	j["extra_info"] = prob.get_extra_info();

	if (
		prob.m_max_velocity_m_per_s != std::numeric_limits<double>::infinity()
	) {
		j[io::key::max_vel()] = prob.m_max_velocity_m_per_s;
	}

	if (prob.m_additional_capital_cost != 0.0) {
		j[io::key::cap_cost()] = prob.m_additional_capital_cost;
	}

	if (prob.m_ds_failed_sols != 0) {
		j[io::key::ds_fail_sols()] = prob.m_ds_failed_sols;
	}

	if (prob.m_ds_unsati_sols != 0) {
		j[io::key::ds_unsat_sols()] = prob.m_ds_unsati_sols;
	}
}

void profiling_to_json(Json& j, const Problem &prob) {
	j = {
		{
			"apply_dv",
			prob.m_timings[static_cast<std::size_t>(FitnessPhases::ApplyDv)]
		},
		{
			"compute_metrics",
			prob.m_timings[static_cast<std::size_t>(FitnessPhases::ComputeMetrics)]
		},
		{
			"compute_fitness",
			prob.m_timings[static_cast<std::size_t>(FitnessPhases::ComputeFitness)]
		},
		{
			"reset_dv",
			prob.m_timings[static_cast<std::size_t>(FitnessPhases::ResetDv)]
		},
		{
			"cleaned_pipes",
			prob.m_dvs_counters.cleaned_pipes
		},
		{
			"duplicated_pipes",
			prob.m_dvs_counters.duplicated_pipes
		},
		{
			"new_pipes",
			prob.m_dvs_counters.new_pipes
		},
		{
			"new_tanks",
			prob.m_dvs_counters.new_tanks
		}
	};
}

} // namespace anytown
} // namespace bevarmejo
