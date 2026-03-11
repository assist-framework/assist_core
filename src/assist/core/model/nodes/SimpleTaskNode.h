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

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~SimpleTaskNode() {
        destroySentinelle();
    }

    std::string getPath() const override { return BaseNode::getPath(); }

    const char * getName() const override { return BaseNode::getName();}

    const char * getHelp() const override { return BaseNode::getDescription(); }

    core::BaseLocalTask * getTask() { return this; }

    unsigned execID() override { return 0; }

    TaskContainer * getTaskContainer() override { return this; }

    Iterable<core::BaseConnectable> getConnectable() const override {
        auto iterable = makeMultiIterable<core::BaseConnectable>()
                            .add(getConnectableParams())
                            .addContainer(m_links)
                            .addContainer(m_data_out);

        for (unsigned i=0;i<getTasks().size();i++) {
            auto task = getTasks()[i];

            iterable.addFilter(task->get_inputs(),[](BaseTaskInput * in) { return dynamic_cast<BaseConnectable*>(in); });
            iterable.addTransform(task->getOutputSignals(),[](BaseSignalOut * s) { return s; });
        }

        return iterable;
    }
};


}
