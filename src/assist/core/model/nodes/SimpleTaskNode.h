#pragma once

#include <cmath>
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

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~SimpleTaskNode() { SimpleTaskNode::destroySentinelle(); }

    const char * getName() const override { return BaseNode::getName();}

    const char * getHelp() const override { return BaseNode::getDescription(); }

    core::BaseLocalTask * getTask() { return this; }

    unsigned execID() override { return 0; }

    BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }

    bool isDeleting() override { return BaseNode::isDeleting(); }

};


}
