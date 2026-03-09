#pragma once

#include <set>
#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <memory>

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class TaskNode : public virtual BaseNode, public virtual TaskContainer, public virtual BaseLinkContainer, public virtual core::SignalContainer {
public:
    typedef std::shared_ptr<TaskNode> SPtr;

    const char * getName() const override { return BaseNode::getName();}

    std::string getPath() const override { return BaseNode::getPath(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void finalize() override {
        for(BaseLocalTask * task : getTasks()) {
            task->finalize_policy(task);
        }
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        auto iterable = makeMultiIterable<core::BaseConnectable>();

        iterable.add(getConnectableParams());
        iterable.addContainer(m_links);
        iterable.addContainer(m_data_out);

        for (unsigned i=0;i<getTasks().size();i++) {
            auto task = getTasks()[i];

            iterable.addFilter(task->get_inputs(),[](BaseTaskInput * in) { return dynamic_cast<BaseConnectable*>(in); });
            iterable.addTransform(task->getOutputSignals(),[](BaseSignalOut * s) { return s; });
        }

        return iterable;
    }

};

using AssistNode=TaskNode;


}
