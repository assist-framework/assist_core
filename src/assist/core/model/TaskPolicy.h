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

    TaskPolicy_Required(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if (dataLink) m_link_required.insert(dataLink);
            else std::cerr << "Cannot add link " << (*it)->getName() << " in TaskPolicy_Required as it is not a datalink" << std::endl;
        }
    }

//    void setup(TaskNode::LocalTask::SPtr t) override {
//        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
//            t.registerInput(*it);
//        }
//    }

    bool allConnected() {
        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
            if(! (*it)->isConnectedToData()) return false;
        }
        return true;
    }

    bool canExecute(TaskEvent::SPtr /*ev*/,const BaseLink * /*l*/) override {
//        if (ev->type() == TaskEvent::EVENT_MODIFICATION) {
//            auto it = m_link_required.find((BaseDataLink*) l);
//            if (it != m_link_required.cend()) return false;

//            return allConnected();
//        } else if (ev->type() == TaskEvent::EVENT_CONNECTION) {
//            return allConnected();
//        }

//        return false;

        return allConnected();
    }

    void addInput(BaseDataLink * l) {
        m_link_required.insert(l);
    }

    void removeInput(BaseDataLink * l) {
        m_link_required.erase(l);
    }

private:
    std::set<BaseDataLink*> m_link_required;
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_AllNodeInputRequired : public TaskPolicy {
public:
    TaskPolicy_AllNodeInputRequired() {}

    bool canExecute(TaskEvent::SPtr ,const BaseLink *) override {
        for (auto it=m_task->getNode()->getInputLinks().cbegin();it!=m_task->getNode()->getInputLinks().cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if(dataLink && !(dataLink->isConnectedToData())) return false;
        }
        return true;
    }

    void setup(TaskNode::LocalTask::SPtr task) override {
        m_task = task.get();
    }

private:
    TaskNode::LocalTask * m_task;
};


//This task policy will execute as soon as all required connection are
class TaskPolicy_OnConnection : public TaskPolicy {
public:

    bool canExecute(TaskEvent::SPtr ev,const BaseLink *) override {
        return ev->type()==TaskEvent::EVENT_CONNECTION;
    }
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_OnDisconnection : public TaskPolicy {
public:

    bool canExecute(TaskEvent::SPtr ev,const BaseLink *) override {
        return ev->type()==TaskEvent::EVENT_DISCONNECTION;
    }
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_OnModification : public TaskPolicy {
public:

    bool canExecute(TaskEvent::SPtr ev,const BaseLink * ) override {
        return ev->type()==TaskEvent::EVENT_MODIFICATION;
    }
};

template<class EVENT>
class TaskPolicy_OnEvent : public TaskPolicy {
public:

    bool canExecute(TaskEvent::SPtr ev,const BaseLink * ) override {
        return ev->type()==TaskEvent::EVENT_DEFAULT &&
               std::dynamic_pointer_cast<EVENT>(ev)!=NULL;
    }
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_OnConnectionAndModification : public TaskPolicy {
public:

    bool canExecute(TaskEvent::SPtr ev,const BaseLink * ) override {
        return ev->type()==TaskEvent::EVENT_MODIFICATION ||
               ev->type()==TaskEvent::EVENT_CONNECTION;
    }
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_Function: public TaskPolicy {
public:

    TaskPolicy_Function(std::function<bool()> f)
    : m_function(f) {}

    bool canExecute(TaskEvent::SPtr ,const BaseLink * ) override {
        return m_function();
    }


private:
    std::function<bool()> m_function;
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_OneModificationEach : public TaskPolicy {
public:

    TaskPolicy_OneModificationEach(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if (dataLink) addInput(dataLink);//link->getNumberOfModification();
            else std::cerr << "Cannot add link " << (*it)->getName() << " in TaskPolicy_Required as it is not a datalink" << std::endl;
        }
    }

    bool canExecute(TaskEvent::SPtr ,const BaseLink * ) override {

        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
            BaseDataLink* link = it->first;

            if(link->getNumberOfModification() == it->second) {
                return false;
            }
        }

        for (auto it=m_link_required.begin();it!=m_link_required.end();it++) {
            it->second = it->first->getNumberOfModification();
        }
        return true;
    }

    inline void addInput(BaseDataLink * l) {
        m_link_required[l] = l->getNumberOfModification();
    }

    inline void removeInput(BaseDataLink * l) {
        m_link_required.erase(l);
    }

private:
    std::map<BaseDataLink*,long> m_link_required;

};

}
