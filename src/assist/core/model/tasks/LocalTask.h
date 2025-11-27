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
class LocalTask : public virtual BaseLocalTask { // héritage multiple sur le pack Ts
    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
public:


    class LocalTaskPolicy : public BaseTaskPolicy {
        friend class LocalTask;
    public:

        BaseLocalTask * getTask() override { return m_task; }

    protected:
        LocalTask * m_task;

        inline void addInput(std::shared_ptr<BaseTaskInput> in) { BaseTaskPolicy::addInput(in); }

        inline void addRequirement(std::shared_ptr<BaseTaskRequirement> req) { BaseTaskPolicy::addRequirement(req); }

        LocalTaskPolicy(LocalTask * l)
        : m_task(l) {}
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

    unsigned execID() override { return m_owner->execID(this); }

    template<class T, typename... ARGS>
    LocalTask& addInput(ARGS&&... args) {
        std::shared_ptr<BaseTaskInput> sptr(new typename T::Policy(std::forward<ARGS&&>(args)...));
        sptr->m_task = this;
        m_policy.addInput(sptr);
        return *this;
    }

    template<class T, typename... ARGS>
    LocalTask& addRequirement(ARGS&&... args) {
        std::shared_ptr<BaseTaskRequirement> sptr(new typename T::Policy(args...));
        sptr->m_task = this;
        m_policy.addRequirement(sptr);
        updateValidity();
        return *this;
    }

    std::string getPath() { return m_owner->getPath(); }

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


