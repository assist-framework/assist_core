#pragma once

#include <string>
#include <cmath>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/links/Signals.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/tasks/TaskEvent.h>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class Base;
class TaskNode;
class BaseLink;



// Classe locale avec variadic template
class LocalTask : public virtual BaseLocalTask,
                  public virtual InternalDataOwner { // héritage multiple sur le pack Ts

    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
public:


    class LocalTaskPolicy : public BaseTaskPolicy {
    public:

        LocalTaskPolicy(LocalTask * l)
        : m_task(l) {}


        BaseLocalTask * getTask() override { return m_task; }

    protected:
        LocalTask * m_task;
    };


    LocalTask(const BaseInitTask & init)
    : m_owner(init.m_owner)
    , m_sub_task_name(init.m_name)
    , m_sub_task_desc(init.m_help)
    , m_internal_data(this)
    , m_policy(this)
    {
        owner()->register_task(this);
    }

    virtual ~LocalTask() {
        owner()->unregister_task(this);
    }

    BaseTaskPolicy * getPolicy() override { return &m_policy; }

    BaseLocalTask * getTask() { return this; }

    inline TaskContainer * owner() { return m_owner;}

    inline const TaskContainer * owner() const { return m_owner;}

    InternalDataContainer & internalData() override { return m_internal_data; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return m_sub_task_name; }

    const char * getHelp() const override { return m_sub_task_desc; }

protected:
    TaskContainer * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    InternalDataContainer m_internal_data;
    LocalTaskPolicy m_policy;
};

}


namespace assist {

using LocalTask=core::LocalTask;

}


