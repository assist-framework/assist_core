#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <set>
#include <memory>
#include <sstream>
#include <ros2/flow/type/vector.h>
#include <functional>

namespace ros2::flow {

class BaseObject;

class DataOption {
public:

    typedef enum {
        IN = 1<<0,
        OUT = 1<<1,
        INOUT = IN|OUT,
        ADVANCED = 1<<2,
        NO_SAVE = 1<<3,
    } DATA_OPTION;

};

class BaseData {
public:
    class DataListener {
    public:

        virtual void notifyDelete() = 0;

        virtual void notifyEndEdit() = 0;

        virtual void notifyConnected(BaseData * ) {}

        virtual void notifyDisconnected(BaseData * ) {}

    };

    class BaseInitData {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseObject * m_object;

        BaseInitData(const std::string & name, const std::string & help, BaseObject * o)
        : m_name(name),  m_help(help), m_object(o) {}
    };

    BaseData()
    : BaseData("unnamed", "", NULL) {}

    BaseData(const BaseInitData & init)
    : BaseData(init.m_name, init.m_help, init.m_object) {}

    BaseData(const std::string & name, const std::string & help, BaseObject * o);

    virtual ~BaseData() {
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++) {
            (*it)->m_outputs.erase(this);
            notify_disconnect(*it);
        }

        for (auto it=m_outputs.cbegin();it!=m_outputs.cend();it++) {
            (*it)->doDelInput(this);
            (*it)->m_inputs.erase(this);
            notify_disconnect(*it);
        }

        //it will unregister the data (and delete widgets)
        setOwner(NULL);

        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyDelete();
        }
    }

    virtual void setValue( const char *) = 0;

    virtual void endEdit() = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getLinkPath() const = 0;

    virtual bool isLinked() const = 0;

    inline const std::string & getName() const { return m_name; }

    std::string getPath() const;

    virtual bool isModified() const { return true; }

    BaseObject * getOwner() const { return m_owner; }

    DataOption::DATA_OPTION getOption() {
        return m_option;
    }

    void setOption(int op) {
        m_option = (DataOption::DATA_OPTION) op;
    }

    void addOption(DataOption::DATA_OPTION op) {
        m_option = (DataOption::DATA_OPTION) ((int) m_option | (int) op);
    }

    bool hasOption(DataOption::DATA_OPTION op) {
        return m_option & op;
    }

    void setOwner(BaseObject * owner);

    void setName(std::string name) { m_name = name; }

    virtual std::string getValueTypeString() const = 0;


    virtual void notifyEndEdit() {
        for(auto it=m_outputs.begin(); it!=m_outputs.end(); ++it)
            (*it)->notifyEndEdit();

        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyEndEdit();
    }

    void addInput(BaseData * in) {
        if (in == NULL) return;
        if (m_inputs.find(in) != m_inputs.cend()) return;
        if (!doAddInput(in)) return;

        m_inputs.insert(in);
        in->m_outputs.insert(this);

        notify_connect(in);
//        in->notify_connect(this);

        notifyEndEdit();
    }

    void delInput(BaseData * in) {
        if (in == NULL) return;
        if (m_inputs.find(in) == m_inputs.cend()) return;
        if (! doDelInput(in)) return;

        m_inputs.erase(in);
        in->delOutput(this);

        notify_disconnect(in);
//        in->notify_disconnect(this);

        notifyEndEdit();
    }

    inline void addOutput(BaseData * out) {  out->addInput(this); }

    inline void delOutput(BaseData * out)  { out->delInput(this); }

    const std::set<BaseData*> & getInputs() const {
        return m_inputs;
    }

    const std::set<BaseData*> & getOutputs() const {
        return m_outputs;
    }

    void addListener(DataListener * l) {
        m_listeners.insert(l);
    }

    void delListener(DataListener * l) {
        m_listeners.erase(l);
    }

protected:
    BaseObject * m_owner;
    std::string m_name;
    std::string m_help;
    DataOption::DATA_OPTION m_option;
    std::set<BaseData*> m_inputs;
    std::set<BaseData*> m_outputs;
    std::set<DataListener*> m_listeners;
    bool m_edited;

protected:
    virtual bool doAddInput(BaseData * ) = 0;

    virtual bool doDelInput(BaseData * ) = 0;

    void notify_connect(ros2::flow::BaseData * d) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyConnected(d);
        }
    }

    void notify_disconnect(ros2::flow::BaseData * d) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyDisconnected(d);
        }
    }

};

}
