#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/FileName.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/TextFile.h>
#include <assist/core/type/RigidDeriv.h>

namespace assist::core {

int DataBoolClass = RegisterObject("bool")
.add_data<bool>();

int DataIntClass = RegisterObject("int")
.add_data<int>();

int DataUnsignedClass = RegisterObject("unsigned")
.add_data<unsigned>();

int DataDoubleClass = RegisterObject("double")
.add_data<double>();

int DataFloatClass = RegisterObject("float")
.add_data<float>();

int DataStringClass = RegisterObject("string")
.add_data<std::string>();

int DataRigidClass = RegisterObject("Rigid")
.add_data<Rigid3dTypes::Coord>();

int DataQuatClass = RegisterObject("Quat")
.add_data<Quatd>();


int DataVec2Class = RegisterObject("Vec2")
.add_data<Vec2u>()
.add_data<Vec2i>()
.add_data<Vec2f>()
.add_data<Vec2d>();

int DataVec3Class = RegisterObject("Vec3")
.add_data<Vec3u>()
.add_data<Vec3i>()
.add_data<Vec3f>()
.add_data<Vec3d>();


int DataVec4Class = RegisterObject("Vec4")
.add_data<Vec4u>()
.add_data<Vec4i>()
.add_data<Vec4f>()
.add_data<Vec4d>();

int DataVec6Class = RegisterObject("Vec6")
.add_data<Vec6f>()
.add_data<Vec6d>();

int DataVectorClass = RegisterObject("Vector")
.add_data<std::vector<unsigned>> ()
.add_data<std::vector<int>> ()
.add_data<std::vector<float>> ()
.add_data<std::vector<double>> ()
.add_data<std::vector<Vec3u>> ()
.add_data<std::vector<Vec3i>> ()
.add_data<std::vector<Vec3f>> ()
.add_data<std::vector<Vec3d>> ()
.add_data<std::vector<Vec6d>> ()
.add_data<std::vector<Vec6f>> ()
.add_data<std::vector<Vec4u>> ()
.add_data<std::vector<Vec4i>> ()
.add_data<std::vector<Vec2u>> ()
.add_data<std::vector<Vec2i>> ()
.add_data<std::vector<Rigid3dTypes::Coord>> ()
.add_data<std::vector<Rigid3fTypes::Coord>> ()
.add_data<std::vector<RigidDeriv3d>> ()
.add_data<std::vector<std::vector<double>>> ()
.add_data<std::vector<std::vector<Vec3d>>> ()
;

//int DataSetClass = RegisterObject("Set")
//.add_data<std::set<unsigned>> ()
//.add_data<std::set<int>> ()
//.add_data<std::set<float>> ()
//.add_data<std::set<double>> ()
//.add_data<std::set<Vec2u>> ()
//.add_data<std::set<Vec2i>> ()
//.add_data<std::set<Vec3u>> ()
//.add_data<std::set<Vec3i>> ()
//.add_data<std::set<Vec3f>> ()
//.add_data<std::set<Vec3d>> ()
//.add_data<std::set<Vec4i>> ()
//.add_data<std::set<Vec4u>> ()
//.add_data<std::set<Vec6d>> ()
//.add_data<std::set<Vec6f>> ()
////.add_data<std::set<Rigid3dTypes::Coord>> ()
////.add_data<std::set<Rigid3fTypes::Coord>> ()
////.add_data<std::set<RigidDeriv3d>> ()
////.add_data<std::set<std::set<double>>> ()
//;

int DataFilename = RegisterObject("Filename")
.add_data<Filename>()
.add_data<TextFile>();
}
