#pragma once

#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/Base.h>

namespace assist::core {

class TaskInput_OnConnection : public virtual TaskInput_onEvent<TaskEvent_Connection> {
public:

    virtual void on_connection(core::TaskEvent_Connection * ) = 0;

    inline void call_task(core::TaskEvent_Connection * ev) override { on_connection(ev); }
};

class TaskInput_OnModification : public virtual TaskInput_onEvent<TaskEvent_Modification>,
                                 public virtual TaskInput_onEvent<TaskEvent_Connection>,
                                 public virtual TaskInput_onEvent<TaskEvent_Disconnection> {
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
       for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
           (*it)->add_task_on_event(this);
           (*it)->signal_connection.add_task_on_event(this);
           (*it)->signal_disconnection.add_task_on_event(this);
//            (*it)->signal_connection.listen_start(this,
//                                                  std::bind(&TaskInput_OnModification::notify_connection,this,std::placeholders::_1));

//            (*it)->signal_disconnection.listen_start(this,
//                                                     std::bind(&TaskInput_OnModification::notify_disconnection,this,std::placeholders::_1));
       }
    }

    void uninstall() {
        std::cout << "TaskInput_OnModification uninstall" << std::endl;
        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->del_task_on_event(this);
            (*it)->signal_connection.del_task_on_event(this);
            (*it)->signal_disconnection.del_task_on_event(this);
 //            (*it)->signal_connection.listen_start(this,
 //                                                  std::bind(&TaskInput_OnModification::notify_connection,this,std::placeholders::_1));

 //            (*it)->signal_disconnection.listen_start(this,
 //                                                     std::bind(&TaskInput_OnModification::notify_disconnection,this,std::placeholders::_1));
        }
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

    inline void call_task(core::TaskEvent_Modification * ev) override { on_modification(ev); }

    inline void call_task(core::TaskEvent_Disconnection * ev) override {
        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->del_task_on_event(this);
    }

    inline void call_task(core::TaskEvent_Connection * ev) override {
        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->add_task_on_event(this);
    }

protected:
    std::set<ConnectableInputTask*> m_inputs_data_link;
};


class TaskInput_OnTaskValidation : public virtual TaskInput_onEvent<TaskEvent_TaskValidation> {
public:

    virtual ~TaskInput_OnTaskValidation() {}

    virtual void on_validation(core::TaskEvent_TaskValidation * ) = 0;

    void install() {
        std::cout << "TaskInput_OnTaskValidation install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_task(core::TaskEvent_TaskValidation * ev) override { on_validation(ev); }
};

class TaskInput_OnSignalModification : public virtual TaskInput_onEvent<TaskEvent_Modification> {
public:

    virtual void on_signal(core::TaskEvent_Modification * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignalModification install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_task(core::TaskEvent_Modification * ev) override { on_signal(ev); }
};



template<class T>
class TaskInput_OnSignal : public virtual TaskInput_onEvent<T> {
public:

    virtual void on_signal(T * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignal install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_task(T * ev) override { on_signal(ev); }
};

class TaskInput_OnAnySignal : public virtual TaskInput_onEvent<TaskEvent> {
public:

    virtual void on_signal() = 0;

    void install() {
        std::cout << "TaskInput_OnAnySignal install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_task(core::TaskEvent * ) override { on_signal(); }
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

};


}

namespace assist {

typedef core::TaskInput_OnModification TaskInput_OnModification;
typedef core::TaskInput_OnTaskValidation TaskInput_OnTaskValidation;
typedef core::TaskInput_OnAnySignal TaskInput_OnAnySignal;

}
