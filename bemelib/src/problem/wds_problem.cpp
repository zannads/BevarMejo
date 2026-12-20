#include <algorithm>
#include <string>
#include <memory>
#include <utility>

#include "wds_problem.hpp"

namespace bevarmejo {

WDSProblem::WDSProblem() : 
    m_name("EmptyWDSProblem"),
    m_extra_info(""),
    m_dv_adapter(),
    m_inp_base_filename(),
    m_metrics_filename()
    { }

WDSProblem::WDSProblem(const std::string& name, const std::string& extra_info) : 
    m_name(name), 
    m_extra_info(extra_info),
    m_dv_adapter(),
    m_inp_base_filename(),
    m_metrics_filename()
    { }

std::string WDSProblem::get_name() const { return m_name; }

std::string WDSProblem::get_extra_info() const { return m_extra_info; }

auto WDSProblem::get_nx() const -> std::vector<double>::size_type {
    return this->get_bounds().first.size();
}

auto WDSProblem::get_nix() const -> std::vector<double>::size_type {
    auto mask = this->get_continuous_dvs_mask();
	return std::count(mask.begin(), mask.end(), false);
}

auto WDSProblem::get_continuous_dvs_mask() const -> std::vector<bool> {
    // By default, Pagmo assumes every dv as continuous.
    // Therefore, we will do the same.
    return std::vector<bool>(this->get_nx(), true);
}

auto WDSProblem::get_ncx() const -> std::vector<double>::size_type {
    return this->get_nx() - this->get_nix();
}

//==============================================================================
// Public interface
//==============================================================================

auto WDSProblem::name() const noexcept -> const std::string& {
    return m_name;
}

auto WDSProblem::extra_info() const noexcept -> const std::string& {
    return m_extra_info;
}

auto WDSProblem::adapter() const noexcept -> const PagmoDecisionVectorAdapter& {
    return m_dv_adapter;
}

auto WDSProblem::inp_base_filename() const noexcept -> const std::string& {
    return m_inp_base_filename;
}

auto WDSProblem::metrics_filename() const noexcept -> const std::string& {
    return m_metrics_filename;
}

auto WDSProblem::should_save_inp() const noexcept -> bool {
    return !m_inp_base_filename.empty();
}

auto WDSProblem::should_save_metrics() const noexcept -> bool {
    return !m_metrics_filename.empty();
}

auto WDSProblem::name(std::string a_name) -> WDSProblem& {
    m_name = std::move(a_name);
    return *this;
}

auto WDSProblem::extra_info(std::string a_extra_info) -> WDSProblem& {
    m_extra_info = std::move(a_extra_info);
    return *this;
}

auto WDSProblem::enable_save_inp(
    std::string a_inp_base_filename
) -> WDSProblem&
{
    if (a_inp_base_filename.empty()) {
        return this->disable_save_inp();
    }
    m_inp_base_filename = std::move(a_inp_base_filename);
    return *this;
}

auto WDSProblem::disable_save_inp() noexcept -> WDSProblem&
{
    m_inp_base_filename = std::string();
    return *this;
}

auto WDSProblem::enable_save_metrics(
    std::string a_metrics_filename
) -> WDSProblem&
{
    if (a_metrics_filename.empty()) {
        return this->disable_save_metrics();
    }
    m_metrics_filename = std::move(a_metrics_filename);
    return *this;
}

auto WDSProblem::disable_save_metrics() noexcept -> WDSProblem&
{
    m_metrics_filename = std::string();
    return *this;
}

auto WDSProblem::reconfigure_adapter() -> WDSProblem& {
    m_dv_adapter.reconfigure(this->get_continuous_dvs_mask());
    return *this;
}

void WDSProblem::apply_dv(const std::vector<double>& dvs) const {
    this->apply_dv_impl(dvs);
}

void WDSProblem::reset_dv(const std::vector<double>& dvs) const {
    this->reset_dv_impl(dvs);
}

void WDSProblem::save_inps() const {
    if( ! should_save_inp() )
        return;
        
    this->save_inps_impl();
}

} // namespace bevarmejo
