#include <gtest/gtest.h>
#include <cstring>
#include <memory>
#include <new>
#include <type_traits>
#include "engine/ReliabilityEngine.hpp"

class CycleProbe : public ReliabilityEngine {
public:
    CycleProbe(int &argc, char **argv) : ReliabilityEngine(argc, argv, "cycle_probe"), plans(0) {}
    void plan() override { ++plans; }
    int plans;
};

bool controlledData(archlib::DataAccessRequest::Request &request,
                    archlib::DataAccessRequest::Response &response) {
    if (request.query == "reliability_formula")
        response.content = "R_G3_T1_1 * CTX_G3_T1_1";
    else if (request.query.find("all:reliability:") == 0)
        response.content = "/g3t1_1:0.5";
    else if (request.query == "all:event:1")
        response.content = "/g3t1_1:activate";
    else return false;
    return true;
}

void checkCycles(unsigned char fill) {
    ros::NodeHandle handle;
    handle.setParam("qos_attribute", "reliability");
    handle.setParam("monitor_freq", 3.0);
    handle.setParam("actuation_freq", 1.0);
    handle.setParam("info_quant", 1.0);
    handle.setParam("setpoint", 1.0);
    handle.setParam("offset", 0.0);
    handle.setParam("gain", 1.0);
    auto service = handle.advertiseService("DataAccessRequest", controlledData);
    ros::AsyncSpinner spinner(2);
    spinner.start();

    // Nonzero backing storage prevents accidental success on zero-filled memory.
    std::aligned_storage<sizeof(CycleProbe), alignof(CycleProbe)>::type storage;
    std::memset(&storage, fill, sizeof(storage));
    int argc = 0;
    char **argv = NULL;
    auto destroy = [](CycleProbe *probe) { probe->~CycleProbe(); };
    std::unique_ptr<CycleProbe, decltype(destroy)> engine(
        new (&storage) CycleProbe(argc, argv), destroy);
    engine->setUp();
    for (int cycle = 1; cycle <= 6; ++cycle) {
        engine->monitor();
        EXPECT_EQ(cycle / 3, engine->plans) << "monitor cycle=" << cycle;
    }
    spinner.stop();
}

TEST(ReliabilityCycles, FirstPlanWaitsThreeCyclesWithNonzeroStorage) { checkCycles(0x01); }
TEST(ReliabilityCycles, CadenceDoesNotDependOnPreviousStorageContents) { checkCycles(0x02); }

int main(int argc, char **argv) {
    ros::init(argc, argv, "reliability_cycles_test");
    ros::NodeHandle handle;
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
