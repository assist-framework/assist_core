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
	DataLinkInOut<bool> d_inout;

/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	NotEngine()
    : d_input(initLink(&d_input, "input", "link to scheduling data"))
    , d_output(initLink(&d_output, "output", "Number of ms ellapsed between updates"))
    , d_inout(initLink(&d_inout, "inout", "Number of ms ellapsed between updates"))
	{
//		d_output.addOption(LinkOption::REQUIRED);

        installTask(std::bind(&NotEngine::execute,this),"Not engine")
		.addRequirements<TaskRequirement_Connected>(std::list<BaseLink*>{&d_output,&d_input})
		.addRequirements<TaskRequirement_DataValid>(std::list<BaseLink*>{&d_input})
		.addInputs< TaskInput_OnTaskValidation >()
        .addInputs< TaskInput_OnEvent<TaskEvent_Connection,TaskEvent_Modification> >({&d_input});

        installTask([](){std::cout <<"INOUT"<<std::endl;},"inout")
        .addInputs< TaskInput_OnEvent<TaskEvent_DataValidation> >({&d_inout});

        installTask([](){std::cout <<"INPUT"<<std::endl;},"input")
        .addInputs< TaskInput_OnEvent<TaskEvent_DataValidation> >({&d_input});
        installTask([](){std::cout <<"OUTPUT"<<std::endl;},"outpu")
        .addInputs< TaskInput_OnEvent<TaskEvent_DataValidation> >({&d_input});

        installTask([](){std::cout <<"INPUT"<<std::endl;},"input valid")
        .addInputs< TaskInput_OnEvent<TaskEvent_DataValidation> >({&d_input})
		.addRequirements<TaskRequirement_DataValid>(std::list<BaseLink*>{&d_input})
		.addInputs< TaskInput_OnTaskValidation >();
	}

	virtual ~NotEngine() = default;

    void execute() {
        d_output.setValue(!(d_input.getValue()));
	}


};
}
