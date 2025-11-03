#pragma once

#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/BaseLinks.h>

namespace assist::core {

class BaseTaskInput {
public:

    virtual ~BaseTaskInput() {}

};

class TaskInput_OnModification : public BaseTaskInput {
public:

    virtual ~TaskInput_OnModification() {}

    void addInputModification(const std::list<ConnectableInputTask *>& inputs) {

    }

    virtual void on_modification(core::TaskEvent_Modification * ) = 0;
};


class TaskInput_OnTaskValidation : public BaseTaskInput {
public:

    virtual ~TaskInput_OnTaskValidation() {}

    virtual void on_validation(core::TaskEvent_TaskValidation * ) = 0;
};


template<class T>
class TaskInput_OnSignal : public BaseTaskInput {
public:

    virtual void on_signal(T * ) = 0;

};

class TaskInput_OnAnySignal : public BaseTaskInput {
public:

    virtual void on_signal() = 0;

};


template <typename... Ts>
class TaskInput : public Ts... { // héritage multiple sur le pack Ts
public:

    virtual ~TaskInput() {}

};


}

namespace assist {

typedef core::TaskInput_OnModification TaskInput_OnModification;
typedef core::TaskInput_OnTaskValidation TaskInput_OnTaskValidation;
typedef core::TaskInput_OnAnySignal TaskInput_OnAnySignal;

}
