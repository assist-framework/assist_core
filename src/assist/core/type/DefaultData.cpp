#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/FileName.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/vector.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/TextFile.h>
#include <assist/core/type/RigidDeriv.h>

namespace assist::core {

int DataBoolClass = RegisterObject("bool")
.add_data<bool>()
.add_data<int>()
.add_data<unsigned>()
.add_data<double>()
.add_data<float>()
.add_data<std::string>()
.add_data<Rigid3dTypes::Coord>()
.add_data<Quatd>()
.add_data<Vec2u>()
.add_data<Vec2i>()
.add_data<Vec2f>()
.add_data<Vec2d>()
.add_data<Vec3u>()
.add_data<Vec3i>()
.add_data<Vec3f>()
.add_data<Vec3d>()
.add_data<Vec4u>()
.add_data<Vec4i>()
.add_data<Vec4f>()
.add_data<Vec4d>()
.add_data<Vec6f>()
.add_data<Vec6d>()
.add_data<Mat3x3d>()
.add_data<Mat4x4d>()
.add_data<std::vector<unsigned>> ()
.add_data<std::vector<int>> ()
.add_data<std::vector<float>> ()
.add_data<std::vector<double>> ()
.add_data<std::vector<Vec2d>> ()
.add_data<std::vector<Vec3u>> ()
.add_data<std::vector<Vec3i>> ()
.add_data<std::vector<Vec3f>> ()
.add_data<std::vector<Vec3d>> ()
.add_data<std::vector<Vec6d>> ()
.add_data<std::vector<Vec6f>> ()
.add_data<std::vector<Vec4u>> ()
.add_data<std::vector<Vec4d>> ()
.add_data<std::vector<Vec4i>> ()
.add_data<std::vector<Vec2u>> ()
.add_data<std::vector<Vec2i>> ()
.add_data<std::vector<Rigid3dTypes::Coord>> ()
.add_data<std::vector<Rigid3fTypes::Coord>> ()
.add_data<std::vector<RigidDeriv3d>> ()
.add_data<std::vector<std::vector<double>>> ()
.add_data<std::vector<std::vector<Vec3d>>> ()
.add_data<Filename>()
.add_data<TextFile>();

int conv = assist::core::TypeConvFactory::RegisterConversion("")
.add<std::vector<Rigid3d>,Rigid3d>([](const std::vector<Rigid3d> *res,Rigid3d *data){

    *data=(*res)[0];
    })

.add<Rigid3d,std::vector<Rigid3d>>([](const Rigid3d *res, std::vector<Rigid3d> *data){

    data->clear();

    data->push_back(*res);
});
}
