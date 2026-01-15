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
#include <assist/core/model/links/Signals.h>

namespace assist::core {

class Base;
class TaskNode;
class BaseLink;

// Classe locale avec variadic template
class LocalTask : public virtual BaseLocalTask, public virtual SignalContainer { // héritage multiple sur le pack Ts
    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
    friend class TaskBuilder;
public:

    LocalTask()
    : m_internal_data(this)
    {}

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


