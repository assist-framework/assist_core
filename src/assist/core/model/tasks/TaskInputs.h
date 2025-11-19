#pragma once

#include "assist/core/helper/Cast.h"
#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>
#include <variant>
#include <unordered_set>
#include <typeindex>

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {


class TaskInput_OnModification : public virtual BaseTaskInput {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkInOut*, BaseDataOut*, BaseParams*>;
    typedef void (*Trampoline)(void*, core::TaskEvent_Modification*);

    TaskInput_OnModification(Trampoline t)
    : m_trampoline_modification(t)
    {}

    virtual ~TaskInput_OnModification() {
        auto in = m_inputs_data_link_in;
        for (auto& link : in) delInput(link);

        auto inout = m_inputs_data_link_inout;
        for (auto& link : inout) delInput(link);

        auto data = m_inputs_data_out;
        for (auto& link : data) delInput(link);
    }

    virtual void on_modification(core::TaskEvent_Modification * ) {}

    void addInputModification(const std::list<LinkVariant> & links) {
        for (const auto& v : links) {
            std::visit([this](auto* link) {  addInput(link); }, v);
        }
    }

    void addInput(BaseDataLinkIn * link) {
        m_inputs_data_link_in.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void addInput(BaseParams * link) {
        m_inputs_params.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void addInput(BaseDataLinkInOut * link) {
        m_inputs_data_link_inout.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void addInput(BaseDataOut * link) {
        m_inputs_data_out.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void delInput(BaseDataLinkIn * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_data_link_in.erase(link);
        link->signal_connection.del_input_on_event(getTask());
        link->signal_disconnection.del_input_on_event(getTask());
        uninstall_input(link,link->getLinked());
    }

    void delInput(BaseParams * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_params.erase(link);
        uninstall_input(link);
    }


    void delInput(BaseDataLinkInOut * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_data_link_inout.erase(link);
        uninstall_input(link);
    }

    void delInput(BaseDataOut * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_data_out.erase(link);
        uninstall_input(link);
    }

    void install() {
        for(auto & link : m_inputs_data_link_in) {
           link->signal_connection.add_input_on_event(getTask(),make_trampoline<&TaskInput_OnModification::connection>(),this);
           link->signal_disconnection.add_input_on_event(getTask(),make_trampoline<&TaskInput_OnModification::disconnection>(),this);
           install_input(link,link->getLinked());
        }
        for(auto & link : m_inputs_data_link_inout) {
           install_input(link);
        }
        for(auto & link : m_inputs_data_out) {
           install_input(link);
        }
        for(auto & link : m_inputs_data_out) {
           install_input(link);
        }
    }

    void uninstall() {
        //Warning ! uninstall is called after requirement ==> this means that the input link is not anymore connected
        //The following loop will not uninstall the signal since link->getLinked() = NULL (It's juste here for consistency)
        //That means that the input is still listening for connections. Therefore we will be notifyed opf disconnections and we can get the disonnected pin from the event
        // for(auto link : m_inputs_data_link_in) {
        //     uninstall_input(link,link->getLinked());
        // }
        for(auto & link : m_inputs_data_link_inout) {
            uninstall_input(link);
        }
        for(auto & link : m_inputs_data_out) {
            uninstall_input(link);
        }
        for(auto & link : m_inputs_params) {
            uninstall_input(link);
        }
    }

    std::string toString() const {
        std::string res = "[";
        for (const auto& link : m_inputs_data_link_in) res += std::string(link->getName()) + " ";
        for (const auto& link : m_inputs_data_link_inout) res += std::string(link->getName()) + " ";
        for (const auto& link : m_inputs_data_out) res += std::string(link->getName()) + " ";
        res += "]";
        return res;
    }

    inline const char * getInputName() const { return "modification"; }

    const std::type_info& typeInfo() const override { return typeid(TaskInput_OnModification); }

protected:
    std::set<BaseDataLinkIn*> m_inputs_data_link_in;
    std::set<BaseDataLinkInOut*> m_inputs_data_link_inout;
    std::set<BaseDataOut*> m_inputs_data_out;
    std::set<BaseParams*> m_inputs_params;
    Trampoline m_trampoline_modification;

    inline void install_input(BaseDataLinkIn * /*link*/,BaseConnectable * linked) {
        if (linked==NULL) return;
        for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
            if (auto sig = dynamic_cast<Signal<TaskEvent_Modification>*>(*it)) {
                sig->add_input_on_event(getTask(), m_trampoline_modification, this);
            }
        }
    }

    inline void uninstall_input(BaseDataLinkIn * link, BaseConnectable * linked) {
        if (!getTask()->isValid()) {
            link->signal_connection.del_input_on_event(getTask());
            link->signal_disconnection.del_input_on_event(getTask());
        }

        if (linked==NULL) return;
        for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
            if (auto sig = dynamic_cast<Signal<TaskEvent_Modification>*>(*it)) {
                sig->del_input_on_event(getTask());
            }
        }
    }

    template<class T>
    inline void install_input(T * link) {
        link->signal_modification.add_input_on_event(getTask(), m_trampoline_modification, this);
    }

    template<class T>
    inline void uninstall_input(T * link) {
        link->signal_modification.del_input_on_event(getTask());
    }

    void modification(core::TaskEvent_Modification * ev) {
        on_modification(ev);
    }

    void disconnection(core::TaskEvent_Disconnection * ev) {
        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                uninstall_input(link,ev->getDst());
                return;
            }
        }

        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                uninstall_input(link,ev->getSrc());
                return;
            }
        }
    }

    void connection(core::TaskEvent_Connection * ev) {
        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                install_input(link,ev->getDst());
                return;
            }
        }

        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
            auto it = m_inputs_data_link_in.find(link);
            if (it != m_inputs_data_link_in.cend()) {
                install_input(link,ev->getSrc());
                return;
            }
        }
    }

    TaskInput_OnModification()
    : m_trampoline_modification(make_trampoline<&TaskInput_OnModification::on_modification>())
    {}
};

