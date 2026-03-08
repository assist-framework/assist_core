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

    Iterable<core::BaseConnectable> getConnectable() override {
        auto iterable = makeMultiIterable<core::BaseConnectable>()
                            .addTransform(m_params,[](BaseParams* p){ return p->getConnectable(); })
                            .addContainer(m_links)
                            .addContainer(m_data_out);

        for (unsigned i=0;i<getTasks().size();i++) {
            auto task = getTasks()[i];

            auto input = task->get_inputs();
            iterable.addFilter(input,[](BaseTaskInput * in) { return dynamic_cast<BaseConnectable*>(in); });

            auto out_signals = task->getOutputSignals();
            iterable.addTransform(out_signals,[](BaseSignalOut* s) { return s; });

        }

        return iterable;
    }
};


}
