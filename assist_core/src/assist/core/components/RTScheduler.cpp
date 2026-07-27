#include <assist/core/components/RTScheduler.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int RTSchedulerClass = ObjectFactory::RegisterObject()
.add<RTScheduler>();

}