class TaskInput_OnTaskValidation : public virtual BaseTaskInput {
public:

    virtual void on_validation(core::TaskEvent_TaskValidation * ) {}

    void install() {
        TaskEvent_TaskValidation ev(getTask());
        on_validation(&ev);
    }

    void uninstall() {}

    std::string toString() const { return "TaskInput_OnTaskValidation"; }

    inline const char * getInputName() const { return "task_validation"; }

    const std::type_info& typeInfo() const override { return typeid(TaskInput_OnTaskValidation); }
};

class TaskInput_OnTaskInvalidation : public virtual BaseTaskInput {
public:

    virtual void on_invalidation(core::TaskEvent_TaskInvalidation * ) = 0;

    void install() {}

    void uninstall() {
        TaskEvent_TaskInvalidation ev(getTask());
        on_invalidation(&ev);
    }

    std::string toString() const { return "NO IMPLEMENTED"; }

    inline const char * getInputName() const { return "task_invalidation"; }

    inline std::string getName() { return std::string(getTask()->getName()) + "::task_invalidation"; }

    const std::type_info& typeInfo() const override { return typeid(TaskInput_OnTaskInvalidation); }
};

class TaskInput_OnBaseSignal : public virtual BaseTaskInput {
public:

    bool canConnect(BaseSignal * sig) {
        return m_connect_callbacks.find(sig->getTypeInfo()) != m_connect_callbacks.end()
            || m_connect_callbacks.find(std::type_index(typeid(TaskEvent))) != m_connect_callbacks.end();
    }

    void connect(BaseSignal * sig) {
        auto it = m_connect_callbacks.find(sig->getTypeInfo());
        if(it == m_connect_callbacks.end())
            it = m_connect_callbacks.find(std::type_index(typeid(TaskEvent)));

        if(it == m_connect_callbacks.end())
            return;

        std::invoke(it->second, sig);
    }

    void disconnect(BaseSignal * sig) {
        auto it = m_disconnect_callbacks.find(sig->getTypeInfo());
        if(it == m_disconnect_callbacks.end())
            it = m_disconnect_callbacks.find(std::type_index(typeid(TaskEvent)));

        if(it == m_disconnect_callbacks.end())
            return;

        std::invoke(it->second, sig);
    }

    virtual std::vector<BaseSignal*> get_connection() const = 0;

    const std::type_info& typeInfo() const override { return typeid(TaskInput_OnBaseSignal); }

protected:
    template<typename Signal_t>
    void register_connect_callback(std::function<void(BaseSignal*)> && callback) {
        m_connect_callbacks.emplace(typeid(Signal_t), callback);
    }
    template<typename Signal_t>
    void register_disconnect_callback(std::function<void(BaseSignal*)> && callback) {
        m_disconnect_callbacks.emplace(typeid(Signal_t), callback);
    }

private:

