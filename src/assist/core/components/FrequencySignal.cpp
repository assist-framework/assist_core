#include <assist/core/ObjectFactory.h>
#include <assist/core/components/FrequencySignal.h>

namespace assist::core {

int FrequencySignalClass = core::RegisterObject("FrequencySignal")
.add_task<FrequencySignal>("Description of FrequencySignal");

}
