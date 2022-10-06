#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();


class TestTask : public TaskNode {
public:

    Params<int> d_toto;

    TestTask()
    : d_toto(initParams(&d_toto,"toto","input toto")) {}

    void execute() {

    }


};


class TestRT : public TaskNode {
public:

    DataLinkIn<RTScheduler> d_link_in;
    DataLinkIn<RTScheduler> d_link_in2;
    DataLinkOut<RTScheduler> d_link_out;

    TestRT()
    : d_link_in(initLink(&d_link_in,"rt1","rtScheduler"))
    , d_link_in2(initLink(&d_link_in2,"rt2","rtScheduler"))
    , d_link_out(initLink(&d_link_out,"out","rtScheduler"))
    {
//        d_link.addOption(REQUIRED|EXEC);
    }

    void execute() override {
        std::cout << "I'm executing " << std::endl;
    }


};

int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

int IntDataClass = RegisterObject("Data<int>")
.add<DataNode<int>>();

}
