#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    TaskEvent() = default;

	virtual ~TaskEvent() = default;

    static inline std::string staticType() { return "DEFAULT"; }

    virtual std::string dynamicType() const { return staticType(); }

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }

	static inline std::string staticType() { return "CONNECTION"; }

	virtual std::string dynamicType() const { return staticType(); }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }

	static inline std::string staticType() { return "DISCONNECTION"; }

	virtual std::string dynamicType() const { return staticType(); }
};

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

	static inline std::string staticType() { return "MODIFICATION"; }

	virtual std::string dynamicType() const { return staticType(); }

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

class TaskEvent_Invalidation : public TaskEvent {
public:
	TaskEvent_Invalidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Invalidation()); }

	static inline std::string staticType() { return "INVALIDATION"; }

	virtual std::string dynamicType() const { return staticType(); }
};

class TaskEvent_Validation : public TaskEvent {
public:
	TaskEvent_Validation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Validation()); }

	static inline std::string staticType() { return "VALIDATION"; }

	virtual std::string dynamicType() const { return staticType(); }
};



template<class T>
bool testEventType( TaskEvent::SPtr comparedEvent )
{
	return comparedEvent->dynamicType() == T::staticType();
}

template<class T, class T2, class... dT>
bool testEventType(  TaskEvent::SPtr comparedEvent )
{
	return (comparedEvent->dynamicType() == T::staticType()) || testEventType<T2, dT...>(comparedEvent);
}




}
