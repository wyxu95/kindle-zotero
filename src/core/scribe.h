#pragma once
#include <cstdlib>
#include <string_view>

namespace zk {
// The Scribe launcher selects the paper workflow. Desktop previews can use it too.
inline bool scribeMode() {
    const char* value = std::getenv("ZK_SCRIBE");
    return value && std::string_view(value) == "1";
}
}