    std::unordered_map<std::type_index, std::function<void(BaseSignal*)>> m_connect_callbacks;
    std::unordered_map<std::type_index, std::function<void(BaseSignal*)>> m_disconnect_callbacks;
};

template<class T>
class TaskInput_OnSignal : public virtual TaskInput_OnBaseSignal {
public:

    TaskInput_OnSignal(const char * name) {
        m_signal_name = name;
    
        register_connect_callback<T>([this](BaseSignal* signal) {
            Signal<T>* sig = dynamic_cast<Signal<T>*>(signal);

            m_links.insert(sig);
            sig->getOwner()->allocator()->add_delete_callback(this,[this]{
                std::cout << "TODO : ADD CALLBACK ON DELETE " << std::endl;
            });
            
            if(getTask()->isValid()) {
                sig->add_input_on_event(getTask(),std::bind(&TaskInput_OnSignal::on_signal_event,this,std::placeholders::_1));
            }
        });
    
        register_disconnect_callback<T>([this](BaseSignal* signal) {
            Signal<T>* sig = dynamic_cast<Signal<T>*>(signal);

            m_links.erase(sig);
            sig->getOwner()->allocator()->del_delete_callback(this);
            sig->del_input_on_event(getTask());
        });
    }

    virtual void on_signal(T * ) = 0;

    void install() {
        for(auto sig : m_links) {
            sig->add_input_on_event(getTask(),std::bind(&TaskInput_OnSignal::on_signal_event,this,std::placeholders::_1));
        }
    }

    void uninstall() {
        for(auto sig : m_links) {
            sig->del_input_on_event(getTask());
        }
    }

    inline void on_signal_event(T * ev) { on_signal(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }

    const char * getInputName() const { return m_signal_name.c_str(); }

    std::vector<BaseSignal*> get_connection() const override {
        std::vector<BaseSignal*> res(m_links.begin(), m_links.end());
        return res;
    }

    const std::type_info& typeInfo() const override { return typeid(TaskInput_OnSignal<T>); }

private:
    std::unordered_set<Signal<T>*> m_links;
    std::string m_signal_name;
};

class TaskInput_OnAnySignal : public virtual TaskInput_OnBaseSignal {
public:

    TaskInput_OnAnySignal(const char * name) {
        m_any_signal_name = name;

        register_connect_callback<TaskEvent>([this](BaseSignal* sig) {
            m_links.insert(sig);
            sig->getOwner()->allocator()->add_delete_callback(this,[this]{
                std::cout << "TODO : ADD CALLBACK ON DELETE " << std::endl;
            });

            if(getTask()->isValid())
                sig->add_input_on_any_event(getTask(),make_trampoline<&TaskInput_OnAnySignal::on_any_event>(),this);
        });

        register_disconnect_callback<TaskEvent>([this](BaseSignal* sig) {
            m_links.erase(sig);
            sig->getOwner()->allocator()->del_delete_callback(this);
            sig->del_input_on_event(getTask());
        });
    }

    virtual void on_any_signal() = 0;

    void install() {
        for(BaseSignal* sig : m_links) {
            sig->add_input_on_any_event(getTask(),make_trampoline<&TaskInput_OnAnySignal::on_any_event>(),this);
        }
    }

    void uninstall() {
        for(BaseSignal* sig : m_links) {
            sig->del_input_on_event(getTask());
        }
    }


    std::string toString() const { return "NO IMPLEMENTED"; }

    const char * getInputName() const { return m_any_signal_name.c_str(); }

    std::vector<BaseSignal*> get_connection() const override {
        std::vector<BaseSignal*> res(m_links.begin(), m_links.end());
        return res;
    }

    const std::type_info& typeInfo() const override { return typeid(TaskInput_OnAnySignal); }

private:
    std::unordered_set<BaseSignal*> m_links;
    std::string m_any_signal_name;

    void on_any_event(core::TaskEvent * ) { on_any_signal(); }
};

}

namespace assist {

typedef core::TaskInput_OnModification TaskInput_OnModification;
typedef core::TaskInput_OnTaskValidation TaskInput_OnTaskValidation;
typedef core::TaskInput_OnAnySignal TaskInput_OnAnySignal;

}
