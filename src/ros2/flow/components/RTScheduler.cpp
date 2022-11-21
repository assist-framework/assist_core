#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

int DataSchedulerClass = RegisterObject("RTScheduler")
.add<DataNode<DataRTScheduler> >()
.add<DataNode<int> >();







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
    }

};



int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

}
