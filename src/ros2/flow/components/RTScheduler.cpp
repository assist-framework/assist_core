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
    Params<unsigned> d_test_callback;

    TestTask()
    : d_scheduler(initLink(&d_scheduler,"scheduler","link to scheduling data"))
    , d_test_callback(initParams(&d_test_callback, (unsigned ) 0, "test_callback", "Number of ms ellapsed between updates")) {
        d_scheduler.addOption(LinkOption::REQUIRED);

        d_test_callback.addCallback([=](){
            std::cout << "Test Task : " << d_test_callback.getValue() << std::endl;
        });
    }

    void execute() override {
        const DataRTScheduler & s = d_scheduler->getValue();
        d_test_callback.setValue(s.getNbCall());
    }

};
int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

}
