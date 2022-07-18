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

namespace ros2::flow {

class BaseObject;

class DDGNode {
public :

    virtual ~DDGNode() { disconnect(); }

    virtual void addOutput(DDGNode * out) {
        if (out == NULL) return;
        if (m_outputs.find(out) != m_outputs.cend()) return;
        if (!acceptOutput(out)) return;
        if (!out->acceptInput(this)) return;

        m_outputs.insert(out);
        out->addInput(this);

        notify_addOutput(out);
    }

    virtual void delOutput(DDGNode * out)  {
        if (m_outputs.find(out) == m_outputs.cend()) return;
        m_outputs.erase(out);
        out->delInput(this);
        notify_delOutput(out);
    }

    virtual void addInput(DDGNode * in) {
        if (in == NULL) return;
        if (m_inputs.find(in) != m_inputs.cend()) return;
        if (!acceptInput(in)) return;
        if (!in->acceptOutput(this)) return;

        m_inputs.insert(in);
        in->addOutput(this);

        notify_addInput(in);
    }

    virtual void delInput(DDGNode * in) {
        if (m_inputs.find(in) == m_inputs.cend()) return;
        m_inputs.erase(in);
        in->delOutput(this);
        notify_delInput(in);
    }

    virtual void notifyEndEdit() {
        for(auto it=m_outputs.begin(); it!=m_outputs.end(); ++it)
            (*it)->notifyEndEdit();
    }


    void disconnect() {
        std::set<DDGNode*> toDeleteOut = m_outputs;
        std::set<DDGNode*> toDeleteIn = m_inputs;
        m_outputs.clear();
        m_inputs.clear();

        for (auto it=toDeleteOut.begin();it!=toDeleteOut.end();it++) {
            (*it)->delInput(this);
            notify_delOutput(*it);
        }

        for (auto it=toDeleteIn.begin();it!=toDeleteIn.end();it++) {
            (*it)->delOutput(this);
            notify_delInput(*it);
        }
    }

    const std::set<DDGNode*> & getInputs() {
        return m_inputs;
    }

    const std::set<DDGNode*> & getOutputs() {
        return m_outputs;
    }

protected:
    virtual bool acceptInput(DDGNode * ) = 0;

    virtual bool acceptOutput(DDGNode * ) = 0;

    virtual void notify_addOutput(DDGNode * ) {}

    virtual void notify_addInput(DDGNode * ) {}

    virtual void notify_delOutput(DDGNode * ) {}

    virtual void notify_delInput(DDGNode * ) {}

    std::set<DDGNode*> m_inputs;
    std::set<DDGNode*> m_outputs;
};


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

class BaseData : public DDGNode {
public:
    class BaseInitData {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseObject * m_object;

        BaseInitData(const std::string & name, const std::string & help, BaseObject * o)
        : m_name(name),  m_help(help), m_object(o) {}
    };

    BaseData()
    : m_owner(NULL) {}

    BaseData(const BaseInitData & init)
    : BaseData(init.m_name, init.m_help, init.m_object) {}

    BaseData(const std::string & name, const std::string & help, BaseObject * o);

    virtual ~BaseData();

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

    void notify_connect(ros2::flow::BaseData * d);

    void notify_disconnect(ros2::flow::BaseData * d);

protected:
    BaseObject * m_owner;
    std::string m_name;
    std::string m_help;
    DataOption::DATA_OPTION m_option;
};

}
