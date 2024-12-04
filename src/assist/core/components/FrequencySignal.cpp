#include <assist/core/ObjectFactory.h>
#include <assist/core/components/FrequencySignal.h>

namespace assist::core {

int FrequencySignalClass = core::RegisterObject("FrequencySignal")
.add_task<FrequencySignal>(R"(
**FrequencySignal** is a real-time component for tracking the elapsed time between events and updating frequency data for performance monitoring and analysis.

Tracks elapsed time between events and stores frequency data in real-time.
Used for performance analysis and monitoring event frequencies.
)");

}
