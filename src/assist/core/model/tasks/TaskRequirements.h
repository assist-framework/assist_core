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

//This task policy will execute as soon as all required connection are
class TaskRequirement_Connected : public virtual TaskRequirement_onEvent<TaskEvent_Connection>
                                , public virtual TaskRequirement_onEvent<TaskEvent_Disconnection> {
public:

    typedef std::shared_ptr<TaskRequirement_Connected> SPtr;

    virtual ~TaskRequirement_Connected() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->signal_connection.del_requirement_on_event(this);
            (*it)->signal_disconnection.del_requirement_on_event(this);
            (*it)->allocator()->del_delete_callback(this);
        }

    }

    void unintall_requirements() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->signal_connection.del_requirement_on_event(this);
            (*it)->signal_disconnection.del_requirement_on_event(this);
            (*it)->allocator()->del_delete_callback(this);
        }
        updateValidity();
    }

    void delLink(BaseLink* link) {
        link->signal_connection.del_requirement_on_event(this);
        link->signal_disconnection.del_requirement_on_event(this);
        link->allocator()->del_delete_callback(this);
        m_links.erase(link);
        updateValidity();
    }

    void addLink(BaseLink* link) {
        // BaseConnectable * link = dynamic_cast<BaseConnectable*>(l);

        auto it = m_links.find(link);
        if (it != m_links.cend()) return; // the link is already there

        m_links.insert(link);
        if (! link->isConnected()) {//check is the link is already connected
            m_to_connect.insert(link);
        }

        link->signal_connection.add_requirement_on_event(this);
        link->signal_disconnection.add_requirement_on_event(this);

        link->allocator()->add_delete_callback(this,[this,link](){
            m_links.erase(link);
            m_to_connect.erase(link);
            updateValidity();
        });

        updateValidity();
    }

    void call_requirement(TaskEvent_Connection * ev) override {
        BaseLink * link = dynamic_cast<BaseLink*>(ev->getSrc());
        if (!link) return;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return;

        if (! (*it)->isConnected()) return;

        m_to_connect.erase(*it);

        updateValidity();
    }

    void call_requirement(TaskEvent_Disconnection * ev) override {
        BaseLink * link = dynamic_cast<BaseLink*>(ev->getSrc());
        if (!link) return;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return;

        m_to_connect.insert(*it);

        updateValidity();
    }

    bool canExecute() {
        return m_to_connect.empty();
    }

    void addRequirementsConnected(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            addLink(*it);
        }
    }

    std::string toString() const {
        std::string res;
        for (auto it = m_to_connect.cbegin();it!=m_to_connect.cend();it++) {
            if (it!=m_to_connect.cbegin())  res+=", ";
            res+=(*it)->getName();
        }
        return res;
    }

private:
    std::set<BaseLink*> m_links;
    std::set<BaseLink*> m_to_connect;
};

