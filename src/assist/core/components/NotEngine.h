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

class MyBoolValid : public ParametricObject {
public:

    Params<bool> p_validity;

    MyBoolValid()
    : p_validity(initParams(&p_validity,false, "valid","validity"))
    , m_valid(false) {
        p_validity.addCallback([this]() {
           m_valid = p_validity.getValue();
        });
    }

    friend void operator<<(DataEvent_Init & init,MyBoolValid & v) {
        v.p_validity.setOwner(init.getOwner());
    }

    friend inline bool operator<<(const DataEvent_Validity & dv,const MyBoolValid & val) {
        return val.p_validity.getValue();
    }

    friend std::istream& operator>>(std::istream& in, MyBoolValid& t) {
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator<<(std::ostream& out, const MyBoolValid& t) {
        if (t.m_valid) out << "True";
        else out << "False";
        return out;
    }

private:
    bool m_valid;

};

class NotEngine : virtual public TaskNode
{
public:

    DataLinkIn<MyBoolValid> d_input;
    DataLinkOut<MyBoolValid> d_output;
//	DataLinkInOut<bool> d_inout;


/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	NotEngine()
    : d_input(initLink(&d_input, "input", "link to scheduling data"))
    , d_output(initLink(&d_output, "output", "Number of ms ellapsed between updates"))
//    , d_inout(initLink(&d_inout, "inout", "Number of ms ellapsed between updates"))
	{
//		d_output.addOption(LinkOption::REQUIRED);

        installTask("Not engine", std::bind(&NotEngine::execute,this,std::placeholders::_1))
		.addRequirements<TaskRequirement_Connected>(std::list<BaseLink*>{&d_output,&d_input})
		.addRequirements<TaskRequirement_DataValid>(std::list<BaseLink*>{&d_input})
//		.addInputs< TaskInput_OnTaskValidation >()
        .addInputs< TaskInput_OnModification >({&d_input});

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

    void execute(TaskEvent::SPtr) {
        std::cout << "TASK NOT ENGINE EXECUTED" << std::endl;
        d_output.beginEdit().p_validity.setValue(!d_input.getValue().p_validity.getValue());
        d_output.endEdit();
	}


};
}
