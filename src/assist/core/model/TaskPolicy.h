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

    void setup(TaskNode::LocalTask::SPtr task) override {
        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
            task.registerInput(*it);
        }
    }

private:
    std::list<BaseLink*> m_link_required;
};

//class TaskPolicy_Required_and_Once : public TaskNode::TaskPolicy {
//public:
//    TaskPolicy_Required_Once(LocalTask * t, std::list<BaseDataLink*> l)
//    : m_link_required(l) {}

////    void clear() {
////        m_activated.clear();
////    }

//    void setup(LocalTask * t) {
//        for (auto it=t->getInputs().cbegin();it!=t->getInputs().cend();it++) {
//            m_activated[*it] = false;
//        }
//    }

//    bool canExecute(BaseDataLink* l) override {
//        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
//            if(! (*it)->isConnected()) {
////                (*it)->getLinked()->getNumberOfModification();
////                invalidate();
//                return false;
//            }
//        }

////        auto it_link=m_activated.find(l);
////        if (it_link ==

//        return true;
//    }

////    void invalidate() {
////        for (auto it=m_activated.begin();it!=m_link_required.end();it++) {
////            it->second = false;
////        }
////    }

//private:
//    std::list<BaseDataLink*> m_link_required;
//    std::map<BaseDataLink*, unsigned> m_activated;
//};


}
