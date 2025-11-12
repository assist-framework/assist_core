#pragma once

#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>
#include <variant>

#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/BaseLinks.h>

namespace assist::core {

//This task policy will execute as soon as all required connection are
class TaskRequirement_Connected : public virtual TaskRequirement_onEvent<TaskEvent_Connection>
                                , public virtual TaskRequirement_onEvent<TaskEvent_Disconnection> {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkOut*, BaseDataListInput*>;

    virtual ~TaskRequirement_Connected() {
        unintall_requirements_t(m_links_in);
        unintall_requirements_t(m_links_out);
        unintall_requirements_t(m_links_list);
    }

    void unintall_requirements() {
        unintall_requirements_t(m_links_in);
        unintall_requirements_t(m_links_out);
        unintall_requirements_t(m_links_list);
        updateValidity();
    }

    void delLink(BaseDataLinkIn* link) { delLink_t(link,m_links_in); }
    void delLink(BaseDataLinkOut* link) { delLink_t(link,m_links_out); }
    void delLink(BaseDataListInput* link) { delLink_t(link,m_links_list); }

    void addLink(BaseDataLinkIn* link) { addLink_t(link,m_links_in);  }
    void addLink(BaseDataLinkOut* link) { addLink_t(link,m_links_out);  }
    void addLink(BaseDataListInput* link) { addLink_t(link,m_links_list);  }

    void call_requirement(TaskEvent_Connection * ev) override {
        if (isRequired(ev->getSrc())) updateValidity();
        if (isRequired(ev->getDst())) updateValidity();
    }

    void call_requirement(TaskEvent_Disconnection * ev) override {
        if (isRequired(ev->getSrc())) updateValidity();
        if (isRequired(ev->getDst())) updateValidity();
    }

    bool canExecute() {
        for (auto it = m_links_in.cbegin();it!=m_links_in.cend();it++) {
            if ((*it)->getLinked()==NULL) return false;
        }
        for (auto it = m_links_out.cbegin();it!=m_links_out.cend();it++) {
            if ((*it)->getLinked()==NULL) return false;
        }
        for (auto it = m_links_list.cbegin();it!=m_links_list.cend();it++) {
            if (! (*it)->isConnected()) return false;
        }
        return true;
    }

    void addRequirementsConnected(const std::list<LinkVariant> & links) {
        for (const auto& v : links) {
            std::visit([this](auto* link) { addLink(link); }, v);
        }
    }

    std::string toString() const {
        std::string res = "[";
        for (auto* link : m_links_in) res += std::string(link->getName()) + " ";
        for (auto* link : m_links_out) res += std::string(link->getName()) + " ";
        for (auto* link : m_links_list) res += std::string(link->getName()) + " ";
        res += "]";
        return res;
    }

private:
    std::set<BaseDataLinkIn*> m_links_in;
    std::set<BaseDataLinkOut*> m_links_out;
    std::set<BaseDataListInput*> m_links_list;

    inline bool isRequired(BaseConnectable * c) {
        if (auto link = dynamic_cast<BaseDataLinkIn*>(c)) { return m_links_in.find(link) != m_links_in.cend(); }
        else if (auto link = dynamic_cast<BaseDataLinkOut*>(c)) { return m_links_out.find(link) != m_links_out.cend(); }
        else if (auto link = dynamic_cast<BaseDataListInput*>(c)) { return m_links_list.find(link) != m_links_list.cend(); }
        return false;
    }

    template<class T>
    inline void unintall_requirements_t(std::set<T*> & list) {
        for (auto it=list.cbegin();it!=list.cend();it++) {
            (*it)->signal_connection.del_requirement_on_event(this);
            (*it)->signal_disconnection.del_requirement_on_event(this);
            (*it)->allocator()->del_delete_callback(this);
        }
    }

    template<class T>
    inline void delLink_t(T* link, std::set<T*> & list) {
        link->signal_connection.del_requirement_on_event(this);
        link->signal_disconnection.del_requirement_on_event(this);
        link->allocator()->del_delete_callback(this);
        list.erase(link);
        updateValidity();
    }

    template<class T>
    inline void addLink_t(T* link, std::set<T*> & list) {
        auto it = list.find(link);
        if (it != list.cend()) return; // the link is already there

        list.insert(link);
        link->signal_connection.add_requirement_on_event(this);
        link->signal_disconnection.add_requirement_on_event(this);
        link->allocator()->add_delete_callback(this,[this,link](){ delLink(link); });
        if (! link->isConnected()) updateValidity();
    }

};

//This task policy will execute as soon as all required connection are
class TaskRequirement_DataValid : public virtual TaskRequirement_onEvent<TaskEvent_Connection>
                                , public virtual TaskRequirement_onEvent<TaskEvent_Disconnection>
                                , public virtual TaskRequirement_onEvent<TaskEvent_DataValidation>
                                , public virtual TaskRequirement_onEvent<TaskEvent_DataInvalidation> {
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

//        c->add_requirement_on_event(typeid(core::TaskEvent_DataValidation),this);
//        c->add_requirement_on_event(typeid(core::TaskEvent_DataInvalidation),this);

        c->allocator()->add_delete_callback(this,[this,c]() { delLink(c); });

        updateValidity();
    }

    void delLink(BaseConnectable * c) {
        c->allocator()->del_delete_callback(this);
        c->signal_connection.del_requirement_on_event(this);
        c->signal_disconnection.del_requirement_on_event(this);

//        c->del_requirement_on_event(typeid(core::TaskEvent_DataValidation),this);
//        c->del_requirement_on_event(typeid(core::TaskEvent_DataInvalidation),this);

        m_links.erase(c);

        updateValidity();
    }

    virtual ~TaskRequirement_DataValid() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            delLink(*it);
        }

    }

    void call_requirement(TaskEvent_Connection * ev) override {
        auto it = m_links.find(ev->getSrc());
        if (it == m_links.cend()) return; //connection to a link that is not listen

//        (*it)->add_requirement_on_event(typeid(TaskEvent_DataValidation),this);
//        (*it)->add_requirement_on_event(typeid(TaskEvent_DataInvalidation),this);

        updateValidity();
    }

    void call_requirement(TaskEvent_Disconnection * ev) {
        auto it = m_links.find(ev->getSrc());
        if (it == m_links.cend()) return; //connection to a link that is not listen

//        (*it)->del_requirement_on_event(typeid(TaskEvent_DataValidation),this);
//        (*it)->del_requirement_on_event(typeid(TaskEvent_DataInvalidation),this);

        updateValidity();
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    void call_requirement(TaskEvent_DataValidation * /*ev*/) override {
        updateValidity();
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    void call_requirement(TaskEvent_DataInvalidation * /*ev*/) override {
        updateValidity();
    }

    bool canExecute() {
//        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
//            if (! (*it)->isValid()) return false;
//        }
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
    // std::set<BaseDataSignal*> m_installed_signals;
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
