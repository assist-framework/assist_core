#pragma once

#include <set>
#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <memory>

#include <assist/core/model/nodes/TaskNode.h>

namespace assist::core {

class SimpleTaskNode : public virtual TaskNode,
                       public virtual BaseLocalTask {
public:
    typedef std::shared_ptr<SimpleTaskNode> SPtr;
    typedef std::weak_ptr<SimpleTaskNode> WPtr;

    SimpleTaskNode()
    : BaseLocalTask() {
        register_task(this);
    }

    std::string getPath() const override { return BaseNode::getPath(); }

    const char * getName() const override { return BaseNode::getName();}

    const char * getHelp() const override { return BaseNode::getDescription(); }

    core::BaseLocalTask * getTask() { return this; }

    unsigned execID() override { return 0; }

    TaskContainer * getTaskContainer() override { return this; }

    Iterable<core::BaseConnectable>::AnyIterable getConnectable() override {
        auto params = makeTransformIterable<core::BaseConnectable>(m_params,[](BaseParams* p){ return p->getConnectable(); });

        return makeMultiIterable<core::BaseConnectable>(params,m_links,m_data_out);
    }
};


}
