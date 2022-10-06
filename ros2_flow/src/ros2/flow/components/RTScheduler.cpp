#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

class TestRT : public TaskNode {
public:

    DataLinkIn<RTScheduler> d_link_in;
    DataLinkIn<RTScheduler> d_link_in2;
    DataLinkOut<RTScheduler> d_link_out;
    DataLinkOut<RTScheduler> d_link_out2;
    DataLinkOut<RTScheduler> d_link_out3;

    TestRT()
    : d_link_in(initLink(&d_link_in,"rt1","rtScheduler"))
    , d_link_in2(initLink(&d_link_in2,"rt2","rtScheduler"))
    , d_link_out(initLink(&d_link_out,"out","rtScheduler"))
    , d_link_out2(initLink(&d_link_out2,"out2","rtScheduler"))
    , d_link_out3(initLink(&d_link_out3,"out3","rtScheduler"))
    {
//        d_link.addOption(REQUIRED|EXEC);
    }

    void execute() override {
        std::cout << "I'm executing " << std::endl;
    }


};

int TestTaskClass = RegisterObject("TestTask")
.add<TestRT>();


}
