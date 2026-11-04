#include <assist/core/ObjectFactory.h>
#include <assist/core/components/SignalSequencer.h>
#include <assist/core/components/RTScheduler.h>

namespace assist::core {

static int RegisteredObject = ObjectFactory::RegisterObject()
.add<AnySignalSequencer>("Set the number of output signal as parameter. Each signal will be executed in order.")
.add<SignalSequencer<RTEvent>>("Set the number of output signal as parameter. Each signal will be executed in order.");
}
