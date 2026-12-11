#ifndef BEMELIB_PROBLEM_WDS_PROBLEM_HPP
#define BEMELIB_PROBLEM_WDS_PROBLEM_HPP


#include <string>

#include "beme/problem/decision_variable.hpp"

namespace bevarmejo {

class WDSProblem {

public:
    WDSProblem();
    WDSProblem(const std::string& name, const std::string& extra_info="");

    WDSProblem(const WDSProblem&) = default;
    WDSProblem(WDSProblem&&) = default;
    WDSProblem& operator=(const WDSProblem&) = default;
    WDSProblem& operator=(WDSProblem&&) = default;

    virtual ~WDSProblem() = default;


/*----------------------*/
// PUBLIC functions for Pagmo Algorihtm 
/*----------------------*/
public:
    
    // Name of the problem
    std::string get_name() const;

    // Extra information about the problem
    std::string get_extra_info() const;

/*----------------------*/
// DECISION VARIABLES
/*----------------------*/
public:
    // Mandatory in Pagmo, 'get_bounds()'  is used to get the dimensionality of the problem.
    virtual std::pair<std::vector<double>, std::vector<double>> get_bounds() const = 0;

    // Number of decision variables (automatically retrieved from get_bounds())
    std::vector<double>::size_type get_nx() const;
    
    // By default every decision variable is continuous.
    // To get how many are integer use: 'get_nix()'
    // To get which one are integer/continuous use 'get_continuous_dvs_mask()'

    // Number of integer decision variables.
    std::vector<double>::size_type get_nix() const;
protected:
    // Helper to transform the decision variables from pagmo to beme format
    // Override if some options of the decision variable are discrete.
    virtual std::vector<bool> get_continuous_dvs_mask() const;

public:
    // Number of continuous decision variables.
    std::vector<double>::size_type get_ncx() const;

/*----------------------*/
// UTILITIES
/*----------------------*/
public:
    WDSProblem& enable_save_inp(std::string a_inp_base_filename);
    WDSProblem& disable_save_inp() noexcept;

    WDSProblem& enable_save_metrics(std::string a_metrics_filename);
    WDSProblem& disable_save_metrics() noexcept;

protected:
    std::string m__name;
    std::string m__extra_info;

    // Decision Variables Adapter
    PagmoDecisionVectorAdapter m__dv_adapter;

    // Base filename for when it is required to save the inp files
    std::string m__inp_base_filename;

    // Filename to save the metrics
    std::string m__metrics_filename;

}; // class WDSProblem


// Given any problem, I can identify it as suite::problem. After that I could pass
// extra info to the problem, for example, the formulation or the version.
namespace io::detail {
struct ProblemName
{
    std::string_view suite;
    std::string_view problem;
    std::string_view formulation;
};
} // namespace io::detail
namespace io {
io::detail::ProblemName split_problem_name(std::string_view problem_name);
} // namespace io

} // namespace bevarmejo

#endif // BEMELIB_PROBLEM_WDS_PROBLEM_HPP
