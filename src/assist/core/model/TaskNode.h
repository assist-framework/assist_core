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

#include <assist/core/model/Params.h>
#include <assist/core/model/Links.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

class TaskNode : public BaseNode {
private:
    std::set<BaseDataLinkIn*> m_links_input;
    std::set<BaseDataLinkOut*> m_links_output;
    std::set<BaseDataLinkInOut*> m_links_inoutput;

public:

    typedef enum {
        TASK_ONE_NOTIFY,
        TASK_ALL_NOTIFY
    } TASK_POLICY;

    class InternalStreamOut {
    public:
        InternalStreamOut(TaskNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue()) std::cout << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        TaskNode * m_object;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(TaskNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        TaskNode * m_object;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(TaskNode * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (endl.m_object->d_printLog.getValue()) std::cout << std::endl;
        }

        friend void operator<<(InternalStreamErr & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            std::cerr << std::endl;
        }

        const std::string getLog() const {
            return m_object->stream.str();
        }

        void writeEndline() const {
            m_object->stream << std::endl;
        }

        void clear() const {
            m_object->stream = std::stringstream();
        }

        unsigned size() const {
            return m_object->stream.str().length();
        }

    private:
        TaskNode * m_object;
    };

    Params<std::string> d_name;
    Params<bool> d_printLog;


    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    TaskNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, true, "printLog", "Print the log of the component on terminal"))
    , sout(this)
    , serr(this)
    , sendl(this)
    , m_last_notified_link(NULL)
    {}

    virtual ~TaskNode() {}

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

    std::string getName() const override {
        return d_name.getValue();
    }

	virtual void init() {} //Called after the scene is completely loaded (before the view)

    virtual void execute() = 0;

    InternalDataContainer & internalData() override { return m_internalData; }

    //When a link is modified this function is called
    void notify_link(BaseDataLink * l = NULL) {
        if(!linksSatisfied()) return;

        m_last_notified_link = l;
        helper::AdvancedTimer::stepBegin(this->getName());
        execute();
        helper::AdvancedTimer::stepEnd(this->getName());
    }

    bool linksSatisfied() const
    {
        bool noOne = true;
        bool atLeastOne_bool = false;
        for (auto it = m_links_input.cbegin(); it != m_links_input.cend(); it++)
        {
            if((*it)->hasOption(LinkOption::AT_LEAST_ONE))
            {
                noOne &=  !(*it)->isConnected();
                atLeastOne_bool = true;
            }
            else if (!(*it)->isSatisfied()) return false;
        }

        for (auto it = m_links_inoutput.cbegin(); it != m_links_inoutput.cend(); it++)
        {
            if((*it)->hasOption(LinkOption::AT_LEAST_ONE))
            {
                noOne &=  !(*it)->isConnected();
                atLeastOne_bool = true;
            }
            else if (!(*it)->isSatisfied()) return false;
        }
        if(atLeastOne_bool&&noOne) return false;



        noOne = true;
        atLeastOne_bool = false;
        for (auto it = m_links_output.cbegin(); it != m_links_output.cend(); it++)
        {
            if((*it)->hasOption(LinkOption::AT_LEAST_ONE))
            {
                noOne &=  !(*it)->isConnected();
                atLeastOne_bool = true;
            }
            else if (!(*it)->isSatisfied()) return false;
        }
        if(atLeastOne_bool&&noOne) return false;




        return true;
    }

    inline typename BaseDataLink::InitLink initLink(BaseDataLink * /*l*/, const char * name, const char * help) {
        return typename BaseDataLink::InitLink(name,help,this);
    }

    const std::set<BaseDataLinkIn*> & getInputLinks() const { return m_links_input; }

    const std::set<BaseDataLinkOut*> & getOutputLinks() const { return m_links_output; }

    const std::set<BaseDataLinkInOut*> & getInOutputLinks() const { return m_links_inoutput; }

    void registerInputLink(BaseDataLinkIn * l) { m_links_input.insert(l); }

    void unregisterInputLink(BaseDataLinkIn * l) { m_links_input.erase(l); }

    void registerOutputLink(BaseDataLinkOut * l) { m_links_output.insert(l); }

    void unregisterOutputLink(BaseDataLinkOut * l) { m_links_output.erase(l); }

    void registerInOutputLink(BaseDataLinkInOut * l) { m_links_inoutput.insert(l); }

    void unregisterInOutputLink(BaseDataLinkInOut * l) { m_links_inoutput.erase(l); }

    void installTask(std::string str, TASK_POLICY p, std::list<BaseDataLink*> listening, std::list<BaseDataLink*> required, std::function<void()> f) {}



protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    BaseDataLink * m_last_notified_link;
};

}
