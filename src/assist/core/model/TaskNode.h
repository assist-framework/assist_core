#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>
#include <unordered_set>

#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskEvent.h>

namespace assist::core {

class TaskNode : public BaseNode, public virtual BaseLinkContainer {
private:
    std::set<BaseDataLinkIn::SPtr > m_links_input;
    std::set<BaseDataLinkOut::SPtr > m_links_output;
    std::set<BaseDataLinkInOut::SPtr > m_links_inoutput;
    std::set<BaseDataLinkContainer::SPtr > m_data_output;
    std::set<BaseDataListInput::SPtr > m_links_listinput;
    std::set<Signal::SPtr>  m_links_signal;

public:

    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    class LocalTask {
        friend class TaskNode;
    public:
    //    typedef std::shared_ptr<LocalTask> SPtr;
        class SPtr : public std::shared_ptr<LocalTask> {
        public:

            class TaskInputs {
            public:
				explicit TaskInputs(const std::list<BaseLink*>& inputs) : m_inputs(inputs) {}

				std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));};

                virtual bool canExecute(TaskEvent::UPtr& /*ev*/,const BaseLink * /*l*/ )	{ return true; }

				void removeInput(BaseLink * l) { m_inputs.remove(l); }

				void addInput(BaseLink * l)
				{
					std::list<BaseLink*>::iterator it;
					if((std::find(m_inputs.begin(), m_inputs.end(),l)) != m_inputs.end())
						m_inputs.push_back(l);
				}

				const std::list<BaseLink*>& getInputs() { return m_inputs; }

			protected:
				std::list<BaseLink*> m_inputs;
            };

