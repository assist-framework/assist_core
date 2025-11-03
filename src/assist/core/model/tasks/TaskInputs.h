#pragma once

#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/BaseLinks.h>

namespace assist::core {

class BaseTaskInput {
public:

    virtual ~BaseTaskInput() {}

    BaseLocalTask * getTask() { return m_task; }

    void setTask(BaseLocalTask * t) { m_task = t; }

protected:
    BaseLocalTask * m_task;
};

class TaskInput_OnModification : public virtual BaseTaskInput {
public:

    virtual ~TaskInput_OnModification() {}

    void addInputModification(const std::list<ConnectableInputTask *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            addInput(*it);
        }
    }

    void addInput(ConnectableInputTask * in) {
        m_inputs_data_link.insert(in);
        in->allocator()->add_delete_callback(this,[this,in](){
            m_inputs_data_link.erase(in);
        });
    }

    virtual void on_modification(core::TaskEvent_Modification * ) = 0;

    void install() {
        std::cout << "TaskInput_OnModification install" << std::endl;
//        LocalTask * task = getTask();
//        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
//            (*it)->add_task_on_event(t);

//            (*it)->signal_connection.listen_start(this,
//                                                  std::bind(&TaskInput_OnModification::notify_connection,this,std::placeholders::_1));

//            (*it)->signal_disconnection.listen_start(this,
//                                                     std::bind(&TaskInput_OnModification::notify_disconnection,this,std::placeholders::_1));
//        }
    }

    void uninstall() {

    }

//    void notify_connection(TaskEvent_Connection * ev) {
//        LocalTask*  task = getTask();
//        if (ev->getDst() == NULL) return;

//        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
//        if (!link) return;

//        auto it = m_inputs_data_link.find(link);
//        if (it==m_inputs_data_link.cend()) return;

//        ev->getDst()->add_task_on_event(typeid(T),task);
//    }

//    void notify_disconnection(TaskEvent_Disconnection * ev) {
//        LocalTask * task = getTask();
//        if (!task) return;
//        if (ev->getDst() == NULL) return;

//        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
//        if (!link) return;

//        auto it = m_inputs_data_link.find(link);
//        if (it==m_inputs_data_link.cend()) return;

//        ev->getDst()->del_task_on_event(typeid(T), task);
//    }

//    std::string toString() override {
//        std::string res;
//        for (auto it = m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
//            if (it!=m_inputs_data_link.cbegin()) res+=", ";
//            // res+="@";
//            res+=(*it)->getName();
//        }
//        return res;
//    }

protected:
    std::set<ConnectableInputTask*> m_inputs_data_link;
};


class TaskInput_OnTaskValidation : public virtual BaseTaskInput {
public:

    virtual ~TaskInput_OnTaskValidation() {}

    virtual void on_validation(core::TaskEvent_TaskValidation * ) = 0;

    void install() {
        std::cout << "TaskInput_OnTaskValidation install" << std::endl;
    }

    void uninstall() {

    }
};

class TaskInput_OnSignalModification : public virtual BaseTaskInput {
public:

    virtual void on_signal(core::TaskEvent_Modification * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignalModification install" << std::endl;
    }

    void uninstall() {

    }
};



template<class T>
class TaskInput_OnSignal : public virtual BaseTaskInput {
public:

    virtual void on_signal(T * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignal install" << std::endl;
    }

    void uninstall() {

    }
};

class TaskInput_OnAnySignal : public virtual BaseTaskInput {
public:

    virtual void on_signal() = 0;

    void install() {
        std::cout << "TaskInput_OnAnySignal install" << std::endl;
    }

    void uninstall() {

    }
};


template <typename... Ts>
class TaskInput : public virtual InstallableTask, public virtual Ts... { // héritage multiple sur le pack Ts
public:

    virtual ~TaskInput() {}

    void intall_inputs_on_links() override {
        // Appelle TS::install() pour chaque type dans Ts...
        (Ts::install(), ...);
    }

    void unintall_inputs_on_links() override {
        // Appelle TS::uninstall() pour chaque type dans Ts...
        (Ts::uninstall(), ...);
    }

    void setInputTask(BaseLocalTask * task) override {
        this->setTask(task);
    }
};


}

namespace assist {

typedef core::TaskInput_OnModification TaskInput_OnModification;
typedef core::TaskInput_OnTaskValidation TaskInput_OnTaskValidation;
typedef core::TaskInput_OnAnySignal TaskInput_OnAnySignal;

}
