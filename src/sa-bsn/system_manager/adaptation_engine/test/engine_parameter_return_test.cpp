#include <gtest/gtest.h>
#include "engine/Engine.hpp"

class ParameterProbe : public Engine {
public:
    ParameterProbe(int &argc, char **argv) : Engine(argc, argv, "parameter_probe") {}
    void monitor() override {}
    void analyze() override {}
    void plan() override {}
    void execute() override {}
    std::string get_prefix() override { return ""; }
    std::map<std::string, int> initialize_priority(std::vector<std::string>) override { return {}; }
    std::map<std::string, double> initialize_strategy(std::vector<std::string>) override { return {}; }
};

bool formula(archlib::DataAccessRequest::Request &, archlib::DataAccessRequest::Response &response) {
    response.content = "1";
    return true;
}

void checkParameter(const std::string &parameter) {
    ros::NodeHandle handle;
    handle.setParam("qos_attribute", parameter);
    auto service = handle.advertiseService("DataAccessRequest", formula);
    ros::AsyncSpinner spinner(2);
    spinner.start();
    int argc = 0;
    char **argv = NULL;
    ParameterProbe engine(argc, argv);
    engine.setUp();
    archlib::EngineRequest request;
    ASSERT_TRUE(engine.sendAdaptationParameter(request.request, request.response));
    EXPECT_EQ(parameter, request.response.content);
    auto client = handle.serviceClient<archlib::EngineRequest>("EngineRequest");
    ASSERT_TRUE(client.waitForExistence(ros::Duration(3)));
    request.response.content.clear();
    ASSERT_TRUE(client.call(request));
    EXPECT_EQ(parameter, request.response.content);
    spinner.stop();
    handle.deleteParam("qos_attribute");
}

TEST(EngineParameter, ReliabilityReturnsSuccessAndConfiguredValue) { checkParameter("reliability"); }
TEST(EngineParameter, CostReturnsSuccessAndConfiguredValue) { checkParameter("cost"); }

int main(int argc, char **argv) {
    ros::init(argc, argv, "engine_parameter_return_test");
    ros::NodeHandle handle;
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
