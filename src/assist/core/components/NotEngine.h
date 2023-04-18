#pragma once
#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>

#include <assist/core/components/RTScheduler.h>

namespace assist::core
{

class NotEngine : virtual public TaskNode
{
public:

	DataLinkIn<bool> d_input;
	DataLinkOut<bool> d_output;
	DataLinkIn<bool> d_input2;
	SignalIn d_triggerIn;
	SignalOut d_triggerOut;


    DataLinkIn<DataRTScheduler> d_scheduler_in;
    DataOut<DataRTScheduler> d_scheduler;

/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	NotEngine()
    : d_input(initLink(&d_input, "input", "link to scheduling data"))
    , d_output(initLink(&d_output, "output", "Number of ms ellapsed between updates"))
    , d_input2(initLink(&d_input2, "input2", "Number of ms ellapsed between updates"))
    , d_triggerIn(initLink(&d_triggerIn,"triggerIn","Trigger in"))
    , d_triggerOut(initLink(&d_triggerOut,"triggerOut","Trigger in"))
    , d_scheduler_in(initLink(&d_scheduler_in,"scheduler_in","Trigger in"))
    , d_scheduler(initData(&d_scheduler,"scheduler","Trigger in"))
	{
//		d_output.addOption(LinkOption::REQUIRED);

        installTask({ &d_input, &d_triggerIn, &d_scheduler_in}, std::bind(&NotEngine::execute,this),"Not engine")
        .addPolicy<TaskPolicy_Required>(std::list<BaseLink*>{&d_output,&d_input});


        installTask({ &d_scheduler_in}, std::bind(&NotEngine::test_data_out,this),"Test data out");
	}

	virtual ~NotEngine() = default;

    void execute() {
		d_output->setValue(!(d_input->getValue()));
		d_triggerOut.sendSignal();
	}

    void test_data_out() {
        std::cout << this->getName() << " is called !!! " << std::endl;
        DataRTScheduler & val = d_scheduler.beginEdit();
        val.update();
        d_scheduler.endEdit();
    }

};
}
