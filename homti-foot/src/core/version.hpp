// Homti Engine — version stamp. Overridden by CI with -DHOMTI_VERSION="...".
#pragma once

#ifndef HOMTI_VERSION
#define HOMTI_VERSION "0.1.0-dev"
#endif

#ifndef HOMTI_GIT_SHA
#define HOMTI_GIT_SHA "unknown"
#endif

#define HOMTI_VERSION_STRING HOMTI_VERSION " (" HOMTI_GIT_SHA ")"

namespace homti::core {

inline const char* version() {
    return HOMTI_VERSION;
}
inline const char* gitSha() {
    return HOMTI_GIT_SHA;
}
inline const char* versionString() {
    return HOMTI_VERSION_STRING;
}

} // namespace homti::core
