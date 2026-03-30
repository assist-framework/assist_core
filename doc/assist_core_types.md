\page assist_core_types Geometric Data Types

# Geometric Data Types

## Overview

**assist_core** provides a set of **geometric data types** optimized for simulation and robotics applications. These types are designed to be:

- **Performant**: Vectorized operations and optimizations
- **Compatible**: Integrated serialization and display
- **Typed**: Compile-time safety
- **Interoperable**: Conversion to/from Eigen, CUDA, etc.

## Vectors (Vec)

### Definition

```cpp
template <size_t N, typename T>
class Vec {
    T data[N];
    // ... operations
};
```

### Predefined Types

```cpp
// 2D vectors
typedef Vec<2, float>  Vec2f;
typedef Vec<2, double> Vec2d;

// 3D vectors (most common)
typedef Vec<3, float>  Vec3f;
typedef Vec<3, double> Vec3d;
typedef Vec<3, double> Vec3;  // Default alias

// 4D vectors (for quaternions, homogeneous coordinates)
typedef Vec<4, float>  Vec4f;
typedef Vec<4, double> Vec4d;
```

### Basic Usage

```cpp
// Construction
Vec3 v1;                          // Uninitialized
Vec3 v2(1.0, 2.0, 3.0);          // Explicit components
Vec3 v3(5.0);                     // All to 5.0
Vec3 v4 = Vec3::zero();           // (0, 0, 0)
Vec3 v5 = Vec3::one();            // (1, 1, 1)

// Access
v2[0] = 10.0;                     // Index access
double x = v2.x();                // Named access

// Arithmetic
Vec3 v6 = v2 + v3;                // Addition
Vec3 v7 = v2 - v3;                // Subtraction
Vec3 v8 = v2 * 2.0;               // Scalar multiplication
Vec3 v9 = v2 / 2.0;               // Scalar division
Vec3 v10 = v2 * v3;               // Component-wise multiplication

// Vector operations
double dot = v2 * v3;             // Dot product (operator * between two Vec)
Vec3 cross = v2.cross(v3);        // Cross product (3D only)
double norm = v2.norm();          // Euclidean norm
double norm2 = v2.norm2();         // Squared norm
Vec3 unit = v2.normalized();      // Normalized vector

// Comparisons
bool equal = (v2 == v3);          // Component-wise equality
bool approx = v2.isApprox(v3, epsilon);  // Equality with tolerance
```

### Advanced Functions

```cpp
// Interpolation
Vec3 interpolated = Vec3::lerp(v1, v2, 0.5);  // Linear
Vec3 smooth = Vec3::slerp(v1, v2, 0.5);       // Spherical (constant norm)

// Distance
double dist = v1.distance(v2);
double dist2 = v1.distance2(v2);  // Squared (faster)

// Projection
Vec3 proj = v1.projectOn(v2);     // Projection on v2

// Rejection
Vec3 rej = v1.rejectFrom(v2);     // Component orthogonal to v2
```

## Matrices (Mat)

### Definition

```cpp
template <size_t M, size_t N, typename T>
class Mat {
    Vec<N, T> data[M];  // M rows, N columns
};
```

### Predefined Types

```cpp
// Square matrices
typedef Mat<2, 2, float>  Mat2x2f;
typedef Mat<3, 3, float>  Mat3x3f;
typedef Mat<3, 3, double> Mat3x3d;
typedef Mat<3, 3, double> Mat3x3;
typedef Mat<4, 4, float>  Mat4x4f;
typedef Mat<4, 4, double> Mat4x4d;

// Rectangular matrices
typedef Mat<3, 4, double> Mat3x4;  // For affine transformations
```

### Basic Usage

