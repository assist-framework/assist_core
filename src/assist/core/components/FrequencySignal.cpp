#include <assist/core/ObjectFactory.h>
#include <assist/core/components/FrequencySignal.h>

namespace assist::core {

int FrequencySignalClass = core::RegisterObject()
.add_task<FrequencySignal>();

}
