#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

#include "debug_overlay_data.h"
#include <fstream>
#include <ostream>
#include <string>

class DebugLog {
public:
    DebugLog(const std::string& executable, bool enabled, const std::string& build_info, std::ostream& console);
    void write(const DebugReadout& readout);
private:
    std::ofstream file_;
    std::ostream& console_;
};
#endif
