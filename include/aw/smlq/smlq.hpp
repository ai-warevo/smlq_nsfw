#ifndef AW_SMLQ_SMLQ_HPP
#define AW_SMLQ_SMLQ_HPP

#include <string>
#include <string_view>

namespace aw::smlq {

/// Returns a greeting for `who`.
[[nodiscard]] std::string greet(std::string_view who);

#endif // AW_SMLQ_SMLQ_HPP
} // namespace aw::smlq
