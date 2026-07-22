#pragma once

#include <cmath>
#include <memory>

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class TaskNode : public virtual BaseNode, public virtual TaskContainer, public virtual BaseLinkContainer, public virtual core::SignalContainer {
public:
    typedef std::shared_ptr<TaskNode> SPtr;

    const char * getName() const override { return BaseNode::getName();}

    bool isChild(core::BaseConnectableOwner * o) override {
        if (o == this) return true;
        for (auto t : getTasks()) {
            if (o == t) return true;
        }
        return false;
    }

    void finalize() override {
        for (auto t : getTasks())
            t->m_deleting = false;

        BaseNode::finalize();
    }

    void beginDelete() override {
        for (auto t : getTasks())
            t->m_deleting = true;
    }

};

using AssistNode=TaskNode;


}
