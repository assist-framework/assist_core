#pragma once

#include <string>
#include <cmath>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/InternalData.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/Base.h>

namespace assist::core {

class Base;
class TaskNode;
class BaseLink;

// Classe locale avec variadic template
class LocalTask : public virtual BaseLocalTask, public virtual SignalContainer {
    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
    friend class TaskBuilder;
public:

    LocalTask(BaseInitTask const& init)
    : m_owner(init.m_owner)
    , m_sub_task_name(init.m_name)
    , m_sub_task_desc(init.m_help)
    , m_internal_data(this)
    {
        init.m_owner->register_task(this);
    }

    virtual ~LocalTask() {
        owner()->unregister_task(this);
    }

    BaseLocalTask * getTask() { return this; }

    inline TaskContainer * owner() { return m_owner;}

    inline const TaskContainer * owner() const { return m_owner;}

    InternalDataContainer & internalData() override { return m_internal_data; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return m_sub_task_name; }

    const char * getHelp() const override { return m_sub_task_desc; }

    unsigned execID() override { return m_owner->execID(this); }

    std::string getPath() const override { return m_owner->getPath(); }

    TaskContainer * getTaskContainer() override { return m_owner; }

    std::string getConnectablePath(const std::string & c_name) const override { return m_owner->getConnectablePath(c_name); }

    core::BaseConnectable * getConnectable(const std::string & name) override { return m_owner->getConnectable(name); }

    ContainerContext * getContainerContext() const override { return m_owner->getContainerContext(); }

protected:
    TaskContainer * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    InternalDataContainer m_internal_data;

    void init_task(const char * name, const char * desc, TaskContainer * c) {
         m_owner = c;
         m_sub_task_name = name;
         m_sub_task_desc = desc;
    }

};

}


namespace assist {

using LocalTask=core::LocalTask;

}


