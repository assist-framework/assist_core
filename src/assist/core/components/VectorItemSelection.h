#pragma once
#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/factory/ClassEntry.h>

#include <assist/core/components/RTScheduler.h>

namespace assist::core
{

template<class T>
class VectorItemSelection : virtual public TaskNode
{
public:

	Params<unsigned> p_id;
	DataLinkIn<std::vector<T> > d_inVec;
	DataLinkOut<T> d_outElem;
/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	VectorItemSelection()
	: p_id(initParams(&p_id,(unsigned) 0, "elemId","elemId"))
	, d_inVec(initLink(&d_inVec, "inVec","dataType"))
	, d_outElem(initLink(&d_outElem, "outElem","dataType"))
	{
//        m_task = installTask("select", std::bind(&VectorItemSelection::execute,this,std::placeholders::_1))
//                .template addInputs<TaskInput_OnModification >({&d_inVec})
//				.template addInputs<TaskInput_OnTaskValidation >()
//				.template addRequirements<TaskRequirement_Connected >({&d_inVec,&d_outElem});

//        p_id.addCallback([this](){
//            m_task.execute(ev);
//        });
	}

    void execute(TaskEvent::SPtr) {
		if(d_inVec.getValue().size()>p_id.getValue())
		{
			d_outElem.setValue(d_inVec.getValue()[p_id.getValue()]);
		}
	}

	core::LocalTask::SPtr m_task;
};
}
