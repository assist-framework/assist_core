#include <assist/core/model/Base.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/FileName.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/vector.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/TextFile.h>
#include <assist/core/type/RigidDeriv.h>

namespace assist::core {
    using visual_index_type = unsigned int;

int DataBoolClass = RegisterObject()
    .add_data<bool>("Boolean data type for true/false values")
    .add_data<int>("Integer data type for whole numbers")
    .add_data<unsigned>("Unsigned integer data type for non-negative values")
    .add_data<double>("Double precision floating-point data type")
    .add_data<float>("Single precision floating-point data type")
    .add_data<std::string>("String data type for text")
    .add_data<Rigid3dTypes::Coord>("3D coordinate for rigid body in double precision")
    .add_data<Quatd>("Quaternion representation in double precision")
    .add_data<Vec2u>("2D vector of unsigned integers")
    .add_data<Vec2i>("2D vector of integers")
    .add_data<Vec2f>("2D vector of floats")
    .add_data<Vec2d>("2D vector of doubles")
    .add_data<Vec3u>("3D vector of unsigned integers")
    .add_data<Vec3i>("3D vector of integers")
    .add_data<Vec3f>("3D vector of floats")
    .add_data<Vec3d>("3D vector of doubles")
    .add_data<Vec4u>("4D vector of unsigned integers")
    .add_data<Vec4i>("4D vector of integers")
    .add_data<Vec4f>("4D vector of floats")
    .add_data<Vec4d>("4D vector of doubles")
    .add_data<Vec6f>("6D vector of floats")
    .add_data<Vec6d>("6D vector of doubles")
    .add_data<Mat3x3d>("3x3 matrix of doubles for transformations")
    .add_data<Mat4x4d>("4x4 matrix of doubles for transformations")
    .add_data<Mat6x6>("6x6 matrix of doubles for transformations")
    .add_data<std::vector<fixed_array<unsigned int, 3>>>("Vector of fixed_array of 3 unsigned integers")
    .add_data<std::vector<unsigned>>("Vector of unsigned integers")
    .add_data<std::vector<int>>("Vector of integers")
    .add_data<std::vector<float>>("Vector of floats")
    .add_data<std::vector<double>>("Vector of doubles")
    .add_data<std::vector<Vec2d>>("Vector of 2D double vectors")
    .add_data<std::vector<Vec3u>>("Vector of 3D unsigned integer vectors")
    .add_data<std::vector<Vec3i>>("Vector of 3D integer vectors")
    .add_data<std::vector<Vec3f>>("Vector of 3D float vectors")
    .add_data<std::vector<Vec3d>>("Vector of 3D double vectors")
    .add_data<std::vector<Vec6d>>("Vector of 6D double vectors")
    .add_data<std::vector<Vec6f>>("Vector of 6D float vectors")
    .add_data<std::vector<Vec4u>>("Vector of 4D unsigned integer vectors")
    .add_data<std::vector<Vec4d>>("Vector of 4D double vectors")
    .add_data<std::vector<Vec4i>>("Vector of 4D integer vectors")
    .add_data<std::vector<Vec2u>>("Vector of 2D unsigned integer vectors")
    .add_data<std::vector<Vec2i>>("Vector of 2D integer vectors")
    .add_data<std::vector<Rigid3dTypes::Coord>>("Vector of 3D rigid body coordinates")
    .add_data<std::vector<Rigid3fTypes::Coord>>("Vector of 3D rigid body coordinates in float precision")
    .add_data<std::vector<RigidDeriv3d>>("Vector of 3D rigid body derivatives")
    .add_data<std::vector<std::vector<double>>>("Nested vector of doubles")
    .add_data<std::vector<std::vector<Vec3d>>>("Nested vector of 3D double vectors")
    .add_data<Filename>("File name representation")
    .add_data<TextFile>("Text file representation for file content");

int conv = assist::core::TypeConvFactory::RegisterConversion("")
.add<std::vector<Rigid3d>,Rigid3d>([](const std::vector<Rigid3d> *res,Rigid3d *data){

    *data=(*res)[0];
    })

.add<Rigid3d,std::vector<Rigid3d>>([](const Rigid3d *res, std::vector<Rigid3d> *data){

    data->clear();

    data->push_back(*res);
});
}
