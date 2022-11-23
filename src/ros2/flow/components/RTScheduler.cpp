#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

#include <thread>
#include <chrono>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

int DataSchedulerClass = RegisterObject("RTScheduler")
.add<DataNode<DataRTScheduler> >();

class TestTask : virtual public TaskNode {
public:

    DataLinkInOut<int> d_data;

    TestTask()
    : d_data(initLink(&d_data,"data","link to scheduling data")) {
        d_data.addOption(LinkOption::REQUIRED);
    }

    void execute() override {
        const int & s = d_data->getValue();
        std::cout << this->getName() << " " << s << std::endl;
//        std::this_thread::sleep_for(std::chrono::seconds(1));
//        d_data.setValue(s + 1);
    }

};



int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

}
