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



BaseDataLinkIn* BaseLinkContainer::getInputLink(const std::string & name) {
    return getObjectFromName(name,m_links_input);
}

BaseDataLinkOut* BaseLinkContainer::getOutputLink(const std::string & name) {
    return getObjectFromName(name,m_links_output);
}

BaseDataLinkInOut* BaseLinkContainer::getInOutputLink(const std::string & name) {
    return getObjectFromName(name,m_links_inoutput);
}

BaseDataListInput* BaseLinkContainer::getDataListInput(const std::string & name) {
    return getObjectFromName(name,m_links_listinput);
}

BaseDataOut* BaseLinkContainer::getDataOut(const std::string & name) {
    return getObjectFromName(name,m_data_out);
}

// wrappers
void BaseLinkContainer::registerDataOut(BaseDataOut* d)         { doRegister(m_data_out, d); }
void BaseLinkContainer::unregisterDataOut(BaseDataOut* d)       { doUnregister(m_data_out, d); }

void BaseLinkContainer::registerLinkIn(BaseDataLinkIn* d)       { doRegister(m_links_input, d); }
void BaseLinkContainer::unregisterLinkIn(BaseDataLinkIn* d)     { doUnregister(m_links_input, d); }

void BaseLinkContainer::registerLinkOut(BaseDataLinkOut* d)     { doRegister(m_links_output, d); }
void BaseLinkContainer::unregisterLinkOut(BaseDataLinkOut* d)   { doUnregister(m_links_output, d); }

void BaseLinkContainer::registerLinkInOut(BaseDataLinkInOut* d) { doRegister(m_links_inoutput, d); }
void BaseLinkContainer::unregisterLinkInOut(BaseDataLinkInOut* d) { doUnregister(m_links_inoutput, d); }

void BaseLinkContainer::registerListInput(BaseDataListInput* d) { doRegister(m_links_listinput, d); }
void BaseLinkContainer::unregisterListInput(BaseDataListInput* d) { doUnregister(m_links_listinput, d); }

BaseSignalOut* BaseLocalTask::getOutputSignal(const std::string & name) {
    return getObjectFromName(name,m_signals_out);
}

void BaseLocalTask::registerSignalOut(BaseSignalOut* d)     { doRegister(m_signals_out, d); }

void BaseLocalTask::unregisterSignalOut(BaseSignalOut* d)   { doUnregister(m_signals_out, d); }


}
