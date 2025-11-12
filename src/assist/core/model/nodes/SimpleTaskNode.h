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
    : m_numberOfExecution(0)
    , m_valid(true) {
        register_task(this);
    }

    const char * getName() const override { return BaseNode::getName();}

    core::BaseLocalTask * getTask() { return this; }

    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

    void stepExecCount() override { m_numberOfExecution++; }

    void updateValidity() override {
        bool prev_valid = isValid();

        m_valid = is_requirement_met();

        if (!prev_valid && isValid()) intall_inputs_on_links();
        else if (prev_valid && !isValid()) unintall_inputs_on_links();
    }

    unsigned getExecId() const override { return 0; }

    unsigned long getNbExec() const override { return m_numberOfExecution; }

    bool isValid() override { return m_valid; }

    void invalidate() {
        m_valid = false;
        unintall_inputs_on_links();
    }

protected:
    unsigned long m_numberOfExecution;
    bool m_valid;
};


}