//This task policy will execute as soon as all required connection are
class TaskRequirement_DataValid : public virtual TaskRequirement_onEvent<TaskEvent_Connection>
                                , public virtual TaskRequirement_onEvent<TaskEvent_Disconnection> {
public:

    typedef std::shared_ptr<TaskRequirement_DataValid> SPtr;

    void addRequirementsDataValid(const std::list<BaseConnectable*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            addLink(*it);
        }
    }

    void addLink(BaseConnectable * c) {
        m_links.insert(c);

        c->signal_connection.add_requirement_on_event(this);
        c->signal_disconnection.add_requirement_on_event(this);

        c->allocator()->add_delete_callback(this,[this,c]() {
            if (BaseDataSignal* data = dynamic_cast<BaseDataSignal*>(c)) {
                m_installed_signals.erase(data);
            }
            m_links.erase(c);
            updateValidity();
        });

        updateValidity();
    }

    void delLink(BaseConnectable * c) {
        c->allocator()->del_delete_callback(this);
        c->signal_connection.del_requirement_on_event(this);
        c->signal_disconnection.del_requirement_on_event(this);
        if (BaseDataSignal* data = dynamic_cast<BaseDataSignal*>(c)) {
            m_installed_signals.erase(data);
        }
    }

    virtual ~TaskRequirement_DataValid() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            delLink(*it);
        }

    }

    void call_requirement(TaskEvent_Connection * /*ev*/) override {
#ifdef NOINPUT
        auto it = m_links.find(ev->getSrc());
        if (it == m_links.cend()) return; //connection to a link that is not listen

        if (BaseDataSignal* data = dynamic_cast<BaseDataSignal*>(ev->getDst())) {
            data->signal_validation.listen_start(this,
                                                 std::bind(&TaskRequirement_DataValid::data_validation,this,std::placeholders::_1));

            data->signal_invalidation.listen_start(this,
                                                   std::bind(&TaskRequirement_DataValid::data_invalidation,this,std::placeholders::_1));

            m_installed_signals.insert(data);

            data->allocator()->add_delete_callback(this,[this,data](){
                m_links.erase(data);
                data->signal_connection.listen_stop(this);
                data->signal_disconnection.listen_stop(this);

                auto isig=m_installed_signals.find(data);
                if (isig != m_installed_signals.cend()) {
                    m_installed_signals.erase(isig);
                    (*isig)->signal_validation.listen_stop(this);
                    (*isig)->signal_invalidation.listen_stop(this);
                }
            });
        } else {
            getTask()->invalidate();
        }
#endif
    }

    void call_requirement(TaskEvent_Disconnection * /*ev*/) {
#ifdef NOINPUT
        auto it = m_links.find(ev->getSrc());
        if (it == m_links.cend()) return false; //connection to a link that is not listen

        if (BaseDataSignal* data = dynamic_cast<BaseDataSignal*>(ev->getDst())) {
            data->signal_validation.listen_stop(this);
            data->signal_invalidation.listen_stop(this);
            getTask()->invalidate();

            data->allocator()->del_delete_callback(this);

            m_installed_signals.erase(data);            

        } else {
            getTask()->invalidate();
        }
#endif
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    bool data_validation(TaskEvent_DataValidation * ) {
        return true;
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    bool data_invalidation(TaskEvent_DataInvalidation * ) {
        return true;
    }

    bool canExecute() {
#ifdef NOINPUT
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            auto & input = (*it)->getInputs();
            auto & output = (*it)->getOutputs();

            if (input.empty() && output.empty()) return false;//no connected
            for (auto it_in=input.cbegin();it_in!=input.cend();it_in++) {
                if (BaseDataSignal * data = dynamic_cast<BaseDataSignal *>(*it_in)) {
                    if (!data->isValid()) return false;
                }
            }
            for (auto it_out=output.cbegin();it_out!=output.cend();it_out++) {
                if (BaseDataSignal * data = dynamic_cast<BaseDataSignal *>(*it_out)) {
                    if (!data->isValid()) return false;
                }
            }
        }
#endif
        return true;
    }


    std::string toString() const {
        std::string res;
        for (auto it = m_links.cbegin();it!=m_links.cend();it++) {
            if (it!=m_links.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

private:
    std::set<BaseConnectable*> m_links;
    std::set<BaseDataSignal*> m_installed_signals;
};


template <typename... Ts>
class TaskRequirement : public virtual BaseLocalTask, public virtual BaseTaskRequirement, public virtual Ts... { // héritage multiple sur le pack Ts
public:

    void unintall_requirements_on_links() override {
        (Ts::unintall_requirements(), ...);
    }

    bool is_requirement_met() override {
        // Fold expression with &&: stops at first false
        return (Ts::canExecute() && ...);
    }

    BaseTaskRequirement * asRequirement() override { return this; }

    unsigned size() const override { return sizeof...(Ts); }

    const void * ptr(unsigned i) const override {
        const void * result = nullptr;
        std::size_t index = 0;
        // Fold over pack using comma operator, with if inside
        ((index == i ? (result = static_cast<const Ts*>(this), void()) : void(), ++index), ...);
        return result;
    }

    const std::type_info& type(unsigned i) const override {
        const std::type_info* result = &typeid(void);
        std::size_t index = 0;
        // Fold over pack using comma operator, with if inside
        ((index == i ? (result = &typeid(Ts), void()) : void(), ++index), ...);
        return *result;
    }

    std::string toString(unsigned i) const override {
        std::string result = "???";  // default
        std::size_t index = 0;
        // Fold over pack using comma operator, with if inside
        ((index == i ? (result = static_cast<const Ts*>(this)->toString(), void()) : void(), ++index), ...);
        return result;
    }

};

}
