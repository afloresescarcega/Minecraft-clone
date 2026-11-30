#include "debug_log.h"

DebugLog::DebugLog(const std::string& executable, bool enabled,
                   const std::string& build_info, std::ostream& console)
    : console_(console)
{
    console_ << build_info << std::endl;
    if (!enabled) return;
    const auto path = executable + ".debug.log";
    file_.open(path, std::ios::trunc);
    if (file_) {
        file_ << build_info << std::endl;
        console_ << "Debug log: " << path << std::endl;
    } else {
        console_ << "Debug log unavailable: " << path << "; using console" << std::endl;
    }
}

void DebugLog::write(const DebugReadout& readout)
{
    const auto line = formatDebugTelemetryLine(readout);
    console_ << line << std::endl;
    if (file_) file_ << line << std::endl;
}
