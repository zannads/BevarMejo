#ifndef BEMELIB_SIMULATOR_HPP
#define BEMELIB_SIMULATOR_HPP


#include <chrono>
#include <filesystem>
namespace fsys = std::filesystem;
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include <pagmo/problem.hpp>

namespace bevarmejo
{

class Simulator final
{
/*----------------------------------------------------------------------------*/
/*---------------------------- Member types ----------------------------------*/
/*----------------------------------------------------------------------------*/
private:
    using Task = std::tuple<std::string, std::function<void(Simulator&)>, std::string>; // A Task wraps a task name, a callable, and a description of the task for logging purposes.
    using Tasks = std::vector<Task>; // A collection of tasks.

/*----------------------------------------------------------------------------*/
/*---------------------------- Member objects --------------------------------*/
/*----------------------------------------------------------------------------*/
// (common utility objects)
private:
    // The name used to save the objects
    std::string m_name;
    // The folder where the experiment is stored or going to be saved.
    fsys::path m_root_folder;
    // The full path to the settings file
    fsys::path m_settings_file;
    // Additional lookup paths for the internal files
    std::vector<fsys::path> m_lookup_paths;

// (mandatory inputs)
private:
    // Decision variables to assign the problem (mandatory input)
    std::vector<double> m_dvs;
    // pagmo::problem containing the UDP loaded from the settings file (mandatory input)
    pagmo::problem m_p;

// (optional inputs)
private:
    // Fitness of the decision variables (optional input, defaults to nothing, used to check the results)
    std::vector<double> m_fvs;
    // ID of the decision vector to be used (optional input, defaults to 0, used to print in stdout)
    unsigned long long m_id;
    // Additional print out information after the simulation (optional input, defaults to nothing)
    std::string m_extra_message;
    // Version requested for the simulation (optional input, defaults to last)
    std::string m_version;

// (outputs)
private:
    // Fitness of the decision variables (output)
    std::vector<double> m_res;
    // Starting time of the simulation
    std::chrono::high_resolution_clock::time_point m_start_time;
    // Ending time of the simulation
    std::chrono::high_resolution_clock::time_point m_end_time;

// (tasks) callable methods to be added from the input parser.
private:
    Tasks m_pre_run_tasks;
    Tasks m_post_run_tasks;

/*----------------------------------------------------------------------------*/
/*--------------------------- Member functions -------------------------------*/
/*----------------------------------------------------------------------------*/
// (constructor)
public:
    Simulator() = default;
    Simulator(const Simulator& other) = default;
    Simulator(Simulator&& other) = default;
    Simulator(const fsys::path &settings_file);

// (destructor)
public:
    ~Simulator() = default;

// operator=
public:
    Simulator& operator=(const Simulator& other) = default;
    Simulator& operator=(Simulator&& other) = default;

// Element access
public:
    const std::string& name() const;

    const std::vector<double>& decision_variables() const;

    pagmo::problem& problem();
    const pagmo::problem& problem() const;

    const std::vector<double>& expected_fitness_vector() const;

    unsigned long long id() const;

    const std::string& extra_message() const;

    const std::vector<double>& resulting_fitness_vector() const;

    const std::chrono::high_resolution_clock::time_point& start_time() const;

    const std::chrono::high_resolution_clock::time_point& end_time() const;

public:
    static Simulator parse(int argc, char* argv[]);

    void pre_run_tasks();

    void run();

    void post_run_tasks();

}; // struct Simulator

} // namespace bevarmejo

#endif // BEMELIB_SIMULATOR_HPP
