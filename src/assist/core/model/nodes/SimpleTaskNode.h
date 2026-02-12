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
    {
        register_task(this);
    }

    const char * getName() const override { return BaseNode::getName();}

    const char * getHelp() const override { return BaseNode::getDescription(); }

    core::BaseLocalTask * getTask() { return this; }

    std::string getPath() const override {
        if (m_block) return m_block->getPath() + "." + getName();
        else return getName();
    }

    unsigned execID() override { return 0; }
};


}
