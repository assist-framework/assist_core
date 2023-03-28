#include <assist/core/components/RTScheduler.h>
#include <assist/core/ObjectFactory.h>

#include <thread>
#include <chrono>

namespace assist::core {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

int DataSchedulerClass = RegisterObject("RTScheduler")
.add<DataNode<DataRTScheduler> >();

class TestTask : virtual public TaskNode {
public:

    DataLinkIn<int> d_input;

    DataLinkOut<int> d_output;

    DataLinkInOut<int> d_inout;

    TestTask()
    : d_input(initLink(&d_input,"input","link to scheduling data"))
    , d_output(initLink(&d_output,"output","link to scheduling data"))
    , d_inout(initLink(&d_inout,"inout","link to scheduling data")){
        d_input.addOption(LinkOption::REQUIRED);
    }

    void execute() override {
        const int & s = d_input->getValue();
        std::cout << this->getName() << " " << s << std::endl;

		d_inout.setValue(d_inout.getValue()+1);
//        std::this_thread::sleep_for(std::chrono::seconds(1));
//        d_data.setValue(s + 1);
    }

};



int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

}
