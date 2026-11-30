#include <gtest/gtest.h>
#include "debug_log.h"
#include <chrono>
#include <cstdio>
#include <sstream>
#include <fstream>

namespace {
class DebugLogTest : public ::testing::Test {
protected:
    std::string executable;
    void SetUp() override {
        executable = ::testing::TempDir() + "minecraft-log-" + std::to_string(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
    }
    void TearDown() override { std::remove((executable + ".debug.log").c_str()); }
};
}

TEST_F(DebugLogTest, SavesBuildAndTelemetryAndFlushesWhileRunning) {
    std::ostringstream console;
    DebugLog log(executable, true, "BUILD test", console);
    DebugReadout readout;
    readout.scene.terrain_triangles = 120;
    readout.scene.terrain_ebo_capacity = 120;
    log.write(readout);
    std::ifstream saved(executable + ".debug.log");
    const std::string contents((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    EXPECT_NE(contents.find("BUILD test"), std::string::npos);
    EXPECT_NE(contents.find("terrain=120/120"), std::string::npos);
    EXPECT_NE(console.str().find("terrain=120/120"), std::string::npos);
}

TEST_F(DebugLogTest, DisabledLoggingDoesNotCreateFile) {
    std::ostringstream console;
    DebugLog log(executable, false, "BUILD test", console);
    EXPECT_FALSE(std::ifstream(executable + ".debug.log").good());
    EXPECT_EQ(console.str(), "BUILD test\n");
}

TEST_F(DebugLogTest, UnwritablePathKeepsConsoleTelemetry) {
    std::ostringstream console;
    DebugLog log(executable + "/missing/minecraft", true, "BUILD test", console);
    log.write(DebugReadout{});
    EXPECT_NE(console.str().find("using console"), std::string::npos);
    EXPECT_NE(console.str().find("[DEBUG] frame="), std::string::npos);
}
