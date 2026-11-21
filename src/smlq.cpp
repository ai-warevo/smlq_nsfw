#include "aw/smlq/smlq.hpp"

namespace aw::smlq {

std::string greet(std::string_view who) {
    return "Hello, " + std::string(who) + "!";
}

} // namespace aw::smlq