```cpp
// Construction
Mat3x3 m1;                                     // Uninitialized
Mat3x3 m2 = Mat3x3::identity();                // Identity matrix
Mat3x3 m3(Vec3(1,0,0), Vec3(0,1,0), Vec3(0,0,1)); // By columns

// Access
Vec3 col = m2.col(0);               // First column
Vec3 row = m2.row(0);               // First row
double val = m2(0, 0);              // Element (0,0)

// Operations
Mat3x3 m4 = m2 + m3;                // Addition
Mat3x3 m5 = m2 * m3;                // Matrix multiplication
Vec3 v = m2 * Vec3(1, 2, 3);        // Matrix-vector multiplication
Mat3x3 m6 = m2 * 2.0;               // Scalar multiplication
Mat3x3 m7 = m2.transposed();        // Transpose

// Inversion (if possible)
Mat3x3 inv = m2.inverted();           // Inverse
bool invertible = m2.invert(inv);    // Test and invert

// Determinant
double det = m2.determinant();

// Trace
double tr = m2.trace();
```

### Transformation Matrices

```cpp
// Rotation
Mat3x3 rotX = Mat3x3::rotationX(angle);     // Around X
Mat3x3 rotY = Mat3x3::rotationY(angle);     // Around Y
Mat3x3 rotZ = Mat3x3::rotationZ(angle);     // Around Z
Mat3x3 rot = Mat3x3::rotation(axis, angle); // Around arbitrary axis

// Scale
Mat3x3 scale = Mat3x3::scaling(2.0, 3.0, 4.0);

// Composite transformation
Mat3x3 transform = scale * rotZ * rotY;  // Order: rotY first, then rotZ, then scale
```

## Quaternions (Quat)

### Definition

```cpp
template <typename T>
class Quat {
    Vec<4, T> data;  // (x, y, z, w) where w is scalar part
};

typedef Quat<float>  Quatf;
typedef Quat<double> Quatd;
typedef Quat<double> Quat;
```

### Basic Usage

```cpp
// Construction
Quat q1;                                           // Uninitialized
Quat q2 = Quat::identity();                        // (0, 0, 0, 1)
Quat q3(Vec3(0, 0, 1), M_PI / 2);                // Axis + angle
Quat q4 = Quat::fromEuler(roll, pitch, yaw);     // Euler angles
Quat q5 = Quat::fromRotationMatrix(rot);          // From matrix

// Access
Vec3 axis = q3.axis();                             // Rotation axis
double angle = q3.angle();                         // Angle in radians

// Operations
Quat q6 = q2 * q3;                                 // Composition (watch order!)
Quat q7 = q3.inverse();                            // Inverse
Quat q8 = q3.normalized();                         // Normalization

// Apply to vector
Vec3 rotated = q3.rotate(Vec3(1, 0, 0));         // Rotate a vector

// Interpolation
Quat interp = Quat::slerp(q1, q2, 0.5);          // Spherical interpolation

// Conversion
Mat3x3 rot = q3.toRotationMatrix();               // To 3x3 matrix
Vec3 euler = q3.toEulerAngles();                  // To Euler angles
```

### Quaternions vs Rotation Matrices

| Criterion | Quaternion | 3x3 Matrix |
|-----------|------------|------------|
| **Memory size** | 4 doubles | 9 doubles |
| **Composition** | 16 multiplications | 27 multiplications |
| **Normalization** | Simple | Complex (SVD) |
| **Interpolation** | Natural SLERP | Difficult |
| **Apply to point** | 15-18 ops | 9 mul + 6 add |
| **Gimbal lock** | No | Yes (Euler) |

**Recommendation**: Use quaternions for rotations, convert to matrix only for massive transformations.

## Rigid Types (RigidTypes)

### Rigid (Rigid Transformation)

Encapsulates a rigid transformation (rotation + translation):

```cpp
class Rigid {
    Quat orientation;   // Rotation
    Vec3 origin;        // Translation
    // (optional) double scale;
};
```

### Usage

