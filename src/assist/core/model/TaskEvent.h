#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

static size_t hash_string(std::string str) { return std::hash<std::string>{}(str); }

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    TaskEvent() = default;

	virtual ~TaskEvent() = default;

	static inline SPtr create() { return SPtr(new TaskEvent()); }


	static inline size_t staticType() { return hash_string(std::string("DEFAULT")); }

    virtual size_t dynamicType() const { return staticType(); }

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }

	static inline size_t staticType() { return hash_string(std::string("CONNECTION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }

	static inline size_t staticType() { return hash_string(std::string("DISCONNECTION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

	static inline size_t staticType() { return hash_string(std::string("MODIFICATION")); }

	virtual size_t dynamicType() const { return staticType(); }

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

class TaskEvent_Invalidation : public TaskEvent {
public:
	TaskEvent_Invalidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Invalidation()); }

	static inline size_t staticType() { return hash_string(std::string("INVALIDATION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class TaskEvent_Validation : public TaskEvent {
public:
	TaskEvent_Validation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Validation()); }

	static inline size_t staticType() { return hash_string(std::string("VALIDATION")); }

	virtual size_t dynamicType() const { return staticType(); }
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
