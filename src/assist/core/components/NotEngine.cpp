#include <assist/core/components/NotEngine.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int NotEngineClass = RegisterObject("NotEngine")
.add_task<NotEngine>();


int MyBoolClass = RegisterObject("MyBool")
.add_data<MyBoolValid>();

}
