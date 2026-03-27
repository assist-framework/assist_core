#include <assist/core/ObjectFactory.h>
#include <assist/core/components/FrequencySignal.h>

namespace assist::core {

int FrequencySignalClass = ObjectFactory::RegisterObject()
.add<FrequencySignal>();

}
