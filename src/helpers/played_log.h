#ifndef GODOTFMOD_PLAYED_LOG_H
#define GODOTFMOD_PLAYED_LOG_H

// Opt-in "played events" log for `sonodex usage --played` (drauga docs/SONODEX_PORT_TASKS.md, SONODEX-12).
// Set the environment variable FMOD_PLAYED_LOG to a file path; every event the game STARTS is appended once
// per process as one line: its Studio path (`event:/Folder/Name`). Unset = one cached bool test per start.
// Append-only, so many runs and games can share a file; readers dedupe.

#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <unordered_set>

#include "fmod_studio.hpp"

namespace played_log {
    // Call with the instance being started. Never fails the caller.
    inline void note(FMOD::Studio::EventInstance* instance) {
        static const char* file = std::getenv("FMOD_PLAYED_LOG");
        if (!file || !*file || !instance) { return; }
        FMOD::Studio::EventDescription* desc = nullptr;
        char path[512];
        int len = 0;
        if (instance->getDescription(&desc) != FMOD_OK || !desc) { return; }
        if (desc->getPath(path, sizeof path, &len) != FMOD_OK || len <= 1) { return; }
        static std::mutex lock;
        static std::unordered_set<std::string> seen;
        std::lock_guard<std::mutex> guard(lock);
        if (!seen.insert(path).second) { return; }
        if (FILE* f = std::fopen(file, "ab")) { // open per new event: a handful per run, and a crash loses nothing
            std::fprintf(f, "%s\n", path);
            std::fclose(f);
        }
    }
}

#endif
