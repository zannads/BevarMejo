#ifndef BEMELIB_IO_LABELS_HPP
#define BEMELIB_IO_LABELS_HPP


#include <string>

namespace bevarmejo::io::other
{
static const std::string nsp__beme = "bevarmejo"; // "bevarmejo"

static const std::string sep__namespaces = "::"; // "::"
static const std::string sep__beme_filenames = "__"; // "__"

static const std::string pre__beme_opt = "bemeopt"; // "bemeopt"
static const std::string pre__beme_sim = "bemesim"; // "bemesim"
static const std::string pre__beme_exp = "bemeexp"; // "bemeexp"
static const std::string pre__beme_isl = "bemeisl"; // "bemeisl"
static const std::string pre__beme_out = "bemeout"; // "bemeout"

static const std::string dir__beme_out = "output"; // "output"

static const std::string ext__beme_fv = ".fv"; // ".fv" - fitness vector
static const std::string ext__beme_metrics = ".mtr"; // ".mtr" - metrics
static const std::string ext__beme_rnt = ".rnt"; // ".rnt" - runtime
static const std::string ext__beme_log = ".log"; // ".log"
static const std::string ext__json = ".json"; // ".json"
static const std::string ext__jsonl = ".jsonl"; // ".jsonl"
static const std::string ext__txt = ".txt"; // ".txt"
static const std::string ext__inp = ".inp"; // ".inp"

} // namespace bevarmejo::io::other

#endif // BEMELIB_IO_LABELS_HPP
