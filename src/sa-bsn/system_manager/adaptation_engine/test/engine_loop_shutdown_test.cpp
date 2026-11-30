#include <gtest/gtest.h>
#include "engine/Engine.hpp"

class EngineLoopProbe : public Engine {
public:
    EngineLoopProbe(int &argc, char **argv) : Engine(argc, argv, "engine_loop_probe"), calls(0), torn_down(false) {}
    void setUp() override { rosComponentDescriptor.setFreq(50); }
    void tearDown() override { torn_down = true; }
    void monitor() override {
        if (++calls > 1) throw std::runtime_error("Engine loop continued after shutdown");
        ros::shutdown();
    }
    void analyze() override {}
    void plan() override {}
    void execute() override {}
    std::string get_prefix() override { return ""; }
    std::map<std::string, int> initialize_priority(std::vector<std::string>) override { return {}; }
    std::map<std::string, double> initialize_strategy(std::vector<std::string>) override { return {}; }
    int calls;
    bool torn_down;
};

TEST(EngineShutdown, ActiveLoopReturnsAfterShutdown) {
    int argc = 0;
    char **argv = NULL;
    EngineLoopProbe engine(argc, argv);
    ros::NodeHandle handle;
    ASSERT_TRUE(ros::ok());
    try {
        EXPECT_EQ(0, engine.run());
    } catch (const std::exception &error) {
        FAIL() << "Engine run failed before completing shutdown: " << error.what()
               << "; monitor calls=" << engine.calls;
    }
    EXPECT_EQ(1, engine.calls);
    EXPECT_TRUE(engine.torn_down);
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "engine_loop_shutdown_test");
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
