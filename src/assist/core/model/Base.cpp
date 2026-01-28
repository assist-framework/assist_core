#include <assist/core/model/Base.h>
#include <assist/core/Context.h>
#include <assist/core/model/tasks/LocalTask.h>

namespace assist::core {


void TaskContainer::init_task(LocalTask *task, const char * sub_name, const char * desc) {
    task->init_task(sub_name,desc,this);
    register_task(task);
}

template<class T>
inline T* getObjectFromName(std::string name,const std::vector<T* > & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}


template<class T>
inline T* getObjectFromName(std::string name,const std::set<T* > & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}

template <typename VEC, typename T>
void doRegister(VEC& vec, T* d) {
    auto it = std::find(vec.begin(), vec.end(), d);
    if (it == vec.end()) {
        vec.push_back(d);
    }
}

template <typename VEC, typename T>
void doUnregister(VEC& vec, T* d) {
    auto it = std::find(vec.begin(), vec.end(), d);
    if (it != vec.end()) {
        vec.erase(it);
    }
}

BaseLink* BaseLinkContainer::getLink(const std::string & name) {
    // return getObjectFromName(name,m_links_input);
    return dynamic_cast<BaseLink*>(getObjectFromName(name,m_links));
}

BaseDataOut* BaseLinkContainer::getDataOut(const std::string & name) {
    return getObjectFromName(name,m_data_out);
}

// wrappers
void BaseLinkContainer::registerDataOut(BaseDataOut* d)         { doRegister(m_data_out, d); }
void BaseLinkContainer::unregisterDataOut(BaseDataOut* d)       { doUnregister(m_data_out, d); }

void BaseLinkContainer::registerLink(BaseLink* d)       { doRegister(m_links, d); }
void BaseLinkContainer::unregisterLink(BaseLink* d)       { doRegister(m_links, d); }

BaseSignalOut* BaseLocalTask::getOutputSignal(const std::string & name) {
    return getObjectFromName(name,m_signals_out);
}

void BaseLocalTask::registerSignalOut(BaseSignalOut* d)     { doRegister(m_signals_out, d); }

void BaseLocalTask::unregisterSignalOut(BaseSignalOut* d)   { doUnregister(m_signals_out, d); }


}