```cpp
// Construction
Rigid r1;                                          // Identity
Rigid r2(Vec3(1, 2, 3), Quat::identity());        // Pure translation
Rigid r3(Vec3::zero(), rotation);                  // Pure rotation

// Composition
Rigid r4 = r2 * r3;  // r3 first, then r2

// Application
Vec3 transformed = r2 * Vec3(1, 0, 0);             // Transform a point

// Inversion
Rigid r4_inv = r4.inverse();

// Extraction
Vec3 translation = r4.getOrigin();
Quat rotation = r4.getOrientation();
```

### RigidDeriv (Transformation Derivative)

For velocities and accelerations:

```cpp
class RigidDeriv {
    Vec3 linearVelocity;    // v
    Vec3 angularVelocity;   // ω
};

// Application: v_point = V + ω × (P - O)
Vec3 velocityAtPoint(const Rigid& pose, const RigidDeriv& vel, const Vec3& point);
```

## Other Types

### RangeData

For value ranges:

```cpp
template <typename T>
class RangeData {
    T min, max;

    bool contains(T value) const;
    T clamp(T value) const;
    T interpolate(double t) const;  // t in [0, 1]
};
```

### Pair

Typed pair with named access:

```cpp
template <typename T1, typename T2>
class Pair {
    T1 first;
    T2 second;
};
```

### fixed_array

Fixed-size array with value semantics:

```cpp
template <typename T, size_t N>
class fixed_array {
    // Similar to std::array but with mathematical operators
};
```

## Conversion and Interoperability

### To Eigen

```cpp
// Vec3 → Eigen::Vector3d
Eigen::Vector3d eigen_vec = toEigen(vec3);

// Mat3x3 → Eigen::Matrix3d
Eigen::Matrix3d eigen_mat = toEigen(mat3x3);

// Inverse
Vec3 back = fromEigen(eigen_vec);
```

### To CUDA

```cpp
// Vec3 can be used directly in CUDA kernels
__global__ void kernel(Vec3* points, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) {
        points[i] = points[i] * 2.0;
    }
}
```

### Serialization

```cpp
// To string
std::string str = v.toString();  // "1.0 2.0 3.0"

// From string
std::istringstream("1 2 3") >> v;

// JSON (if available)
json j = v;
Vec3 v2 = j.get<Vec3>();
```

## Best Practices

### 1. Use Predefined Types

```cpp
// CORRECT
Vec3 position;           // Default double precision
Quat orientation;

// AVOID (unless specific need)
Vec<3, float> position;  // Single precision
```

### 2. Prefer In-Place Operations

```cpp
// CORRECT (fewer allocations)
result = v1 + v2 + v3;  // Single temporary

// AVOID
Vec3 temp1 = v1 + v2;
result = temp1 + v3;    // Two temporaries
```

### 3. Normalize Quaternions

```cpp
// CORRECT
Quat q = Quat(axis, angle).normalized();

// AVOID (accumulates errors)
Quat q = q1 * q2 * q3;  // Without intermediate normalization
```

### 4. Use norm2() for Comparisons

```cpp
// CORRECT (no sqrt)
if (v.norm2() < epsilon * epsilon) { /* ... */ }

// AVOID (expensive sqrt)
if (v.norm() < epsilon) { /* ... */ }
```

### 5. Pass by Const Reference

```cpp
// CORRECT
void process(const Vec3& point);

// AVOID (unnecessary copy)
void process(Vec3 point);
```

## Performance

| Operation | Approximate Cost |
|-----------|------------------|
| Vec3 addition | 3 additions |
| Vec3 dot product | 3 multiplications + 2 additions |
| Vec3 cross product | 6 multiplications + 3 additions |
| Mat3x3 × Vec3 | 9 multiplications + 6 additions |
| Mat3x3 × Mat3x3 | 27 multiplications + 18 additions |
| Quat × Quat | 16 multiplications + 12 additions |
| Quat rotate Vec3 | ~15 operations |

**Optimizations**: Compiler automatically vectorizes with SSE/AVX when available.
