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
#include <assist/core/model/tasks/TaskPolicy.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class TaskNode : public virtual BaseNode, public virtual TaskContainer, public virtual BaseLinkContainer, public virtual core::SignalContainer {
public:
    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    const char * getName() const override { return BaseNode::getName();}

    std::string getPath() const override { return getName(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void validate_node() override {
        for(BaseLocalTask * task : getTasks()) {
            task->getPolicy()->install_requirements(task);
            for(BaseTaskInput* input : task->getPolicy()->get_inputs())
                input->finalize(task);
        
            task->getPolicy()->updateValidity();
        }
    }
//    std::string getPath() override { return std::string(getName())+"/"; }
};

using AssistNode=TaskNode;


}
