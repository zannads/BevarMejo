#ifndef BEMELIB_IO_LABELS_HPP
#define BEMELIB_IO_LABELS_HPP


#include <string>

namespace bevarmejo::io::other
{
static const std::string nsp_beme = "bevarmejo"; // "bevarmejo"

static const std::string sep_namespaces = "::"; // "::"
static const std::string sep_beme_filenames = "__"; // "__"

static const std::string pre_beme_opt = "bemeopt"; // "bemeopt"
static const std::string pre_beme_sim = "bemesim"; // "bemesim"
static const std::string pre_beme_exp = "bemeexp"; // "bemeexp"
static const std::string pre_beme_isl = "bemeisl"; // "bemeisl"
static const std::string pre_beme_out = "bemeout"; // "bemeout"

static const std::string dir_beme_out = "output"; // "output"

static const std::string ext_beme_fv = ".fv"; // ".fv" - fitness vector
static const std::string ext_beme_metrics = ".mtr"; // ".mtr" - metrics
static const std::string ext_beme_rnt = ".rnt"; // ".rnt" - runtime
static const std::string ext_beme_log = ".log"; // ".log"
static const std::string ext_json = ".json"; // ".json"
static const std::string ext_jsonl = ".jsonl"; // ".jsonl"
static const std::string ext_txt = ".txt"; // ".txt"
static const std::string ext_inp = ".inp"; // ".inp"

} // namespace bevarmejo::io::other

#endif // BEMELIB_IO_LABELS_HPP
