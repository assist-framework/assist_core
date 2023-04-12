#pragma once
#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>



namespace assist::core
{

class NotEngine : virtual public TaskNode
{
public:

	DataLinkIn<bool> d_input;
	DataLinkOut<bool> d_output;
//	DataLinkInOut<double> d_inout;
	SignalIn d_triggerIn;
	SignalIn d_triggerIn2;
	SignalOut d_triggerOut;
	SignalOut d_triggerOut2;
	SignalOut d_triggerOut3;

/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	NotEngine()
    : d_input(initLink(&d_input, "input", "link to scheduling data"))
    , d_output(initLink(&d_output, "output", "Number of ms ellapsed between updates"))
//    , d_inout(initLink(&d_inout, "inout", "Number of ms ellapsed between updates"))
	, d_triggerIn(initSignal(&d_triggerIn,"triggerIn","Trigger in"))
	, d_triggerIn2(initSignal(&d_triggerIn2,"triggerIn2","Trigger in"))
	, d_triggerOut(initSignal(&d_triggerOut,"triggerOut","Trigger in"))
	, d_triggerOut2(initSignal(&d_triggerOut2,"triggerOut2","Trigger in"))
	, d_triggerOut3(initSignal(&d_triggerOut3,"triggerOut3","Trigger in"))
	{
//		d_output.addOption(LinkOption::REQUIRED);

        installTask({ &d_input }, std::bind(&NotEngine::execute,this))
        .setPolicy<TaskPolicy_Required>(std::list<BaseDataLink*>{&d_output});
	}

	virtual ~NotEngine() = default;

    void execute() {
		d_output->setValue(!(d_input->getValue()));
	}

};
}
