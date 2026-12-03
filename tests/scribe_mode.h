#pragma once
#include <cstdlib>
#include <string>

struct ScribeMode {
    const bool had = std::getenv("ZK_SCRIBE") != nullptr;
    const std::string old = had ? std::getenv("ZK_SCRIBE") : "";
    ScribeMode() { setenv("ZK_SCRIBE", "1", 1); }
    ~ScribeMode() {
        if (had) setenv("ZK_SCRIBE", old.c_str(), 1);
        else unsetenv("ZK_SCRIBE");
    }
};
