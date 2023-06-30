#include <assist/core/components/FreezeData.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/Vec.h>


namespace assist::core {

int FreezeDataVec3d = core::RegisterObject("FreezeDataVec3d")
.add_task<FreezeData<std::vector<Vec3d>>>();

}
