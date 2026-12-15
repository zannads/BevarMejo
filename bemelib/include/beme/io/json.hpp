#ifndef BEMELIB_IO_JSON_HPP
#define BEMELIB_IO_JSON_HPP

#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>
using Json = nlohmann::json;

#include "beme/io/fsys.hpp"
#include "beme/utility/exceptions.hpp"

namespace bevarmejo {
using name_t = Json::object_t::key_type;
using key_t = Json::object_t::key_type;

namespace io {

// Use when a configuration value is a large JSON value, commonly an object
// or array, that's more convenient to keep in a separate file. If `j_in` is a 
// string, it is treated as a file path to a JSON file which gets loaded and 
// assigend to `j_out`, while the function returns the file's stem.
// Non-string values are copied unchanged and an empty string is returned.
inline auto expand_if_filepath(
    const Json& j_in,
    const Paths& lookup_paths,
    Json& j_out
) -> std::string {

    if (!j_in.is_string()) {
        j_out = j_in;
        return "";
    }
    
    try {
        auto file_path = locate_file(j_in.get<fsys::path>(), lookup_paths);

        // Open, stream in JSON and return it.
        std::ifstream file{file_path};

        beme_throw_if(!file.is_open(), std::runtime_error,
            "File not open.",
            "Unkown error opening the file.",
            "File : ", file_path.string()
        );

        file >> j_out;

        return file_path.stem().string();
    }
    catch(const std::exception& e) {
        beme_throw(std::runtime_error,
            "Impossible to expand the file path of the JSON object.",
            "The provided JSON object is a string that should be expanded to a file path.",
            "'JSON object content' : ", j_in.dump(),
            e.what()
        );
    }
}

// Use when a configuration value is a map of large JSON values, such as objects
// or arrays, that are more convenient to keep in separate files. If `j_in` is
// an array of strings, `j_out` will be a JSON object with the files' stem as
// keys and the JSON files' content as value.
// Otherwise, `j_out` will copy `j_in`.
inline void expand_if_filepaths(
    const Json& j_in,
    const Paths& lpaths,
    Json& j_out
) {
    if (!j_in.is_array()) {
        j_out = j_in;
        return;
    }

    for (const auto& j : j_in) {
        if (!j.is_string()) {
            j_out = j_in;
            return;
        }
    }

    auto j_out_temp = Json::object();
    for (const auto& j : j_in) {
        Json j_temp;
        const auto stem = expand_if_filepath(j, lpaths, j_temp);
        j_out_temp[stem] = std::move(j_temp);
    }
    j_out = j_out_temp;
}

} // namespace io
} // namespace bevarmejo

#endif // BEMELIB_IO_JSON_HPP
