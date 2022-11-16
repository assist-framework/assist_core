#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

int DataSchedulerClass = RegisterObject("RTScheduler")
.add<DataNode<DataRTScheduler> >();


int DataIntClass = RegisterObject("Int")
.add<DataNode<int> >();





class TestTask : virtual public TaskNode {
public:

    DataLinkIn<DataRTScheduler> d_scheduler;

    TestTask()
    : d_scheduler(initLink(&d_scheduler,"scheduler","link to scheduling data")) {
        d_scheduler.addOption(LinkOption::REQUIRED);
    }

    void execute() override {
        const DataRTScheduler & s = d_scheduler->getValue();
        std::cout << "Test Task : " << s.getNbCall() << std::endl;
    }

};
int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

}
