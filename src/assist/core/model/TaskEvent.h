#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

static size_t hash_string(std::string str) { return std::hash<std::string>{}(str); }

class TaskEvent {
public:

    typedef std::unique_ptr<TaskEvent> UPtr;

    TaskEvent() = default;

	virtual ~TaskEvent() = default;

	static inline UPtr create() { return UPtr(new TaskEvent()); }


	static inline size_t staticType() { return hash_string(std::string("DEFAULT")); }

    virtual size_t dynamicType() const { return staticType(); }

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() = default;

    static inline UPtr create() { return UPtr(new TaskEvent_Connection()); }

	static inline size_t staticType() { return hash_string(std::string("CONNECTION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() = default;

    static inline UPtr create() { return UPtr(new TaskEvent_Disconnection()); }

	static inline size_t staticType() { return hash_string(std::string("DISCONNECTION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline UPtr create(BaseDataContainer * d) { return UPtr(new TaskEvent_Modification(d)); }

	static inline size_t staticType() { return hash_string(std::string("MODIFICATION")); }

	virtual size_t dynamicType() const { return staticType(); }

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

class TaskEvent_TaskInvalidation : public TaskEvent {
public:
    TaskEvent_TaskInvalidation() = default;

    static inline UPtr create() { return UPtr(new TaskEvent_TaskInvalidation()); }

	static inline size_t staticType() { return hash_string(std::string("TASK_INVALIDATION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class TaskEvent_TaskValidation : public TaskEvent {
public:
    TaskEvent_TaskValidation() = default;

    static inline UPtr create() { return UPtr(new TaskEvent_TaskValidation()); }

	static inline size_t staticType() { return hash_string(std::string("TASK_VALIDATION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class TaskEvent_DataInvalidation : public TaskEvent {
public:
    TaskEvent_DataInvalidation() = default;

    static inline UPtr create() { return UPtr(new TaskEvent_DataInvalidation()); }

	static inline size_t staticType() { return hash_string(std::string("DATA_INVALIDATION")); }

	virtual size_t dynamicType() const { return staticType(); }
};

class TaskEvent_DataValidation : public TaskEvent {
public:
    TaskEvent_DataValidation() = default;

    static inline UPtr create() { return UPtr(new TaskEvent_DataValidation()); }

	static inline size_t staticType() { return hash_string(std::string("DATA_VALIDATION")); }

	virtual size_t dynamicType() const { return staticType(); }
};



template<class T>
bool testEventType( TaskEvent::UPtr& comparedEvent )
{
	return comparedEvent->dynamicType() == T::staticType();
}

template<class T, class T2, class... dT>
bool testEventType(  TaskEvent::UPtr& comparedEvent )
{
	return (comparedEvent->dynamicType() == T::staticType()) || testEventType<T2, dT...>(comparedEvent);
}




}
