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
//	DataLinkInOut<bool> d_inout;
    Params<bool> d_trigger;

/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	NotEngine()
    : d_input(initLink(&d_input, "input", "link to scheduling data"))
    , d_output(initLink(&d_output, "output", "Number of ms ellapsed between updates"))
    , d_trigger(initParams(&d_trigger, "trigger", "Number of ms ellapsed between updates"))
    {
        installTask("Not engine", std::bind(&NotEngine::execute,this,std::placeholders::_1))
        .addRequirements<TaskRequirement_Connected>({&d_output,&d_input})
//        .addRequirements<TaskRequirement_DataValid>({&d_input})
        .addInputs<TaskInput_OnTaskValidation>()
//        .addInputs<TaskInput_OnDataValidation>({&d_output,&d_input})
        .addInputs<TaskInput_OnModification>({&d_input,&d_trigger})
        ;


//        installTask("inout", [this](TaskEvent::SPtr){serr <<"INOUT"<< sendl;})
//        .addInputs< TaskInput_OnDataValidation >({&d_inout});

//        installTask("input", [this](TaskEvent::SPtr){sout <<"INPUT"<< sendl;})
//        .addInputs< TaskInput_OnDataValidation >({&d_input});

//        installTask("output", [this](TaskEvent::SPtr){std::cout <<"OUTPUT"<<std::endl;})
//        .addInputs< TaskInput_OnDataValidation >({&d_input});

//        installTask("input valid", [this](TaskEvent::SPtr){std::cout <<"INPUT"<<std::endl;})
//        .addInputs< TaskInput_OnDataValidation >({&d_input})

//		.addRequirements<TaskRequirement_DataValid>(std::list<BaseLink*>{&d_input})
//		.addInputs< TaskInput_OnTaskValidation >();
	}

	virtual ~NotEngine() = default;

    void execute(TaskEvent *) {
        std::cout << "TASK NOT ENGINE EXECUTED in:" << d_input.getValue() << " out:" << d_output.getValue() << std::endl;

        std::cout << "NMODIFS in:" << d_input.getNumberOfModification() << " out:" << d_output.getNumberOfModification() << std::endl;
//        d_output.beginEdit().p_validity.setValue(!d_input.getValue().p_validity.getValue());
//        d_output.endEdit();
        d_output.setValue(! d_input.getValue());

        std::cout << "END in:" << d_input.getValue() << " out:" << d_output.getValue() << std::endl;
	}


};
}
