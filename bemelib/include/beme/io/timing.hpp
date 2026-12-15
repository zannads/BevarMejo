#include <chrono>
#include <cstdint>

#include <nlohmann/json.hpp>

namespace bevarmejo {
namespace io {

struct PhaseStats {
    std::chrono::nanoseconds total{0};
    std::uint64_t n_calls = 0;
};
inline void to_json(nlohmann::json& j, const PhaseStats& stats) {
    j = {
        {"total_ns", stats.total.count()},
        {"n_calls", stats.n_calls}
    };
}

class ScopedPhase {
public:
    explicit ScopedPhase(PhaseStats& s) : m_s(s), m_t0(std::chrono::steady_clock::now()) {}
    ~ScopedPhase() {
        m_s.total += std::chrono::steady_clock::now() - m_t0;
        ++m_s.n_calls;
    }
private:
    PhaseStats& m_s;
    std::chrono::steady_clock::time_point m_t0;
};

// enum class Phase : std::size_t { ApplyDv, Eps, Mrs, FireFlow, ResetDv, Count_ };
// In the problem class (fitness() is const in pagmo, hence mutable):
// mutable std::array<PhaseStats, static_cast<std::size_t>(Phase::Count_)> m_timings{};
// Then wrap each phase, e.g. { ScopedPhase _{m_timings[idx(Phase::ApplyDv)]}; ... }
} // namespace io
} // namespace bevarmejo
