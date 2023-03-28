#pragma once
#include <ros2/flow/model/Base.h>
#include <ros2/flow/helper/Scheduler.h>
#include <chrono>

#include <ros2/flow/model/DataNode.h>
#include <ros2/flow/model/TaskNode.h>



namespace ros2::flow
{

class NotEngine : virtual public TaskNode
{
public:

	DataLinkIn<bool> d_input;
	DataLinkOut<bool> d_output;

/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
	NotEngine()
	: d_input(initLink(&d_input, "input", "link to scheduling data")),
	  d_output(initLink(&d_output, "output", "Number of ms ellapsed between updates"))
	{
		d_output.addOption(LinkOption::REQUIRED);
	}

	virtual ~NotEngine() = default;

	void execute() override
	{
		d_output->setValue(!(d_input->getValue()));
	}

};
}
