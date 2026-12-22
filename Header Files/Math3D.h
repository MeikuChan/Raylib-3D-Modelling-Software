#pragma once
#include "EditorTypes.h"

namespace editor {

float ClampFloat(float value, float minimum, float maximum);
Vector3 Add(Vector3 a, Vector3 b);
Vector3 Sub(Vector3 a, Vector3 b);
Vector3 Mul(Vector3 value, float scalar);
Vector3 Div(Vector3 value, float scalar);
float Dot(Vector3 a, Vector3 b);
Vector3 Cross(Vector3 a, Vector3 b);
float Length(Vector3 value);
Vector3 Normalize(Vector3 value);

Vector3 RotateEuler(Vector3 value, Vector3 degrees);
Vector3 InverseRotateEuler(Vector3 value, Vector3 degrees);
Vector3 TransformPoint(const Object3D& object, Vector3 localPoint);
Vector3 WorldDeltaToLocal(const Object3D& object, Vector3 worldDelta);
Vector3 ObjectAxis(const Object3D& object, int axis);
Matrix ObjectTransformMatrix(const Object3D& object);

Ray MouseRay(Camera3D camera);
bool RayPlane(Ray ray, Vector3 point, Vector3 normal, Vector3* hit);
bool RayAxisParameter(Ray ray, Vector3 linePoint, Vector3 axis, float* parameter);
bool RayTriangle(Ray ray, Vector3 v0, Vector3 v1, Vector3 v2, float* distance);
float PointSegmentDistance(Vector2 point, Vector2 segmentStart, Vector2 segmentEnd);
Vector3 AxisPlaneU(const Object3D& object, int axis);
Vector3 AxisPlaneV(const Object3D& object, int axis);
float WrapAngle(float radians);

} // namespace editor
