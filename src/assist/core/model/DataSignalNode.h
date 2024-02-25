#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/BaseNode.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataSignalNode : public virtual BaseTDataContainer<T>, public virtual BaseDataSignalNode, public virtual TaskContainer {
public:
    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

	Params<std::string> d_name;
    SignalIn signal_input;

    DataSignalNode()
    : BaseTDataContainer<T>()
    , BaseDataSignalNode()
    , TaskContainer()
    , d_name(initParams(&d_name, "name", "Name of the component"))
    , signal_input(initLink(&signal_input,"signal","Signal event on connection"))
    , m_internalData(this)
    , m_loaded(NULL)
    {
        signal_ref = SignalIn::SPtr(&signal_input,ReleaseLinkDestroy);
        DataEvent_Create(this) << this->m_value;

        installTask("signal",std::bind(&DataSignalNode::event,this,std::placeholders::_1))
        .addInputs(core::TaskInput_OnAnyEvent::create({&signal_input}));
    }

    void event(core::TaskEvent * ev) {
        ev<<this->m_value;
    }

    inline typename BaseLink::InitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    inline size_t getId() const {
        return BaseNode::getId();
    }

    SignalIn::WPtr getSignal() override {
        return signal_ref;
    }

    virtual ~DataSignalNode() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        //Note that normall calling at BaseTDataContainer<T> is sufficient but for safety we call is here
        notify_delete_to_listeners();
    }

    const std::string & getName() const override { return d_name.getValue(); }

    void setName(const std::string & name) override { d_name.setValue(name); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    void load_object(core::helper::TreeElement::SPtr e) override {
        for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") {
                size_t id;
                std::stringstream ss(it->second);
                ss>>id;
                setId(id);
            } else setAttribute(it->first,it->second);
        }
    }

    void save_object(core::helper::TreeElement::SPtr node) override {
        helper::TreeElement::SPtr component = helper::TreeElement::create("DataNode");
        component->setAttribute("classname", getClassName().c_str());

        if (! getTemplateName().empty())
            component->setAttribute("template", getTemplateName().c_str());

        if (! getNamespaceName().empty())
            component->setAttribute("namespace", getNamespaceName().c_str());

        component->setAttribute("id",getId());

        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
            (*itd)->save(component);
        }

        node->insertEndChild(component);
    }

    bool load_connection(core::helper::TreeElement::SPtr connection) override {
        return signal_input.load_connection(connection);
    }

    void save_connection(core::helper::TreeElement::SPtr root) override {
        signal_input.save_connection(root);
    }

    virtual void init() override {
        DataEvent_Init(this) << this->m_value;
    }

    void notify_connection(BaseConnectable * l) override {
        signal_connection.notify_event(l);
    }

    void notify_disconnection(BaseConnectable * l) override {
        signal_disconnection.notify_event(l);
    }

    const std::set<std::shared_ptr<BaseDataLinkIn>> & getInputLinks() const {
        static std::set<std::shared_ptr<BaseDataLinkIn> > m_links_input;
        return m_links_input;
    }

    const std::set<std::shared_ptr<BaseDataLinkOut>> & getOutputLinks() const {
        static std::set<std::shared_ptr<BaseDataLinkOut> > m_links_output;
        return m_links_output;
    }

    const std::set<std::shared_ptr<BaseDataLinkInOut>> & getInOutputLinks() const {
        static std::set<std::shared_ptr<BaseDataLinkInOut> > m_links_inoutput;
        return m_links_inoutput;
    }

    const std::set<std::shared_ptr<SignalIn>> & getInputSignals() const {
        static std::set<std::shared_ptr<SignalIn> > m_links_signal_in;
        return m_links_signal_in;
    }

    const std::set<std::shared_ptr<BaseDataListInput>> & getDataListInput() const {
        static std::set<std::shared_ptr<BaseDataListInput> > m_links_listinput;
        return m_links_listinput;
    }

    virtual BaseDataLinkIn::WPtr getInputLink(const std::string & /*name*/) {
        return BaseDataLinkIn::WPtr();
    }

    virtual BaseDataLinkOut::WPtr getOutputLink(const std::string & /*name*/) {
        return BaseDataLinkOut::WPtr();
    }

    virtual BaseDataLinkInOut::WPtr getInOutputLink(const std::string & /*name*/) {
        return BaseDataLinkInOut::WPtr();
    }

    virtual SignalIn::WPtr getInputSignal(const std::string & /*name*/) {
        return signal_ref;
    }

    virtual BaseDataListInput::WPtr getDataListInput(const std::string & /*name*/) {
        return BaseDataListInput::WPtr();
    }

    void registerInputLink(BaseDataLinkIn * l) override {
//        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
//            if ((*it).get() == l) return;
//        }

//        if (l->getOwner()!=NULL)
//            l->getOwner()->unregisterInputLink(l);

//        m_links_input.insert(std::shared_ptr<BaseDataLinkIn>(l,ReleaseLinkDestroy));
        setLinkOwner(l);
    }

    void registerOutputLink(BaseDataLinkOut * l) override {
//        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
//            if ((*it).get() == l) return;
//        }

//        if (l->getOwner()!=NULL)
//            l->getOwner()->unregisterOutputLink(l);

//        m_links_output.insert(std::shared_ptr<BaseDataLinkOut>(l,ReleaseLinkDestroy));
        setLinkOwner(l);
    }

    void registerInOutputLink(BaseDataLinkInOut * l) override {
//        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
//            if ((*it).get() == l) return;
//        }

//        if (l->getOwner()!=NULL)
//            l->getOwner()->unregisterInOutputLink(l);

//        m_links_inoutput.insert(std::shared_ptr<BaseDataLinkInOut>(l,ReleaseLinkDestroy));
        setLinkOwner(l);
    }

    void registerInputSignal(SignalIn * l) override {
//        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
//            if ((*it).get() == l) return;
//        }

//        if (l->getOwner()!=NULL)
//            l->getOwner()->unregisterInputSignal(l);

//        m_links_signal_in.insert(std::shared_ptr<SignalIn>(l,ReleaseLinkDestroy));
        setLinkOwner(l);
    }

    void registerListInput(BaseDataListInput * l) override {
//        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
//            if ((*it).get() == l) return;
//        }

//        if (l->getOwner()!=NULL)
//            l->getOwner()->unregisterListInput(l);

//        m_links_listinput.insert(std::shared_ptr<BaseDataListInput>(l,ReleaseLinkDestroy));
        setLinkOwner(l);
    }

    void unregisterInputLink(BaseDataLinkIn * /*l*/) override {
//        clearLinkFromTasks(l);

//        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
//            if ((*it).get() == l) {
//                m_links_input.erase(it);
//                return;
//            }
//        }

    }

    void unregisterOutputLink(BaseDataLinkOut * /*l*/) override {
//        clearLinkFromTasks(l);

//        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
//            if ((*it).get() == l) {
//                m_links_output.erase(it);
//                return;
//            }
//        }
    }

    void unregisterInOutputLink(BaseDataLinkInOut * /*l*/) override {
//        clearLinkFromTasks(l);

//        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
//            if ((*it).get() == l) {
//                m_links_inoutput.erase(it);
//                return;
//            }
//        }
    }

    void unregisterInputSignal(SignalIn * /*l*/) override {
//        clearLinkFromTasks(l);

//        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
//            if ((*it).get() == l) {
//                m_links_signal_in.erase(it);
//                return;
//            }
//        }
    }

    void unregisterListInput(BaseDataListInput * /*l*/) override {
//        clearLinkFromTasks(l);

//        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
//            if ((*it).get() == l) {
//                m_links_listinput.erase(it);
//                return;
//            }
//        }
    }

    inline void clearLinkFromTasks(BaseLink * l) {
//        for (unsigned i=0;i<m_tasks.size();i++) {
//            m_tasks[i]->clearLinkFromTasks(l);
//        }
    }

    LocalTask::TaskConstructor installTask(const std::string & sub_name, std::function<void(TaskEvent *)> f) {
        LocalTask::SPtr t = LocalTask::SPtr(new LocalTask(this, sub_name, f)); //it is put in a shared point no delete
        t->setExecId(m_tasks.size());
        m_tasks.push_back(t);
        return LocalTask::TaskConstructor(t);
    }

    void uninstallTask(LocalTask::SPtr t) {
        for (int i=m_tasks.size()-1;i>=0;i--) {
            if (m_tasks[i] == t) {
                m_tasks.erase(m_tasks.cbegin()+i);

                //rebuild exec id
                //removing tasks perserve sorting.
                //Therefore it's not necessary to resort tasks in links
                for (unsigned j=0;j<m_tasks.size();j++) {
                    m_tasks[i]->setExecId(j);
                }

                //uninstall task from links
                t->invalidate();
            }
        }
    }

private:
    InternalDataContainer m_internalData;
    helper::TreeElement::SPtr m_loaded;
    std::vector<LocalTask::SPtr> m_tasks;
    SignalIn::SPtr signal_ref;
    template<class LINK>
    inline typename std::weak_ptr<LINK> getObjectFromName(std::string name,const std::set<std::shared_ptr<LINK> > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<LINK>();
    }

};


}
