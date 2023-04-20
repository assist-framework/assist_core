#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/TaskNode.h>

namespace assist::core {

using TaskPolicy=TaskNode::LocalTask::SPtr::TaskPolicy;

//This task policy will execute as soon as all required connection are
class TaskPolicy_Required : public TaskPolicy {
public:
    TaskPolicy_Required(std::list<BaseLink*> l)
    : m_link_required(l) {}

    bool canExecute(BaseLink* ) override {
        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
			BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if(dataLink && !(dataLink->isConnected())) return false;
        }
        return true;
    }

//    void setup(TaskNode::LocalTask::SPtr task) override {
//        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
//            task.registerInput(*it);
//        }
//    }

private:
    std::list<BaseLink*> m_link_required;
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_AllInputRequired : public TaskPolicy {
public:
    TaskPolicy_AllInputRequired() {}

    bool canExecute(BaseLink* ) override {
        for (auto it=m_task->getInputs().cbegin();it!=m_task->getInputs().cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if(dataLink && !(dataLink->isConnected())) return false;
        }
        return true;
    }

    void setup(TaskNode::LocalTask::SPtr task) override {
        m_task = task.get();
    }

private:
    TaskNode::LocalTask * m_task;
};



}
