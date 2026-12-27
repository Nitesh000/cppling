#include "report/report.hpp"

#ifdef TEXT_INTERNAL_TRACE
#error "report can see TEXT_INTERNAL_TRACE, which is a private matter of text"
#endif

namespace report {

std::string line(const std::string& name, int amount, text::Width width) {
    return text::pad(name, width) + std::to_string(amount);
}

}  // namespace report
