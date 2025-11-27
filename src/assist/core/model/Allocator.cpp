#include <assist/core/model/Allocator.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

ParamsContainer* Initializer::as_params_container() {
    return dynamic_cast<ParamsContainer*>(this);
}

BaseLinkContainer * Initializer::as_link_container() {
    return dynamic_cast<BaseLinkContainer*>(this);
}

TaskContainer * Initializer::as_task_container() {
    return dynamic_cast<TaskContainer*>(this);
}

BaseLocalTask * Initializer::as_local_task() {
    return dynamic_cast<BaseLocalTask*>(this);
}

}
