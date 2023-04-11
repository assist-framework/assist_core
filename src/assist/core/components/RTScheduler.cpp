#include <assist/core/components/RTScheduler.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();

int DataSchedulerClass = RegisterObject("RTScheduler")
.add<DataNode<DataRTScheduler> >();

}
