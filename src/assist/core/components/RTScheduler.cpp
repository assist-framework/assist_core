#include <assist/core/components/RTScheduler.h>
#include <assist/core/ObjectFactory.h>
#include <iostream>

namespace assist::core {

int RTSchedulerClass = ObjectFactory::RegisterObject()
.add<RTScheduler>();

}
