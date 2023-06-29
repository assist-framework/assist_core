#include <assist/core/components/VectorItemSelection.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/RigidTypes.h>

namespace assist::core {

int VectorItemSelectionClass = RegisterObject("VectorItemSelection")
.add_task<VectorItemSelection<Vec3d>>()
.add_task<VectorItemSelection<std::vector<Vec3d>>>()
.add_task<VectorItemSelection<Rigid3d>>()
;

}
