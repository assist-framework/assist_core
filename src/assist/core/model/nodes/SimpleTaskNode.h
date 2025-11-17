#pragma once

#include <set>
#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <memory>

#include <assist/core/model/nodes/TaskNode.h>

namespace assist::core {

class SimpleTaskNode : public TaskNode,
                       public virtual BaseLocalTask {
public:
    typedef std::shared_ptr<SimpleTaskNode> SPtr;
    typedef std::weak_ptr<SimpleTaskNode> WPtr;

    SimpleTaskNode()
    : BaseLocalTask()
//    , m_numberOfExecution(0)
    {
        register_task(this);
    }

    const char * getName() const override { return BaseNode::getName();}

    const char * getHelp() const override { return BaseNode::getDescription(); }

    core::BaseLocalTask * getTask() { return this; }

//    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

//    void stepExecCount() override { m_numberOfExecution++; }

//    unsigned getExecId() const override { return 0; }

//    unsigned long getNbExec() const override { return m_numberOfExecution; }

//protected:
//    unsigned long m_numberOfExecution;
};


}
