#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

class TestRT : public TaskNode {
public:

    DataLinkIn<RTScheduler> d_link_in;
    DataLinkOut<int> d_link_out;
    DataLinkOut<double> d_link_out2;

    TestRT()
    : d_link_in(initLink(&d_link_in,"rt_scheduler","rtScheduler"))
    , d_link_out(initLink(&d_link_out,"ncall","rtScheduler"))
    , d_link_out2(initLink(&d_link_out2,"ellapsed","rtScheduler")) {
//        d_link.addOption(REQUIRED|EXEC);
    }

    void execute() override {
        std::cout << "I'm executing " << std::endl;

//        Data<RTScheduler> & link = d_link_in.getLink()->getData();

//        m_ncall++;
//        m_ell = link.getValue().getEll();
//        d_link_out.setValue(m_ncall);
//        d_link_out2.setValue(m_ell);
    }

private:
    int m_ncall;
    double m_ell;

};

int TestTaskClass = RegisterObject("TestTask")
.add<TestRT>();


}
