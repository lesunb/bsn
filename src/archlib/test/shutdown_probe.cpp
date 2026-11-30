#include "archlib/ROSComponent.hpp"
#include <fstream>

class ShutdownProbe : public arch::ROSComponent {
public:
    ShutdownProbe(int &argc, char **argv)
        : ROSComponent(argc, argv, "shutdown_probe"), handle("~"), ready(false) {}

    void setUp() override {
        if (!handle.getParam("marker_directory", directory)) {
            throw std::runtime_error("Missing marker_directory");
        }
        rosComponentDescriptor.setFreq(50);
    }

    void body() override {
        if (!ready) {
            mark("ready");
            ready = true;
        }
    }

    void tearDown() override { mark("teardown"); }

private:
    void mark(const std::string &name) {
        std::ofstream output(directory + "/" + name);
        output << name << std::endl;
        if (!output) throw std::runtime_error("Could not write shutdown marker");
    }

    ros::NodeHandle handle;
    std::string directory;
    bool ready;
};

int main(int argc, char **argv) {
    ShutdownProbe component(argc, argv);
    return component.run();
}
