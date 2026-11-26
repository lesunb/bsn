#include <gtest/gtest.h>
#include "controller/Controller.hpp"

class MarginProbe : public Controller {
public:
    MarginProbe(int &argc, char **argv) : Controller(argc, argv, "controller_margin_test") {
        ros::NodeHandle nh;
        adapt = nh.advertise<archlib::AdaptationCommand>("margin_commands", 10);
        except = nh.advertise<archlib::Exception>("margin_exceptions", 10);
        feedback_sub = nh.subscribe<archlib::Exception>("margin_exceptions", 10,
            [this](const archlib::Exception::ConstPtr &msg) { feedback = msg->content; });
        commands_sub = nh.subscribe<archlib::AdaptationCommand>("margin_commands", 10,
            [this](const archlib::AdaptationCommand::ConstPtr &) { ++commands; });
        const auto deadline = ros::WallTime::now() + ros::WallDuration(3.0);
        while ((!adapt.getNumSubscribers() || !except.getNumSubscribers()) && ros::WallTime::now() < deadline) {
            ros::spinOnce();
            ros::WallDuration(0.01).sleep();
        }
        EXPECT_GT(adapt.getNumSubscribers(), 0u);
        EXPECT_GT(except.getNumSubscribers(), 0u);
    }

    std::string feedback;
    unsigned commands = 0;
    ros::Subscriber feedback_sub, commands_sub;

    int evaluate(bool cost, double reference, double current, int cycles = 1) {
        const std::string component = "/margin_sensor";
        exception_buffer[component] = 0;
        freq[component] = 10.0;
        c_ref[component] = r_ref[component] = reference;
        c_curr[component] = r_curr[component] = current;
        for (int i = 0; i < cycles; ++i) {
            if (cost) apply_cost_strategy(component);
            else apply_reli_strategy(component);
        }
        return exception_buffer[component];
    }
};

TEST(ControllerMargin, test_component_in_tolerance_reports_a_negative_exception) {
    int argc = 0;
    char **argv = NULL;
    MarginProbe controller(argc, argv);
    // Reference 100 gives a margin of 2; both error signs are inside it.
    EXPECT_EQ(-1, controller.evaluate(true, 100.0, 99.0));
    EXPECT_EQ(-1, controller.evaluate(true, 100.0, 100.0));
    EXPECT_EQ(-1, controller.evaluate(true, 100.0, 101.0));
    controller.evaluate(true, 100.0, 101.0, 5);
    const auto deadline = ros::WallTime::now() + ros::WallDuration(3.0);
    while (controller.feedback.empty() && ros::WallTime::now() < deadline) {
        ros::spinOnce();
        ros::WallDuration(0.01).sleep();
    }
    EXPECT_EQ("/margin_sensor=-1", controller.feedback);
    EXPECT_EQ(0u, controller.commands);
}

TEST(ControllerMargin, ReliabilityWithinMarginDoesNotAdapt) {
    int argc = 0;
    char **argv = NULL;
    MarginProbe controller(argc, argv);
    EXPECT_EQ(-1, controller.evaluate(false, 1.0, 0.99));
    EXPECT_EQ(-1, controller.evaluate(false, 1.0, 1.0));
    EXPECT_EQ(-1, controller.evaluate(false, 1.0, 1.01));
}

TEST(ControllerMargin, BothPathsRespectBoundariesAndRejectOutsideErrors) {
    int argc = 0;
    char **argv = NULL;
    MarginProbe controller(argc, argv);
    for (bool cost : {false, true}) {
        EXPECT_EQ(-1, controller.evaluate(cost, 100.0, 98.0));
        EXPECT_EQ(-1, controller.evaluate(cost, 100.0, 102.0));
        EXPECT_EQ(1, controller.evaluate(cost, 100.0, 97.0));
        EXPECT_EQ(1, controller.evaluate(cost, 100.0, 103.0));
    }
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "controller_margin_test");
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
