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

class TaskNode : public virtual BaseNode, public virtual BaseLinkContainer {
public:
    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    const char * getName() const override { return BaseNode::getName();}

    virtual const char * getHelp() const = 0;

    const std::string getPath() const override { return getName(); }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    core::BaseConnectable * getConnectable(const std::string & name) override {
        return BaseLinkContainer::getConnectable(name);
    }


};


}
