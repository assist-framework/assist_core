#include <ros2/flow/Task.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

class TestTask : public BaseTask {
public:

    Params<int> d_toto;

    TestTask()
    : d_toto(initParams(&d_toto,"toto","input toto")) {}

    void execute() {

    }


};

int TestTaskClass = RegisterObject("TestTask")
.add<TestTask>();

int IntDataClass = RegisterObject("Data<int>")
.add<DataNode<int>>();

}
