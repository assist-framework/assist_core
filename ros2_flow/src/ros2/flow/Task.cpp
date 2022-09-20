#include <ros2/flow/Task.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

BaseDataLink::BaseDataLink(const std::string & name, const std::string & help, BaseTask * o) {

}


class TestTask : public BaseTask {
public:

    DataLink<int> d_toto;

    TestTask()
    : d_toto(addInput(&d_toto,"toto","input toto")) {}

    void execute() {

    }


};

int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

int IntDataClass = RegisterObject("Data<int>")
.add<DataNode<int>>();

}