            class TaskRequirements {
            public:
				std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));};

				virtual bool canExecute(LocalTask * ) { return true; }

				virtual void removeLink(BaseLink * l) { m_concernedLinks.remove(l); }

				virtual void addLink(BaseLink * l)
				{
					std::list<BaseLink*>::iterator it;
					if((std::find(m_concernedLinks.begin(), m_concernedLinks.end(),l)) != m_concernedLinks.end())
						m_concernedLinks.push_back(l);
				}

				const std::list<BaseLink*>& getConcernedLinks() { return m_concernedLinks; }
			protected:

				std::list<BaseLink*> m_concernedLinks;

			};

            SPtr() : std::shared_ptr<LocalTask>() {}

            explicit SPtr(LocalTask * t) : std::shared_ptr<LocalTask>(t) {}

            const std::string & getName() const
            {
                return get()->m_sub_task_name;
            }

            template<class P,class... ARGS>
            SPtr & addRequirements(ARGS... args){
                return addRequirements(std::shared_ptr<TaskRequirements>(new P(args...)));
            }

            template<class P>
            SPtr & addRequirements(){
                return addRequirements(std::shared_ptr<TaskRequirements>(new P()));
            }

			template<class P>
            SPtr & addRequirements(const std::list<BaseLink*> & list){
				return addRequirements(std::shared_ptr<TaskRequirements>(new P(list)));
			}

            SPtr & addRequirements(std::shared_ptr<TaskRequirements> sptr){
                get()->m_requirementsMet = false;
                get()->m_requirements.push_back(sptr);
				for(auto link : sptr->getConcernedLinks())
				{
					get()->m_owner->registerRequirementsLink(link,*this);
				}

				return *this;
			}


			template<class P>
            SPtr & addInputs(){
				return addInputs(std::shared_ptr<TaskInputs>(new P()));
			}

			template<class P>
            SPtr & addInputs(const std::list<BaseLink*> & list){
                return addInputs(std::shared_ptr<TaskInputs>(new P(list)));
            }

            SPtr & addInputs(std::shared_ptr<TaskInputs> sptr){
                get()->m_inputs.push_back(sptr);
				for(auto link : sptr->getInputs())
				{
					get()->m_owner->registerTaskLink(link,*this);
				}

                return *this;
            }



            inline void execute() { get()->execute(); }
        };

        LocalTask(TaskNode * tn, std::string name, std::function<void()> c)
        : m_owner(tn)
        , m_sub_task_name(std::move(name))
        , m_callback(std::move(c))
		, m_numberOfExecution(0)
		, m_requirementsMet(true)
		{}

        void notify_link(TaskEvent::UPtr& e,const BaseLink * l)
		{
            for (const auto& in : m_inputs)
			{
                if (in->canExecute(e,l))
				{
					execute();
					return; // the policy is ok !
                }
            }
        }

		bool inline testRequirements(TaskEvent::UPtr& e,const BaseLink * /*l*/)
		{
            if((m_requirementsMet && testEventType<TaskEvent_Disconnection,TaskEvent_TaskInvalidation,TaskEvent_DataInvalidation>(e)) || !m_requirementsMet)
			{
                m_requirementsMet = true;
				for (const auto & requirement : m_requirements)
				{
					m_requirementsMet &= requirement->canExecute(this);
				}
            }
			return m_requirementsMet;
		}

        TaskNode * getNode() { return m_owner;}

		std::vector<std::shared_ptr<SPtr::TaskRequirements> > & getRequirements()
		{
			return m_requirements;
		}

		std::vector<std::shared_ptr<SPtr::TaskInputs> >		  & getInputs()
		{
            return m_inputs;
		}

		unsigned long getNumberOfExecution() const
		{
			return m_numberOfExecution;
		}

	private:
        TaskNode * m_owner;
        std::string m_sub_task_name;
        std::function<void()> m_callback;
        std::vector<std::shared_ptr<SPtr::TaskRequirements> > m_requirements;
        std::vector<std::shared_ptr<SPtr::TaskInputs> >       m_inputs;
		unsigned long m_numberOfExecution;

		bool m_requirementsMet;

		void forceExecute() {
			std::string task_name = m_owner->getName();
			if (! m_sub_task_name.empty()) task_name += "::" + m_sub_task_name;

			helper::AdvancedTimer::stepBegin(task_name);
			m_callback();
			helper::AdvancedTimer::stepEnd(task_name);
			++m_numberOfExecution;
		}

        void execute() {
            if (!m_requirementsMet) return;

			forceExecute();
		}

		void notify_link_force(TaskEvent::UPtr& e,const BaseLink * l)
		{
			for (unsigned i=0;i<m_inputs.size();i++) {
				if (m_inputs[i]->canExecute(e,l)) {
					forceExecute();
					return; // the policy is ok !
				}
			}
		}
    };

    class InternalStreamOut {
    public:
        InternalStreamOut(TaskNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue())
                std::cout << "\033[32m[INFO] "<<m_object->getName()<<" : \033[0m" <<str;
            m_object->stream << "[INFO] : " << str;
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
            std::cerr << "\033[31m[ERROR] "<<m_object->getName()<<" : \033[0m" <<str;
            m_object->stream << "[ERROR] : " << str;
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
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , sout(this)
    , serr(this)
    , sendl(this)
    , m_internalData(this)
    {}

    virtual ~TaskNode() {}

    void setName(const std::string & name) override { d_name.setValue(name); }

    const std::string & getName() const override { return d_name.getValue(); }

	virtual void init() {} //Called after the scene is completely loaded (before the view)

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    //When a link is modified this function is called
    void notify_link(TaskEvent::UPtr& e,const BaseLink * l = NULL) override
	{
		auto it_task = m_execute_map.find(l);
		auto it_requirements = m_requirements_map.find(l);


		if(it_requirements != m_requirements_map.cend())
		{
			for (auto it = it_requirements->second.cbegin(); it != it_requirements->second.cend(); it++)
			{
				auto t = (*it);

				const bool oldRequirements = t->m_requirementsMet;
				const bool newRequirements = t->testRequirements(e, l);

				if (oldRequirements && !newRequirements)
				{
					TaskEvent_TaskInvalidation::UPtr tempEvent = TaskEvent_TaskInvalidation::create();
					t->notify_link_force(tempEvent, l);
				}

				if (!oldRequirements && newRequirements)
				{
					TaskEvent_TaskValidation::UPtr tempEvent = TaskEvent_TaskValidation::create();
					t->notify_link(tempEvent, l);
				}
            }
		}

		if(it_task != m_execute_map.cend())
		{
			for (auto it = it_task->second.cbegin(); it != it_task->second.cend(); it++)
			{
				LocalTask::SPtr t = *it;

				if (t->m_requirementsMet)
					t->notify_link(e, l); // if the requirements are met, then execute
			}
		}
    }
	
    inline typename BaseLink::InitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    template<class T>
    inline typename DataOut<T>::InitData initData(DataOut<T> * , const T v, const char * name, const char * help) {
        return typename DataOut<T>::InitData(v,name,help,this);
    }

    template<class T>
    inline typename BaseLink::InitLink initData(DataOut<T> * , const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    const std::set<BaseDataLinkIn::SPtr> & getInputLinks() const { return m_links_input; }

    const std::set<BaseDataLinkOut::SPtr> & getOutputLinks() const { return m_links_output; }

    const std::set<BaseDataLinkInOut::SPtr> & getInOutputLinks() const { return m_links_inoutput; }

    const std::set<BaseDataLinkContainer::SPtr> & getOutputData() const { return m_data_output; }

    const std::set<Signal::SPtr> & getSignal() const { return m_links_signal; }

    const std::set<BaseDataListInput::SPtr> & getDataListInput() const { return m_links_listinput; }

    LocalTask::SPtr installTask(std::function<void()> f, const std::string & sub_name = "") {
        LocalTask * t = new LocalTask(this, sub_name, f); //it is put in a shared point no delete
        LocalTask::SPtr sptr(t);

        return sptr;
    }

	void uninstallTask(LocalTask::SPtr t) {
        for (auto it=m_execute_map.begin();it!=m_execute_map.end();it++) {
            erase_task(t,it->second);
        }
        for (auto it=m_requirements_map.begin();it!=m_requirements_map.end();it++) {
            erase_task(t,it->second);
        }
    }

    const std::map<const BaseLink*, std::vector<LocalTask::SPtr> >& getExecuteMap() const {
		return m_execute_map;
	}

    const std::map<const BaseLink*, std::vector<LocalTask::SPtr> >& getRequirementMap() const {
		return m_requirements_map;
	}

    const std::vector<LocalTask::SPtr> * getRegisteredTask( BaseLink * link) const {
        std::map<const BaseLink*, std::vector<LocalTask::SPtr> >::const_iterator it;
        if((it = m_execute_map.find(link)) != m_execute_map.cend() )
            return &(it->second);
        else
            return NULL;
	}

    template<class R>
    static inline std::string decodeClassName() {
        return helper::NameDecoder::decodeClassName(typeid(R));
    }

    template<class R>
    static inline std::string decodeNamespaceName() {
        return helper::NameDecoder::decodeNamespaceName(typeid(R));
    }

    template<class R>
    static inline std::string decodeTemplateName() {
        return helper::NameDecoder::decodeTemplateName(typeid(R));
    }

    size_t getId() const override { return BaseNode::getId();}

    const std::type_info& getTypeInfo() const {
        return typeid(*this);
    }


	void registerTaskLink(BaseLink* l, LocalTask::SPtr task) {
		push_task(task,m_execute_map[l]);
	}

	void unregisterTaskLink(BaseLink* l, LocalTask::SPtr task) {

		auto it_link=m_execute_map.find(l);
		if (it_link == m_execute_map.cend()) return;

		erase_task(task, it_link->second);
		if (it_link->second.empty()) m_execute_map.erase(it_link);
	}

	void registerRequirementsLink(BaseLink* l, LocalTask::SPtr task) {
		push_task(task,m_requirements_map[l]);
	}

	void unregisterRequirementsLink(BaseLink* l, LocalTask::SPtr task) {

		auto it_link=m_requirements_map.find(l);
		if (it_link == m_requirements_map.cend()) return;

		erase_task(task, it_link->second);
		if (it_link->second.empty()) m_requirements_map.erase(it_link);
	}

	void clearLinkFromTasks(BaseLink* l)
	{
		auto it_task = m_execute_map.find(l);
		auto it_requirements = m_requirements_map.find(l);
		if ((it_task==m_execute_map.end()) && (it_requirements == m_requirements_map.end())) return;

		if (it_task !=m_execute_map.end())
		{
			std::vector<LocalTask::SPtr> &tasksInput = it_task->second;
			for (auto it = tasksInput.begin(); it != tasksInput.end(); it++)
			{
				for (auto itIn = (*it)->getInputs().begin(); itIn != (*it)->getInputs().end(); ++itIn)
				{
					(*itIn)->removeInput(l);
				}
			}
			m_execute_map.erase(it_task);
		}

		if((it_requirements != m_requirements_map.end()))
		{
			std::vector<LocalTask::SPtr> & tasksRequirments = it_requirements->second;
			for (auto it=tasksRequirments.begin();it!=tasksRequirments.end();it++)
			{
				for(auto itIn = (*it)->getRequirements().begin(); itIn != (*it)->getRequirements().end(); ++itIn)
				{
					(*itIn)->removeLink(l);
				}
			}
			m_requirements_map.erase(it_requirements);
		}
	}


	const std::set<LocalTask::SPtr> getTasks() const
	{
		std::set<LocalTask::SPtr> tasks;
		for(auto& it : m_execute_map)
		{
			for(auto& task : it.second)
			{
				tasks.insert(task);
			}
		}
		for(auto& it : m_requirements_map)
		{
			for(auto& task : it.second)
			{
				tasks.insert(task);
			}
		}
		return tasks;
	}


	const std::stringstream& getInternalStream() const
	{
		return stream;
	}

    inline BaseParameter::WPtr getParam(const std::string & name) {
        return getObjectFromName(name,m_setParams);
    }

    inline BaseDataLinkIn::WPtr getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    inline BaseDataLinkOut::WPtr getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    inline BaseDataLinkInOut::WPtr getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    inline BaseDataLinkContainer::WPtr getOutputData(const std::string & name) {
        return getObjectFromName(name,m_data_output);
    }

    inline Signal::WPtr getSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal);
    }

    inline BaseDataListInput::WPtr getDataListInput(const std::string & name) {
        return getObjectFromName(name,m_links_listinput);
    }

    void registerInputLink(BaseDataLinkIn * l) override {
        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) return;
        }

        m_links_input.insert(std::shared_ptr<BaseDataLinkIn>(l,ReleaseLinkDestroy));
    }

    void registerOutputLink(BaseDataLinkOut * l) override {
        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_output.insert(std::shared_ptr<BaseDataLinkOut>(l,ReleaseLinkDestroy));
    }

    void registerOutputData(BaseDataLinkContainer * l) override {
        for (auto it=m_data_output.cbegin();it!=m_data_output.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_data_output.insert(std::shared_ptr<BaseDataLinkContainer>(l,ReleaseLinkDestroy));
    }

    void registerInOutputLink(BaseDataLinkInOut * l) override {
        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_inoutput.insert(std::shared_ptr<BaseDataLinkInOut>(l,ReleaseLinkDestroy));
    }

    void registerSignal(Signal * l) override {
        for (auto it=m_links_signal.cbegin();it!=m_links_signal.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_signal.insert(std::shared_ptr<Signal>(l,ReleaseLinkDestroy));
    }

    void registerListInput(BaseDataListInput * l) override {
        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_listinput.insert(std::shared_ptr<BaseDataListInput>(l,ReleaseLinkDestroy));
    }

    void unregisterInputLink(BaseDataLinkIn * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) {
                m_links_input.erase(it);
                return;
            }
        }
    }

    void unregisterOutputLink(BaseDataLinkOut * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) {
                m_links_output.erase(it);
                return;
            }
        }
    }

    void unregisterInOutputLink(BaseDataLinkInOut * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) {
                m_links_inoutput.erase(it);
                return;
            }
        }
    }

    void unregisterOutputData(BaseDataLinkContainer * l) override {
        for (auto it=m_data_output.cbegin();it!=m_data_output.cend();it++) {
            if ((*it).get() == l) {
                m_data_output.erase(it);
                return;
            }
        }
    }

    void unregisterSignal(Signal * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_signal.cbegin();it!=m_links_signal.cend();it++) {
            if ((*it).get() == l) {
                m_links_signal.erase(it);
                return;
            }
        }
    }

    void unregisterListInput(BaseDataListInput * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) {
                m_links_listinput.erase(it);
                return;
            }
        }
    }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::map<const BaseLink*, std::vector<LocalTask::SPtr> > m_execute_map;
    std::map<const BaseLink*, std::vector<LocalTask::SPtr> > m_requirements_map;



private:
    static inline void erase_task(LocalTask::SPtr t, std::vector<LocalTask::SPtr> & tasks) {
        for (int i=tasks.size()-1;i>=0;i--) {
            if (tasks[i] == t) {
                tasks.erase(tasks.cbegin()+i);
            }
        }
    }


	static inline void push_task(LocalTask::SPtr t, std::vector<LocalTask::SPtr> & tasks) {
        for (unsigned i=0;i<tasks.size();i++) {
            if (tasks[i] == t) return; // task is already in the list
        }
        tasks.push_back(t);
    }

    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::set<std::shared_ptr<T> > & ctx) {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

    static void ReleaseLinkDestroy(BaseLink*) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    }


};


}
