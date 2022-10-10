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

#include <ros2/flow/model/Params.h>


namespace ros2::flow {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode {
    friend class BaseData;
    template<class U> friend class New;

private:
    std::set<BaseParameter *> m_setParams;//must be declared first because it is used in the constructor of data
    std::set<BaseDataLink*> m_links;

    std::string m_className;
    std::string m_templateName;

public:

    virtual ~BaseNode() {}

    virtual std::string getName() const = 0;

    inline void setAttribute(const char * name, const char * value) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            BaseParameter * data = *it;

            if (data->getName() == std::string(name)) {
                data->setValueString(value);
                return;
            }
        }

        std::cerr << "Error the data " << name << " does not exist in " << getClassName() << std::endl;
    }

    inline BaseParameter * findParams(const std::string & name) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            BaseParameter * data = *it;

            if (data->getName() == name) return data;
        }

        return NULL;
    }

    inline const std::set<BaseParameter *> & getParams() const {
        return m_setParams;
    }

    inline std::string getClassName() const {
        return m_className;
    }

    inline std::string getTemplateName() const {
        return m_templateName;
    }

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * p, const T v, const char * name, const char * help) {
        return typename Params<T>::InitParams(p,v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * p, const char * name, const char * help) {
        return typename Params<T>::InitParams(p,name,help,this);
    }

    inline void registerParam(BaseParameter * p) { m_setParams.insert(p); }

    inline void unregisterParam(BaseParameter * p) { m_setParams.erase(p); }

    virtual InternalDataContainer & internalData() = 0;

    virtual void notify_link(BaseDataLink * l) = 0;

    inline typename BaseDataLink::InitLink initLink(BaseDataLink * l, const char * name, const char * help) {
        return typename BaseDataLink::InitLink(l,name,help,this);
    }

    const std::set<BaseDataLink*> & getLinks() const { return m_links; }

    void registerLink(BaseDataLink * l) { m_links.insert(l); }

    void unregisterLink(BaseDataLink * l) { m_links.erase(l); }


};

}
