#ifndef BEMELIB_PROBLEM_WDS_PROBLEM_HPP
#define BEMELIB_PROBLEM_WDS_PROBLEM_HPP

#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "beme/utility/io.hpp"
namespace bemeio = bevarmejo::io;

#include "beme/problem/decision_variable.hpp"

namespace bevarmejo {

class WDSProblem {
protected:
    static constexpr auto key_objectives = bemeio::AliasedKey{"Objectives"}; // "Objectives"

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
    // Borrowed references remain valid while this object exists.
    // Their contents may change when the object is modified.
    auto name() const noexcept -> const std::string&;
    auto extra_info() const noexcept -> const std::string&;
    auto adapter() const noexcept -> const PagmoDecisionVectorAdapter&;
    auto inp_base_filename() const noexcept -> const std::string&;
    auto metrics_filename() const noexcept -> const std::string&;

    auto should_save_inp() const noexcept -> bool;
    auto should_save_metrics() const noexcept -> bool;
    
    // Setters return *this for chaining.
    auto name(std::string a_name) -> WDSProblem&;
    auto extra_info(std::string a_extra_info) -> WDSProblem&;
    auto enable_save_inp(std::string a_inp_base_filename) -> WDSProblem&;
    auto disable_save_inp() noexcept -> WDSProblem&;
    auto enable_save_metrics(std::string a_metrics_filename) -> WDSProblem&;
    auto disable_save_metrics() noexcept -> WDSProblem&;
    
    // Reconfigure the adapter and return *this for chaining.
    auto reconfigure_adapter() -> WDSProblem&;

protected:
    // Internal methods (will become private, once fitness is centralised)
    void apply_dv(const std::vector<double>& dvs) const;
    void reset_dv(const std::vector<double>& dvs) const;
    void save_inps() const;
    
    template<typename T>
    void save_metrics(const T& metrics) const {

        if( ! should_save_metrics() ) {
            return;
        }

        auto filename = fsys::current_path()/fsys::path(
            metrics_filename() +
            bemeio::other::ext_beme_metrics +
            bemeio::other::ext_json
        );

        Json jout = metrics;

        std::ofstream out_file(filename);
        if (!out_file.is_open()) {
            bevarmejo::io::stream_out(std::cerr,
                "Impossible to save the metrics to file.",
                "Could not open the metrics file."
                "File:", filename, "\n",
                "\nContent:\n",
                jout
            );
            
        }
        else {
            out_file << jout.dump() << std::endl;
            out_file.close();

            bevarmejo::io::stream_out(std::cout,
                "Metrics saved in file: ",
                filename.string(),
                "\n"
            );
        }
    }

protected:
    // Specialisation of the method
    virtual void apply_dv_impl(const std::vector<double>& dvs) const = 0;
    virtual void reset_dv_impl(const std::vector<double>& dvs) const = 0;
    virtual void save_inps_impl() const = 0;
    

private:
    std::string m_name;
    std::string m_extra_info;

    // Converts between pagmo and beme decision-vector orderings.
    PagmoDecisionVectorAdapter m_dv_adapter;

    // Output filenames used when saving is enabled.
    std::string m_inp_base_filename;
    std::string m_metrics_filename;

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
