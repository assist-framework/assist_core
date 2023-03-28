#include <assist/core/components/NotEngine.h>
#include <assist/core/ObjectFactory.h>

#include <thread>
#include <chrono>

namespace assist::core
{

int NotEngineClass = RegisterObject("NotEngine")
		.add<NotEngine>();

}