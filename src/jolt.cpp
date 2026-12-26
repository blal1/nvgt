/* jolt.cpp - JoltPhysics wrapper integration
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/

#include <cfloat>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <angelscript.h>
#include <scriptany.h>
#include <scriptarray.h>
#include <scripthandle.h>

#include "jolt.h"
#include "last_error.h"
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Geometry/AABox.h>
#include <Jolt/Geometry/Plane.h>
#include <Jolt/Math/Vec3.h>
#include <Jolt/Math/Quat.h>
#include <Jolt/Math/Mat44.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Body/MotionQuality.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Collision/Shape/ConvexShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCylinderShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/PlaneShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/MutableCompoundShape.h>
#include <Jolt/Physics/Constraints/ConeConstraint.h>
#include <Jolt/Physics/Constraints/DistanceConstraint.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/Constraints/PointConstraint.h>
#include <Jolt/Physics/Constraints/PulleyConstraint.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>
#include <Jolt/Physics/Constraints/SliderConstraint.h>
#include <Jolt/Physics/Vehicle/VehicleConstraint.h>
#include <Jolt/Physics/Vehicle/WheeledVehicleController.h>
#include <Jolt/Physics/SoftBody/SoftBodyContactListener.h>
#include <Jolt/Physics/SoftBody/SoftBodyCreationSettings.h>
#include <Jolt/Physics/SoftBody/SoftBodyManifold.h>
#include <Jolt/Physics/SoftBody/SoftBodyMotionProperties.h>
#include <Jolt/Physics/SoftBody/SoftBodyShape.h>
#include <Jolt/Physics/SoftBody/SoftBodySharedSettings.h>
#include <Jolt/Physics/Collision/CollidePointResult.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionDispatch.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/ScaleHelpers.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Collision/Shape/EmptyShape.h>
#include <Jolt/Physics/Collision/PhysicsMaterialSimple.h>
#include <Jolt/Geometry/GJKClosestPoint.h>
#include <Jolt/Geometry/ConvexSupport.h>
#include <Jolt/Physics/Character/Character.h>
#include <Jolt/Physics/Collision/NarrowPhaseQuery.h>
#include <Jolt/Physics/Collision/PhysicsMaterial.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>

#include "nvgt.h"
#include "sound.h"
#include "nvgt_plugin.h"
#include "nvgt_angelscript.h"
#include "UI.h" // temp alert

using namespace JPH;
using namespace std;

// -- physics_material: ref-counted (via Jolt's RefTarget) override of PhysicsMaterial --
// Note: this Jolt version's PhysicsMaterial only provides debug info; friction/restitution are per-body via BodyInterface.
// We store friction/restitution here and copy them to bodies created with a shape that has this material.
class nvgt_physics_material final : public PhysicsMaterial {
public:
	float friction;
	float restitution;
	string debug_name;
	nvgt_acoustic_material acoustic;
	bool acoustically_transparent = false; // Surfaces of this material are ignored by the raycast provider, so sound passes through them untouched.
	nvgt_physics_material(float friction = 0.2f, float restitution = 0.0f, const string& name = "") : friction(friction), restitution(restitution), debug_name(name), acoustic{{0.10f,0.20f,0.30f}, 0.05f, {0.100f,0.050f,0.030f}} {}
	const char* GetDebugName() const override { return debug_name.c_str(); }
	void as_addref() { AddRef(); }
	void as_release() { Release(); }
};
static string physics_material_get_name(nvgt_physics_material* m) { return m->debug_name; }
static void physics_material_set_name(nvgt_physics_material* m, const string& v) { m->debug_name = v; }

// Builtin named materials. The acoustic values for generic through rock are Steam Audio's own presets, the rest are approximations derived from published absorption coefficients for those materials, mapped onto Steam Audio's low (400Hz), mid (2.5kHz) and high (15kHz) bands. Friction and restitution are typical values for each kind of surface.
struct physics_material_preset { const char* name; float friction, restitution; nvgt_acoustic_material acoustic; };
static const physics_material_preset g_physics_material_presets[] = {
	{"generic", 0.50f, 0.10f, {{0.10f,0.20f,0.30f}, 0.05f, {0.100f,0.050f,0.030f}}},
	{"brick", 0.60f, 0.10f, {{0.03f,0.04f,0.07f}, 0.05f, {0.015f,0.015f,0.015f}}},
	{"concrete", 0.60f, 0.10f, {{0.05f,0.07f,0.08f}, 0.05f, {0.015f,0.002f,0.001f}}},
	{"ceramic", 0.50f, 0.20f, {{0.01f,0.02f,0.02f}, 0.05f, {0.060f,0.044f,0.011f}}},
	{"gravel", 0.60f, 0.05f, {{0.60f,0.70f,0.80f}, 0.05f, {0.031f,0.012f,0.008f}}},
	{"carpet", 0.70f, 0.05f, {{0.24f,0.69f,0.73f}, 0.05f, {0.020f,0.005f,0.003f}}},
	{"glass", 0.40f, 0.30f, {{0.06f,0.03f,0.02f}, 0.05f, {0.060f,0.044f,0.011f}}},
	{"plaster", 0.50f, 0.10f, {{0.12f,0.06f,0.04f}, 0.05f, {0.056f,0.056f,0.004f}}},
	{"wood", 0.50f, 0.20f, {{0.11f,0.07f,0.06f}, 0.05f, {0.070f,0.014f,0.005f}}},
	{"metal", 0.40f, 0.30f, {{0.20f,0.07f,0.06f}, 0.05f, {0.200f,0.025f,0.010f}}},
	{"rock", 0.70f, 0.10f, {{0.13f,0.20f,0.24f}, 0.05f, {0.015f,0.002f,0.001f}}},
	{"sand", 0.60f, 0.00f, {{0.45f,0.65f,0.75f}, 0.90f, {0.010f,0.003f,0.002f}}},
	{"snow", 0.20f, 0.00f, {{0.45f,0.75f,0.90f}, 0.60f, {0.008f,0.003f,0.001f}}},
	{"soil", 0.60f, 0.05f, {{0.50f,0.60f,0.70f}, 0.80f, {0.012f,0.005f,0.002f}}},
	{"foliage", 0.50f, 0.05f, {{0.30f,0.50f,0.70f}, 0.85f, {0.050f,0.030f,0.020f}}},
	{"water", 0.05f, 0.00f, {{0.01f,0.01f,0.02f}, 0.10f, {0.001f,0.001f,0.001f}}},
	{"drywall", 0.50f, 0.10f, {{0.08f,0.06f,0.09f}, 0.05f, {0.120f,0.040f,0.020f}}},
	{"marble", 0.40f, 0.20f, {{0.01f,0.01f,0.02f}, 0.05f, {0.010f,0.002f,0.001f}}},
	{"asphalt", 0.70f, 0.10f, {{0.03f,0.04f,0.06f}, 0.10f, {0.010f,0.002f,0.001f}}},
	{"grass", 0.50f, 0.05f, {{0.20f,0.50f,0.65f}, 0.70f, {0.030f,0.010f,0.005f}}},
	{"fabric", 0.60f, 0.05f, {{0.30f,0.60f,0.65f}, 0.30f, {0.350f,0.250f,0.150f}}},
	{"cardboard", 0.50f, 0.10f, {{0.10f,0.15f,0.20f}, 0.10f, {0.300f,0.150f,0.080f}}},
	{"plastic", 0.40f, 0.30f, {{0.03f,0.05f,0.07f}, 0.05f, {0.100f,0.050f,0.020f}}},
	{"rubber", 0.90f, 0.60f, {{0.04f,0.08f,0.10f}, 0.05f, {0.050f,0.020f,0.010f}}},
	{"foam", 0.60f, 0.10f, {{0.30f,0.90f,0.95f}, 0.30f, {0.400f,0.200f,0.100f}}},
	{"ice", 0.05f, 0.10f, {{0.01f,0.02f,0.03f}, 0.05f, {0.020f,0.010f,0.005f}}},
};
static const nvgt_acoustic_material g_default_acoustic_material = g_physics_material_presets[0].acoustic; // Used for surfaces without a physics_material.
static unordered_map<string, Ref<nvgt_physics_material>>* g_physics_materials = nullptr; // Populated by jolt_ensure_init, as Jolt's allocator must be registered before materials can be created.
static void physics_material_registry_init() {
	if (g_physics_materials) return;
	g_physics_materials = new unordered_map<string, Ref<nvgt_physics_material>>();
	for (const auto& p : g_physics_material_presets) {
		nvgt_physics_material* m = new nvgt_physics_material(p.friction, p.restitution, p.name);
		m->acoustic = p.acoustic;
		(*g_physics_materials)[p.name] = m;
	}
}
#ifdef NVGT_LIBRARY
void library_reset_physics_materials() {
	if (!g_physics_materials) return;
	delete g_physics_materials; // Shapes keep a reference to what they use.
	g_physics_materials = nullptr;
	physics_material_registry_init();
}
#endif
static void physics_material_define_acoustics(const string& name, float abs_low, float abs_mid, float abs_high, float scattering, float trans_low, float trans_mid, float trans_high) {
	if (name.empty()) return;
	Ref<nvgt_physics_material>& m = (*g_physics_materials)[name];
	if (!m) m = new nvgt_physics_material(0.5f, 0.1f, name);
	m->acoustic = {{abs_low, abs_mid, abs_high}, scattering, {trans_low, trans_mid, trans_high}};
}

// -- Object layer definitions --
// Layer 0: non-moving (static/terrain). Layer 1: moving (dynamic/kinematic).
// Up to 32 custom layers are supported; by default only 0 and 1 are defined.
namespace JoltLayers {
	static constexpr ObjectLayer NON_MOVING = 0;
	static constexpr ObjectLayer MOVING = 1;
	static constexpr uint32_t NUM_LAYERS = 2;
}
namespace JoltBPLayers {
	static constexpr BroadPhaseLayer NON_MOVING(0);
	static constexpr BroadPhaseLayer MOVING(1);
	static constexpr uint32_t NUM_LAYERS = 2;
}

class JoltBPLayerInterface final : public BroadPhaseLayerInterface {
	BroadPhaseLayer mObjToBP[JoltLayers::NUM_LAYERS];
public:
	JoltBPLayerInterface() {
		mObjToBP[JoltLayers::NON_MOVING] = JoltBPLayers::NON_MOVING;
		mObjToBP[JoltLayers::MOVING] = JoltBPLayers::MOVING;
	}
	uint32_t GetNumBroadPhaseLayers() const override { return JoltBPLayers::NUM_LAYERS; }
	BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer inLayer) const override {
		return inLayer < JoltLayers::NUM_LAYERS ? mObjToBP[inLayer] : JoltBPLayers::MOVING;
	}
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	const char* GetBroadPhaseLayerName(BroadPhaseLayer inLayer) const override {
		return (BroadPhaseLayer::Type)inLayer == (BroadPhaseLayer::Type)JoltBPLayers::NON_MOVING ? "NON_MOVING" : "MOVING";
	}
#endif
};

class JoltObjVsBPFilter final : public ObjectVsBroadPhaseLayerFilter {
public:
	bool ShouldCollide(ObjectLayer inObj, BroadPhaseLayer inBP) const override {
		if (inObj == JoltLayers::NON_MOVING) return inBP == JoltBPLayers::MOVING;
		return true; // moving collides with everything
	}
};

class JoltObjLayerPairFilter final : public ObjectLayerPairFilter {
public:
	bool ShouldCollide(ObjectLayer inA, ObjectLayer inB) const override {
		if (inA == JoltLayers::NON_MOVING) return inB == JoltLayers::MOVING;
		return true;
	}
};

// -- AngelScript factory helpers --
template <class T>
void jolt_construct(void* mem) { new (mem) T(); }
template <class T, typename A1>
void jolt_construct1(void* mem, A1 a1) { new (mem) T(a1); }
template <class T, typename A1, typename A2>
void jolt_construct2(void* mem, A1 a1, A2 a2) { new (mem) T(a1, a2); }
template <class T>
void jolt_destruct(T* obj) { obj->~T(); }
template <class T>
void jolt_copy_construct(void* mem, const T& o) { new (mem) T(o); }

// Aligned heap allocation for any SIMD-aligned type (Vec3, AABox, …)
template<class T>
static inline void* scoped_alloc() { return JPH::AlignedAllocate(sizeof(T), alignof(T)); }

// new_vec3: the public factory used by subsystems and jolt.cpp internally
JPH::Vec3* new_vec3(float x, float y, float z) { return ::new (scoped_alloc<Vec3>()) Vec3(x, y, z); }
static Quat* new_quat(QuatArg q) { return ::new (scoped_alloc<Quat>()) Quat(q); }

// Template: call a const member function on SelfT returning RetT by value, heap-allocating the result.
// Usage: scoped_ret<RetT, SelfT, &SelfT::Method, ExtraArgTypes...>
template<typename RetT, typename SelfT, auto MemberFn, typename... Args>
static RetT* scoped_ret(const SelfT* self, Args... args) { return ::new (scoped_alloc<RetT>()) RetT((self->*MemberFn)(args...)); }

// -- physics_transform: simple 7-float POD struct avoiding SIMD alignment issues --
struct physics_transform {
	float px = 0, py = 0, pz = 0;
	float qx = 0, qy = 0, qz = 0, qw = 1;

	physics_transform() = default;
	physics_transform(Vec3Arg pos, QuatArg rot) : px(pos.GetX()), py(pos.GetY()), pz(pos.GetZ()), qx(rot.GetX()), qy(rot.GetY()), qz(rot.GetZ()), qw(rot.GetW()) {}
	Vec3 GetPosition() const { return Vec3(px, py, pz); }
	Quat GetRotation() const { return Quat(qx, qy, qz, qw); }
	void SetPosition(Vec3Arg p) { px = p.GetX(); py = p.GetY(); pz = p.GetZ(); }
	void SetRotation(QuatArg r) { qx = r.GetX(); qy = r.GetY(); qz = r.GetZ(); qw = r.GetW(); }
	bool operator==(const physics_transform& o) const { return px==o.px && py==o.py && pz==o.pz && qx==o.qx && qy==o.qy && qz==o.qz && qw==o.qw; }
};

static void physics_transform_construct(void* mem) { new (mem) physics_transform(); }
static void physics_transform_construct_pq(void* mem, const Vec3& pos, const Quat& rot) { new (mem) physics_transform(pos, rot); }
static void physics_transform_destruct(physics_transform* t) { t->~physics_transform(); }
static physics_transform& physics_transform_assign(physics_transform* t, const physics_transform& other) { return *t = other; }

static Vec3* physics_transform_get_position(const physics_transform& t) { return new_vec3(t.GetPosition()); }
static void physics_transform_set_position(physics_transform& t, const Vec3& p) { t.SetPosition(p); }
static Quat* physics_transform_get_rotation(const physics_transform& t) { return new_quat(t.GetRotation()); }
static void physics_transform_set_rotation(physics_transform& t, const Quat& r) { t.SetRotation(r); }

// -- jolt_shape_ref: ref-counted wrapper around a Jolt Shape --
struct jolt_shape_ref {
	RefConst<Shape> shape;
	int refcount = 1;
	explicit jolt_shape_ref(RefConst<Shape> s) : shape(move(s)) {}
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
};

static void jolt_exception(const string& message) {
	if (asIScriptContext* ctx = asGetActiveContext()) ctx->SetException(message.c_str());
}
static bool jolt_is_finite(Vec3Arg v) { return isfinite(v.GetX()) && isfinite(v.GetY()) && isfinite(v.GetZ()); }
// Jolt refuses sizes that are too small or negative, for which the functions below return null, but not those that are not a number or infinite.
static bool jolt_check_shape_size(std::initializer_list<float> sizes) {
	for (const float size : sizes) {
		if (isfinite(size)) continue;
		jolt_exception("a size of the shape is not a valid number");
		return false;
	}
	return true;
}
static jolt_shape_ref* jolt_shape_failed(const string& reason) {
	set_last_error(LAST_ERROR_INVALID_ARGUMENT, "the shape can't be created: " + reason);
	return nullptr;
}
static jolt_shape_ref* jolt_sphere_shape_create(float radius, nvgt_physics_material* mat) {
	if (!jolt_check_shape_size({radius})) return nullptr;
	SphereShapeSettings settings(radius);
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_box_shape_create(const Vec3& half_extents, float convex_radius, nvgt_physics_material* mat) {
	if (!jolt_check_shape_size({half_extents.GetX(), half_extents.GetY(), half_extents.GetZ()})) return nullptr;
	BoxShapeSettings settings(half_extents, convex_radius);
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_capsule_shape_create(float half_height, float radius, nvgt_physics_material* mat) {
	if (!jolt_check_shape_size({half_height, radius})) return nullptr;
	CapsuleShapeSettings settings(half_height, radius);
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_cylinder_shape_create(float half_height, float radius, float convex_radius, nvgt_physics_material* mat) {
	if (!jolt_check_shape_size({half_height, radius})) return nullptr;
	CylinderShapeSettings settings(half_height, radius, convex_radius);
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	return new jolt_shape_ref(result.Get());
}
// Jolt substitutes a simpler shape for degenerate tapered shapes (a sphere when one end of a tapered capsule swallows the other, a plain cylinder when a tapered cylinder's radii are equal), so these return null in that case to guarantee that a typed shape handle always refers to the shape class its accessors cast to.
static jolt_shape_ref* jolt_tapered_capsule_shape_create(float half_height, float top_radius, float bottom_radius, nvgt_physics_material* mat) {
	if (!jolt_check_shape_size({half_height, top_radius, bottom_radius})) return nullptr;
	TaperedCapsuleShapeSettings settings(half_height, top_radius, bottom_radius);
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	if (result.Get()->GetSubType() != EShapeSubType::TaperedCapsule) return jolt_shape_failed("one end contains the other");
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_tapered_cylinder_shape_create(float half_height, float top_radius, float bottom_radius, float convex_radius, nvgt_physics_material* mat) {
	if (!jolt_check_shape_size({half_height, top_radius, bottom_radius})) return nullptr;
	TaperedCylinderShapeSettings settings(half_height, top_radius, bottom_radius, convex_radius);
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	if (result.Get()->GetSubType() != EShapeSubType::TaperedCylinder) return jolt_shape_failed("both ends have the same radius");
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_plane_shape_create(const Plane& plane, float half_extent, nvgt_physics_material* mat) {
	if (!jolt_is_finite(plane.GetNormal()) || !isfinite(plane.GetConstant())) {
		jolt_exception("the plane is not valid");
		return nullptr;
	}
	if (!(half_extent > 0.0f)) return jolt_shape_failed("half_extent must be greater than 0");
	PlaneShapeSettings settings(plane, mat, half_extent);
	auto result = settings.Create();
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	return new jolt_shape_ref(result.Get());
}
static bool jolt_is_in_range(Vec3Arg v, float limit) { return jolt_is_finite(v) && v.Abs().ReduceMax() <= limit; }
static constexpr float MAX_SHAPE_COORDINATE = 60000.0f; // Jolt stores the bounds of the parts of meshes and compounds as 16 bit floats, which end at 65504.
// Reads the materials given for the parts of a shape and which of them each part has. Returns false after setting an exception if they can't be used.
static bool jolt_read_materials(CScriptArray* materials, CScriptArray* indices, uint64_t num_parts, uint32_t max_materials, const char* part_name, PhysicsMaterialList& out_materials, vector<uint8_t>& out_indices) {
	const uint32_t num_materials = materials ? materials->GetSize() : 0;
	if (num_materials > max_materials) {
		jolt_exception("a shape of this kind can have at most " + to_string(max_materials) + " materials");
		return false;
	}
	for (uint32_t i = 0; i < num_materials; i++) {
		const PhysicsMaterial* m = *static_cast<nvgt_physics_material**>(materials->At(i));
		out_materials.push_back(m ? m : PhysicsMaterial::sDefault.GetPtr());
	}
	if (!indices) {
		if (num_materials < 2) return true;
		jolt_exception(string("material_indices must be given when there is more than one material, to tell which one each ") + part_name + " has");
		return false;
	}
	if (!num_materials || indices->GetSize() != num_parts) {
		jolt_exception(num_materials ? "material_indices must have " + to_string(num_parts) + " items, one for each " + part_name + ", but has " + to_string(indices->GetSize()) : string("material_indices needs materials"));
		return false;
	}
	out_indices.resize(num_parts);
	for (uint32_t i = 0; i < indices->GetSize(); i++) {
		const uint32_t index = *static_cast<uint32_t*>(indices->At(i));
		if (index >= num_materials) {
			jolt_exception("item " + to_string(i) + " of material_indices is " + to_string(index) + ", but there are only " + to_string(num_materials) + " materials");
			return false;
		}
		out_indices[i] = (uint8_t)index;
	}
	return true;
}
static jolt_shape_ref* jolt_convex_hull_shape_create(CScriptArray* points, float convex_radius, nvgt_physics_material* mat) {
	const uint32_t num_points = points ? points->GetSize() : 0;
	if (num_points < 4) {
		jolt_exception("a convex hull needs at least 4 points, but " + to_string(num_points) + " were given");
		return nullptr;
	}
	if (!(convex_radius >= 0.0f) || !isfinite(convex_radius)) {
		jolt_exception("the convex radius must be a number that is not negative");
		return nullptr;
	}
	ConvexHullShapeSettings settings;
	settings.mPoints.reserve(num_points);
	for (uint32_t i = 0; i < num_points; i++) {
		const Vec3& p = *static_cast<Vec3*>(points->At(i));
		if (!jolt_is_in_range(p, MAX_SHAPE_COORDINATE)) {
			jolt_exception("point " + to_string(i) + " is not a number or too far from the origin");
			return nullptr;
		}
		settings.mPoints.push_back(p);
	}
	settings.mMaxConvexRadius = convex_radius;
	if (mat) settings.mMaterial = mat;
	auto result = settings.Create();
	if (result.HasError()) {
		jolt_exception(result.GetError().c_str());
		return nullptr;
	}
	if (!(result.Get()->GetVolume() > 0.0f)) { // Jolt accepts a flat hull, which would have no mass.
		jolt_exception("the points of a convex hull must not all lie in a plane");
		return nullptr;
	}
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_mesh_shape_create(CScriptArray* vertices, CScriptArray* indices, CScriptArray* materials, CScriptArray* material_indices) {
	const uint32_t num_vertices = vertices ? vertices->GetSize() : 0, num_indices = indices ? indices->GetSize() : 0;
	if (!num_vertices || !num_indices || num_indices % 3) {
		jolt_exception(num_vertices && num_indices ? "a mesh needs 3 indices for each triangle, but the number of indices is " + to_string(num_indices) : string("a mesh needs vertices and indices"));
		return nullptr;
	}
	PhysicsMaterialList material_list;
	vector<uint8_t> triangle_materials;
	if (!jolt_read_materials(materials, material_indices, num_indices / 3, 32, "triangle", material_list, triangle_materials)) return nullptr;
	VertexList vertex_list;
	vertex_list.reserve(num_vertices);
	for (uint32_t i = 0; i < num_vertices; i++) {
		const Vec3& v = *static_cast<Vec3*>(vertices->At(i));
		if (!jolt_is_in_range(v, MAX_SHAPE_COORDINATE)) {
			jolt_exception("vertex " + to_string(i) + " is not a number or too far from the origin");
			return nullptr;
		}
		vertex_list.push_back(Float3(v.GetX(), v.GetY(), v.GetZ()));
	}
	IndexedTriangleList triangle_list;
	triangle_list.reserve(num_indices / 3);
	for (uint32_t i = 0; i < num_indices; i += 3) {
		uint32_t corners[3];
		for (uint32_t j = 0; j < 3; j++) {
			corners[j] = *static_cast<uint32_t*>(indices->At(i + j));
			if (corners[j] >= num_vertices) {
				jolt_exception("index " + to_string(i + j) + " is " + to_string(corners[j]) + ", but there are only " + to_string(num_vertices) + " vertices");
				return nullptr;
			}
		}
		triangle_list.push_back(IndexedTriangle(corners[0], corners[1], corners[2], triangle_materials.empty() ? 0 : triangle_materials[i / 3]));
	}
	MeshShapeSettings settings(std::move(vertex_list), std::move(triangle_list), std::move(material_list)); // This leaves out triangles without a surface and duplicates.
	if (settings.mIndexedTriangles.empty()) {
		jolt_exception("no triangle of the mesh has a surface");
		return nullptr;
	}
	auto result = settings.Create();
	if (result.HasError()) {
		jolt_exception(result.GetError().c_str());
		return nullptr;
	}
	return new jolt_shape_ref(result.Get());
}
// Jolt's height fields have their heights along the y axis and their rows along the z axis, so they are turned by 90 degrees around the x axis to stand in NVGT's z up world. That makes the rows run backwards, which is why they are stored in the reverse order. Jolt also only knows squares with an even number of samples, so the rest is filled with holes.
static const float HEIGHT_FIELD_HOLE = HeightFieldShapeConstants::cNoCollisionValue;
static constexpr float MAX_HEIGHT_FIELD_COORDINATE = 1000000.0f;
static constexpr uint32_t MAX_HEIGHT_FIELD_SAMPLES = 4096;
static jolt_shape_ref* jolt_height_field_shape_create(CScriptArray* heights, uint32_t columns, uint32_t rows, float spacing, const Vec3& offset, CScriptArray* materials, CScriptArray* material_indices) {
	if (columns < 2 || rows < 2 || columns > MAX_HEIGHT_FIELD_SAMPLES || rows > MAX_HEIGHT_FIELD_SAMPLES) {
		jolt_exception("the columns and rows of a height field must be between 2 and " + to_string(MAX_HEIGHT_FIELD_SAMPLES));
		return nullptr;
	}
	if (!heights || heights->GetSize() != columns * rows) {
		jolt_exception("a height field with " + to_string(columns) + " columns and " + to_string(rows) + " rows needs " + to_string(columns * rows) + " heights, but " + to_string(heights ? heights->GetSize() : 0) + " were given");
		return nullptr;
	}
	if (!(spacing >= 0.001f) || !(spacing * max(columns, rows) <= MAX_HEIGHT_FIELD_COORDINATE) || !jolt_is_in_range(offset, MAX_HEIGHT_FIELD_COORDINATE)) {
		jolt_exception("the spacing or offset of the height field is not valid");
		return nullptr;
	}
	PhysicsMaterialList material_list;
	vector<uint8_t> cell_materials;
	if (!jolt_read_materials(materials, material_indices, (uint64_t)(columns - 1) * (rows - 1), 256, "cell", material_list, cell_materials)) return nullptr;
	const uint32_t size = (max(columns, max(rows, 4u)) + 1) & ~1u;
	HeightFieldShapeSettings settings;
	settings.mHeightSamples.resize(size * size, HEIGHT_FIELD_HOLE);
	bool has_height = false;
	for (uint32_t y = 0; y < rows; y++) {
		for (uint32_t x = 0; x < columns; x++) {
			const float h = *static_cast<float*>(heights->At(y * columns + x));
			if (h == HEIGHT_FIELD_HOLE) continue;
			if (!(fabs(h) <= MAX_HEIGHT_FIELD_COORDINATE)) {
				jolt_exception("height " + to_string(y * columns + x) + " is not a number or too large");
				return nullptr;
			}
			settings.mHeightSamples[(size - 1 - y) * size + x] = h;
			has_height = true;
		}
	}
	if (!has_height) {
		jolt_exception("the height field consists of nothing but holes");
		return nullptr;
	}
	settings.mSampleCount = size;
	settings.mBitsPerSample = HeightFieldShapeConstants::cMaxBitsPerSample;
	settings.mScale = Vec3(spacing, 1.0f, spacing);
	settings.mOffset = Vec3(offset.GetX(), offset.GetZ(), -offset.GetY() - (size - 1) * spacing);
	settings.mMaterials = std::move(material_list);
	if (!settings.mMaterials.empty()) {
		settings.mMaterialIndices.resize((size - 1) * (size - 1), 0);
		if (!cell_materials.empty()) {
			for (uint32_t y = 0; y < rows - 1; y++) {
				for (uint32_t x = 0; x < columns - 1; x++) settings.mMaterialIndices[(size - 2 - y) * (size - 1) + x] = cell_materials[y * (columns - 1) + x];
			}
		}
	}
	auto result = settings.Create();
	if (result.HasError()) {
		jolt_exception(result.GetError().c_str());
		return nullptr;
	}
	result.Get()->SetUserData((uint64_t)rows << 32 | columns); // The size without the holes added above.
	return new jolt_shape_ref(new RotatedTranslatedShape(Vec3::sZero(), Quat(sqrt(0.5f), 0.0f, 0.0f, sqrt(0.5f)), result.Get()));
}
// The height field in a shape made by the function above, or null for any other shape.
static const HeightFieldShape* jolt_get_height_field(const Shape* shape) {
	if (shape->GetSubType() != EShapeSubType::RotatedTranslated) return nullptr;
	const Shape* inner = static_cast<const RotatedTranslatedShape*>(shape)->GetInnerShape();
	return inner->GetSubType() == EShapeSubType::HeightField ? static_cast<const HeightFieldShape*>(inner) : nullptr;
}
static jolt_shape_ref* jolt_compound_shape_create(CScriptArray* shapes, const vector<physics_transform>& transforms) {
	if (!shapes || !shapes->GetSize() || transforms.size() != shapes->GetSize()) {
		jolt_exception(shapes && shapes->GetSize() ? "there must be a position for each of the " + to_string(shapes->GetSize()) + " shapes of a compound, but there are " + to_string(transforms.size()) : string("a compound needs shapes"));
		return nullptr;
	}
	StaticCompoundShapeSettings settings;
	for (uint32_t i = 0; i < shapes->GetSize(); i++) {
		const jolt_shape_ref* part = *static_cast<jolt_shape_ref**>(shapes->At(i));
		if (!part) {
			jolt_exception("shape " + to_string(i) + " of the compound is null");
			return nullptr;
		}
		const Vec3 position = transforms[i].GetPosition();
		const Quat rotation = transforms[i].GetRotation();
		if (!jolt_is_in_range(position, MAX_SHAPE_COORDINATE) || !isfinite(rotation.LengthSq()) || rotation.LengthSq() < 1.0e-6f) {
			jolt_exception("the position or rotation of shape " + to_string(i) + " of the compound is not valid");
			return nullptr;
		}
		settings.AddShape(position, rotation.Normalized(), part->shape.GetPtr());
	}
	ShapeSettings::ShapeResult result;
	if (settings.mSubShapes.size() > 1) result = settings.Create();
	else { // Jolt would return something other than a compound for a single shape.
		MutableCompoundShapeSettings single;
		single.mSubShapes = settings.mSubShapes;
		result = single.Create();
	}
	if (result.HasError()) {
		jolt_exception(result.GetError().c_str());
		return nullptr;
	}
	return new jolt_shape_ref(result.Get());
}
static jolt_shape_ref* jolt_compound_shape_create_positions(CScriptArray* shapes, CScriptArray* positions) {
	vector<physics_transform> transforms(positions ? positions->GetSize() : 0);
	for (uint32_t i = 0; i < transforms.size(); i++) transforms[i].SetPosition(*static_cast<Vec3*>(positions->At(i)));
	return jolt_compound_shape_create(shapes, transforms);
}
static jolt_shape_ref* jolt_compound_shape_create_transforms(CScriptArray* shapes, CScriptArray* transforms) {
	vector<physics_transform> copy(transforms ? transforms->GetSize() : 0);
	for (uint32_t i = 0; i < copy.size(); i++) copy[i] = *static_cast<physics_transform*>(transforms->At(i));
	return jolt_compound_shape_create(shapes, copy);
}
static uint8_t jolt_shape_get_type(const jolt_shape_ref& s) { return (uint8_t)(jolt_get_height_field(s.shape) ? EShapeType::HeightField : s.shape->GetType()); }
static uint8_t jolt_shape_get_sub_type(const jolt_shape_ref& s) { return (uint8_t)(jolt_get_height_field(s.shape) ? EShapeSubType::HeightField : s.shape->GetSubType()); }
// The material a body gets its friction and restitution from, which for shapes with several is the first.
static const PhysicsMaterial* jolt_shape_first_material(const Shape* shape) {
	switch (shape->GetType()) {
		case EShapeType::Mesh:
		case EShapeType::HeightField: {
			const PhysicsMaterialList& materials = shape->GetType() == EShapeType::Mesh ? static_cast<const MeshShape*>(shape)->GetMaterialList() : static_cast<const HeightFieldShape*>(shape)->GetMaterialList();
			return materials.empty() ? PhysicsMaterial::sDefault.GetPtr() : materials[0].GetPtr();
		}
		case EShapeType::Compound: return jolt_shape_first_material(static_cast<const CompoundShape*>(shape)->GetSubShape(0).mShape);
		case EShapeType::Decorated: return jolt_shape_first_material(static_cast<const DecoratedShape*>(shape)->GetInnerShape());
		case EShapeType::SoftBody: return PhysicsMaterial::sDefault.GetPtr(); // Jolt would look for the face that an empty id stands for.
		default: return shape->GetMaterial(SubShapeID());
	}
}
static AABox jolt_shape_bounds(const jolt_shape_ref& s) {
	if (s.shape->GetSubType() == EShapeSubType::Scaled) {
		const ScaledShape* scaled = static_cast<const ScaledShape*>(s.shape.GetPtr());
		if (jolt_get_height_field(scaled->GetInnerShape())) return jolt_shape_bounds(jolt_shape_ref(const_cast<Shape*>(scaled->GetInnerShape()))).Scaled(scaled->GetScale());
	}
	AABox bounds = s.shape->GetLocalBounds();
	bounds.Translate(s.shape->GetCenterOfMass()); // Jolt's are around the center of mass.
	if (const HeightFieldShape* field = jolt_get_height_field(s.shape)) { // Without the holes that were added to make it square.
		const uint64_t dimensions = field->GetUserData();
		const Vec3 size = bounds.GetSize() / float(field->GetSampleCount() - 1);
		bounds.mMax.SetX(bounds.mMin.GetX() + size.GetX() * float(uint32_t(dimensions) - 1));
		bounds.mMax.SetY(bounds.mMin.GetY() + size.GetY() * float(uint32_t(dimensions >> 32) - 1));
	}
	return bounds;
}
static AABox* jolt_shape_get_local_bounds(const jolt_shape_ref& s) { return ::new (scoped_alloc<AABox>()) AABox(jolt_shape_bounds(s)); }
static float jolt_shape_get_volume(const jolt_shape_ref& s) { return s.shape->GetVolume(); }
static bool jolt_shape_get_must_be_static(const jolt_shape_ref& s) { return s.shape->MustBeStatic(); }
static Vec3* jolt_shape_get_center_of_mass(const jolt_shape_ref& s) { return new_vec3(s.shape->GetCenterOfMass()); }
static float jolt_shape_get_inner_radius(const jolt_shape_ref& s) { return s.shape->GetInnerRadius(); }
static float jolt_shape_get_mass(const jolt_shape_ref& s) { return s.shape->GetMassProperties().mMass; }
static nvgt_physics_material* jolt_shape_get_material(const jolt_shape_ref& s) { // Only valid for shapes with a single material such as convex and plane shapes, which is why it's only registered on those.
	auto* mat = const_cast<nvgt_physics_material*>(dynamic_cast<const nvgt_physics_material*>(s.shape->GetMaterial(SubShapeID())));
	if (mat) mat->AddRef();
	return mat;
}
// Jolt's shape queries take points relative to the center of mass, whereas scripts think of a shape in the space it was created in, so the center of mass is subtracted first.
static bool jolt_shape_contains_point(const jolt_shape_ref& s, const Vec3& point) {
	AnyHitCollisionCollector<CollidePointCollector> collector;
	s.shape->CollidePoint(point - s.shape->GetCenterOfMass(), SubShapeIDCreator(), collector);
	return collector.HadHit();
}
static bool jolt_shape_cast_ray(const jolt_shape_ref& s, const Vec3& origin, const Vec3& direction, float& out_fraction) {
	RayCastResult result;
	if (!s.shape->CastRay(RayCast(origin - s.shape->GetCenterOfMass(), direction), SubShapeIDCreator(), result)) return false;
	out_fraction = result.mFraction;
	return true;
}
// Finds the point of a shape closest to a point outside it, both relative to the shape's center of mass. Convex shapes, including scaled ones, are solved exactly with GJK and planes by projection, while false is returned for meshes, height fields and compounds.
static bool jolt_closest_point_on_surface(const Shape* shape, Vec3Arg scale, Vec3Arg point, Vec3& out_closest) {
	if (shape->GetType() == EShapeType::Convex) {
		ConvexShape::SupportBuffer buffer;
		const ConvexShape::Support* support = static_cast<const ConvexShape*>(shape)->GetSupportFunction(ConvexShape::ESupportMode::IncludeConvexRadius, buffer, scale);
		GJKClosestPoint gjk;
		Vec3 v = Vec3::sAxisX(), on_shape, on_point;
		gjk.GetClosestPoints(*support, PointConvexSupport {point}, 1.0e-4f, FLT_MAX, v, on_shape, on_point);
		out_closest = on_shape;
		return true;
	}
	if (shape->GetSubType() == EShapeSubType::Scaled) {
		const ScaledShape* scaled = static_cast<const ScaledShape*>(shape);
		return jolt_closest_point_on_surface(scaled->GetInnerShape(), scale * scaled->GetScale(), point, out_closest);
	}
	if (shape->GetSubType() == EShapeSubType::Plane) {
		out_closest = static_cast<const PlaneShape*>(shape)->GetPlane().Scaled(scale).ProjectPointOnPlane(point);
		return true;
	}
	return false;
}
// The point of a shape closest to a point relative to its center of mass, which is the point itself when it is inside the shape.
static Vec3 jolt_closest_point(const Shape* shape, Vec3Arg point, bool has_inside = true) {
	AnyHitCollisionCollector<CollidePointCollector> inside;
	if (has_inside) shape->CollidePoint(point, SubShapeIDCreator(), inside);
	if (inside.HadHit()) return point;
	Vec3 closest;
	if (jolt_closest_point_on_surface(shape, Vec3::sOne(), point, closest)) return closest;
	// Other shapes are approximated by colliding a tiny sphere at the point with a separation distance that reaches the shape, for which Jolt reports points that are nearly the closest.
	static const RefConst<Shape> probe = new SphereShape(0.001f);
	CollideShapeSettings settings;
	settings.mBackFaceMode = EBackFaceMode::CollideWithBackFaces; // For points behind the triangles of a mesh or below a height field.
	settings.mMaxSeparationDistance = point.Length() + shape->GetLocalBounds().GetExtent().Length();
	ClosestHitCollisionCollector<CollideShapeCollector> hit;
	CollisionDispatch::sCollideShapeVsShape(probe, shape, Vec3::sOne(), Vec3::sOne(), Mat44::sTranslation(point), Mat44::sIdentity(), SubShapeIDCreator(), SubShapeIDCreator(), settings, hit);
	return hit.HadHit() ? hit.mHit.mContactPointOn2 : point;
}
static Vec3* jolt_shape_closest_point(const jolt_shape_ref& s, const Vec3& point) { Vec3 center_of_mass = s.shape->GetCenterOfMass(); return new_vec3(jolt_closest_point(s.shape, point - center_of_mass) + center_of_mass); }
static bool jolt_shape_is_valid_scale(const jolt_shape_ref& s, const Vec3& scale) { return s.shape->IsValidScale(scale); }
static Vec3* jolt_shape_make_scale_valid(const jolt_shape_ref& s, const Vec3& scale) { return new_vec3(s.shape->MakeScaleValid(scale)); }
static jolt_shape_ref* jolt_shape_scaled(const jolt_shape_ref& s, const Vec3& scale) {
	if (!jolt_is_finite(scale) || ScaleHelpers::IsZeroScale(scale)) return jolt_shape_failed("the scale must not be 0 or invalid"); // Jolt would make a shape whose bounds are not a number.
	auto result = s.shape->ScaleShape(scale);
	if (result.HasError()) return jolt_shape_failed(result.GetError().c_str());
	return new jolt_shape_ref(result.Get());
}

// -- Shape hierarchy cast helpers (all backed by jolt_shape_ref*; AS sees different types) --
// Explicit downcasts (may return null)
static jolt_shape_ref* jolt_shape_to_convex(jolt_shape_ref* s) {
	if (!s || s->shape->GetType() != EShapeType::Convex) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_sphere(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::Sphere) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_box(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::Box) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_capsule(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::Capsule) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_cylinder(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::Cylinder) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_tapered_capsule(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::TaperedCapsule) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_tapered_cylinder(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::TaperedCylinder) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_convex_to_convex_hull(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::ConvexHull) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_shape_to_plane(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::Plane) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_shape_to_mesh(jolt_shape_ref* s) {
	if (!s || s->shape->GetSubType() != EShapeSubType::Mesh) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_shape_to_height_field(jolt_shape_ref* s) {
	if (!s || !jolt_get_height_field(s->shape)) return nullptr;
	s->AddRef(); return s;
}
static jolt_shape_ref* jolt_shape_to_compound(jolt_shape_ref* s) {
	if (!s || s->shape->GetType() != EShapeType::Compound) return nullptr;
	s->AddRef(); return s;
}
// Implicit upcasts (always succeed)
static jolt_shape_ref* jolt_shape_ref_upcast(jolt_shape_ref* s) { if (s) s->AddRef(); return s; }

// -- ConvexShape accessors --
static float jolt_convex_shape_get_density(const jolt_shape_ref* s) { return static_cast<const ConvexShape*>(s->shape.GetPtr())->GetDensity(); }
static void jolt_convex_shape_set_density(jolt_shape_ref* s, float density) { const_cast<ConvexShape*>(static_cast<const ConvexShape*>(s->shape.GetPtr()))->SetDensity(density); }

// -- SphereShape specific --
static float jolt_sphere_shape_get_radius(const jolt_shape_ref* s) { return static_cast<const SphereShape*>(s->shape.GetPtr())->GetRadius(); }

// -- BoxShape specific --
static Vec3* jolt_box_shape_get_half_extent(const jolt_shape_ref* s) { return new_vec3(static_cast<const BoxShape*>(s->shape.GetPtr())->GetHalfExtent()); }
static float jolt_box_shape_get_convex_radius(const jolt_shape_ref* s) { return static_cast<const BoxShape*>(s->shape.GetPtr())->GetConvexRadius(); }

// -- CapsuleShape specific. For a half height of 0 Jolt makes a sphere instead --
static float jolt_capsule_shape_get_half_height(const jolt_shape_ref* s) { return s->shape->GetSubType() == EShapeSubType::Sphere ? 0.0f : static_cast<const CapsuleShape*>(s->shape.GetPtr())->GetHalfHeightOfCylinder(); }
static float jolt_capsule_shape_get_radius(const jolt_shape_ref* s) { return s->shape->GetSubType() == EShapeSubType::Sphere ? static_cast<const SphereShape*>(s->shape.GetPtr())->GetRadius() : static_cast<const CapsuleShape*>(s->shape.GetPtr())->GetRadius(); }

// -- CylinderShape specific --
static float jolt_cylinder_shape_get_half_height(const jolt_shape_ref* s) { return static_cast<const CylinderShape*>(s->shape.GetPtr())->GetHalfHeight(); }
static float jolt_cylinder_shape_get_radius(const jolt_shape_ref* s) { return static_cast<const CylinderShape*>(s->shape.GetPtr())->GetRadius(); }
static float jolt_cylinder_shape_get_convex_radius(const jolt_shape_ref* s) { return static_cast<const CylinderShape*>(s->shape.GetPtr())->GetConvexRadius(); }

// -- TaperedCapsuleShape specific --
static float jolt_tapered_capsule_shape_get_half_height(const jolt_shape_ref* s) { return static_cast<const TaperedCapsuleShape*>(s->shape.GetPtr())->GetHalfHeight(); }
static float jolt_tapered_capsule_shape_get_top_radius(const jolt_shape_ref* s) { return static_cast<const TaperedCapsuleShape*>(s->shape.GetPtr())->GetTopRadius(); }
static float jolt_tapered_capsule_shape_get_bottom_radius(const jolt_shape_ref* s) { return static_cast<const TaperedCapsuleShape*>(s->shape.GetPtr())->GetBottomRadius(); }

// -- TaperedCylinderShape specific --
static float jolt_tapered_cylinder_shape_get_half_height(const jolt_shape_ref* s) { return static_cast<const TaperedCylinderShape*>(s->shape.GetPtr())->GetHalfHeight(); }
static float jolt_tapered_cylinder_shape_get_top_radius(const jolt_shape_ref* s) { return static_cast<const TaperedCylinderShape*>(s->shape.GetPtr())->GetTopRadius(); }
static float jolt_tapered_cylinder_shape_get_bottom_radius(const jolt_shape_ref* s) { return static_cast<const TaperedCylinderShape*>(s->shape.GetPtr())->GetBottomRadius(); }
static float jolt_tapered_cylinder_shape_get_convex_radius(const jolt_shape_ref* s) { return static_cast<const TaperedCylinderShape*>(s->shape.GetPtr())->GetConvexRadius(); }

// -- ConvexHullShape specific --
static uint32_t jolt_convex_hull_shape_get_num_points(const jolt_shape_ref* s) { return static_cast<const ConvexHullShape*>(s->shape.GetPtr())->GetNumPoints(); }
static uint32_t jolt_convex_hull_shape_get_num_faces(const jolt_shape_ref* s) { return static_cast<const ConvexHullShape*>(s->shape.GetPtr())->GetNumFaces(); }
static float jolt_convex_hull_shape_get_convex_radius(const jolt_shape_ref* s) { return static_cast<const ConvexHullShape*>(s->shape.GetPtr())->GetConvexRadius(); }
static Vec3* jolt_convex_hull_shape_get_point(const jolt_shape_ref* s, uint32_t index) {
	const ConvexHullShape* hull = static_cast<const ConvexHullShape*>(s->shape.GetPtr());
	if (index < hull->GetNumPoints()) return new_vec3(hull->GetPoint(index) + hull->GetCenterOfMass());
	jolt_exception("Index out of bounds");
	return nullptr;
}

// -- PlaneShape specific --
static Plane* new_plane(const Plane& p) { return ::new (scoped_alloc<Plane>()) Plane(p); }
static Plane* jolt_plane_shape_get_plane(const jolt_shape_ref* s) { return new_plane(static_cast<const PlaneShape*>(s->shape.GetPtr())->GetPlane()); }
static float jolt_plane_shape_get_half_extent(const jolt_shape_ref* s) { return static_cast<const PlaneShape*>(s->shape.GetPtr())->GetHalfExtent(); }

// -- MeshShape specific --
static uint32_t jolt_mesh_shape_get_num_triangles(const jolt_shape_ref* s) { return s->shape->GetStats().mNumTriangles; }

// -- HeightFieldShape specific --
static uint32_t jolt_height_field_shape_get_columns(const jolt_shape_ref* s) { return (uint32_t)jolt_get_height_field(s->shape)->GetUserData(); }
static uint32_t jolt_height_field_shape_get_rows(const jolt_shape_ref* s) { return (uint32_t)(jolt_get_height_field(s->shape)->GetUserData() >> 32); }
static bool jolt_height_field_project(const jolt_shape_ref* s, float x, float y, Vec3& out_position, SubShapeID& out_part) {
	const AABox bounds = jolt_shape_bounds(*s);
	const float margin = bounds.GetSize().GetX() / float(jolt_height_field_shape_get_columns(s) - 1) * 0.001f; // Jolt finds nothing right on some of the edges.
	if (!(x >= bounds.mMin.GetX() - margin && x <= bounds.mMax.GetX() + margin && y >= bounds.mMin.GetY() - margin && y <= bounds.mMax.GetY() + margin)) return false;
	x = Clamp(x, bounds.mMin.GetX() + margin, bounds.mMax.GetX() - margin);
	y = Clamp(y, bounds.mMin.GetY() + margin, bounds.mMax.GetY() - margin);
	return jolt_get_height_field(s->shape)->ProjectOntoSurface(Vec3(x, 0.0f, -y), out_position, out_part);
}
static bool jolt_height_field_shape_get_height(const jolt_shape_ref* s, float x, float y, float& out_height) {
	Vec3 position;
	SubShapeID part;
	if (!jolt_height_field_project(s, x, y, position, part)) return false;
	out_height = position.GetY();
	return true;
}
static nvgt_physics_material* jolt_height_field_shape_get_material(const jolt_shape_ref* s, float x, float y) {
	Vec3 position;
	SubShapeID part;
	if (!jolt_height_field_project(s, x, y, position, part)) return nullptr;
	const PhysicsMaterial* m = jolt_get_height_field(s->shape)->GetMaterial(part);
	if (!m || m == PhysicsMaterial::sDefault.GetPtr()) return nullptr;
	nvgt_physics_material* material = const_cast<nvgt_physics_material*>(static_cast<const nvgt_physics_material*>(m));
	material->AddRef();
	return material;
}

// -- CompoundShape specific --
static uint32_t jolt_compound_shape_get_num_shapes(const jolt_shape_ref* s) { return static_cast<const CompoundShape*>(s->shape.GetPtr())->GetNumSubShapes(); }
static const CompoundShape::SubShape* jolt_compound_shape_get_part(const jolt_shape_ref* s, uint32_t index) {
	const CompoundShape* compound = static_cast<const CompoundShape*>(s->shape.GetPtr());
	if (index < compound->GetNumSubShapes()) return &compound->GetSubShape(index);
	jolt_exception("Index out of bounds");
	return nullptr;
}
static jolt_shape_ref* jolt_compound_shape_get_shape(const jolt_shape_ref* s, uint32_t index) {
	const CompoundShape::SubShape* part = jolt_compound_shape_get_part(s, index);
	return part ? new jolt_shape_ref(part->mShape) : nullptr;
}
static physics_transform jolt_compound_shape_get_transform(const jolt_shape_ref* s, uint32_t index) {
	const CompoundShape::SubShape* part = jolt_compound_shape_get_part(s, index);
	if (!part) return physics_transform();
	const Quat rotation = part->GetRotation();
	return physics_transform(s->shape->GetCenterOfMass() + part->GetPositionCOM() - rotation * part->mShape->GetCenterOfMass(), rotation);
}

// -- Vec3 (vector) factory/release/assign for scoped reference type --
static Vec3* vec3_factory_default() { return new_vec3(0.0f, 0.0f, 0.0f); }
static Vec3* vec3_factory_xyz(float x, float y, float z) { return new_vec3(x, y, z); }
static Vec3* vec3_factory_copy(const Vec3& o) { return new_vec3(o); }
static void vec3_release(Vec3* v) { v->~Vec3(); JPH::AlignedFree(v); }
static Vec3& vec3_opAssign(Vec3& self, const Vec3& other) { self = other; return self; }
static bool vec3_check_index(uint32_t i) {
	if (i < 3) return true;
	if (asIScriptContext* ctx = asGetActiveContext()) ctx->SetException("Index out of bounds");
	return false;
}
static float vec3_get_index(const Vec3& self, uint32_t i) { return vec3_check_index(i) ? self[i] : 0; }
static void vec3_set_index(Vec3& self, uint32_t i, float v) { if (vec3_check_index(i)) self.SetComponent(i, v); }
static float vec3_dot(const Vec3& self, const Vec3& other) { return self.Dot(other); }
static Vec3& vec3_add_assign(Vec3& self, const Vec3& other) { return self += other; }
static Vec3& vec3_sub_assign(Vec3& self, const Vec3& other) { return self -= other; }
static Vec3& vec3_mul_assign(Vec3& self, float s) { return self *= s; }
static Vec3& vec3_div_assign(Vec3& self, float s) { return self /= s; }
static bool vec3_equals(const Vec3& self, const Vec3& other) { return self == other; }
static Vec3* vec3_opAdd(const Vec3& self, const Vec3& other) { return new_vec3(self + other); }
static Vec3* vec3_opSub(const Vec3& self, const Vec3& other) { return new_vec3(self - other); }
static Vec3* vec3_opMul_v(const Vec3& self, const Vec3& other) { return new_vec3(self * other); }
static Vec3* vec3_opMul_f(const Vec3& self, float s) { return new_vec3(self * s); }
static Vec3* vec3_opDiv_f(const Vec3& self, float s) { return new_vec3(self / s); }
static Vec3* vec3_opNeg(const Vec3& self) { return new_vec3(-self); }
static Vec3* vec3_cross(const Vec3& self, const Vec3& other) { return new_vec3(self.Cross(other)); }
static Vec3* vec3_opDiv_v(const Vec3& self, const Vec3& other) { return new_vec3(self / other); }
static void vec3_normalize(Vec3& self) { float len = self.Length(); if (len > FLT_EPSILON) self /= len; } // Like the reactphysics3d vector this replaced, a zero length vector is left unchanged rather than turned into NaN.
static void vec3_set_to_zero(Vec3& self) { self = Vec3::sZero(); }
static bool vec3_is_zero(const Vec3& self) { return self.LengthSq() < FLT_EPSILON; }
static bool vec3_is_unit(const Vec3& self) { return std::abs(self.LengthSq() - 1.0f) < FLT_EPSILON; }
static bool vec3_is_finite(const Vec3& self) { return std::isfinite(self.GetX()) && std::isfinite(self.GetY()) && std::isfinite(self.GetZ()); }
static string vec3_to_string(const Vec3& v) { return "vector(" + to_string(v.GetX()) + ", " + to_string(v.GetY()) + ", " + to_string(v.GetZ()) + ")"; }
static Vec3* vec3_sZero() { return new_vec3(Vec3::sZero()); }
static Vec3* vec3_sOne() { return new_vec3(Vec3::sOne()); }
static Vec3* vec3_sAxisX() { return new_vec3(Vec3::sAxisX()); }
static Vec3* vec3_sAxisY() { return new_vec3(Vec3::sAxisY()); }
static Vec3* vec3_sAxisZ() { return new_vec3(Vec3::sAxisZ()); }

// -- global math helpers (backward compat) --
static double nvgt_clamp(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

// -- AABox additional wrappers --
static void aabb_inflate(AABox& b, float x, float y, float z) { Vec3 e(x, y, z); b.mMin -= e; b.mMax += e; }

// -- Quat (quaternion) factory/release/assign for scoped reference type; Jolt passes QuatArg and Vec3Arg by value, so every method taking one goes through a wrapper accepting a reference to match the script's &in declaration --
static Quat* quat_factory_default() { return new_quat(Quat::sIdentity()); }
static Quat* quat_factory_xyzw(float x, float y, float z, float w) { return new_quat(Quat(x, y, z, w)); }
static Quat* quat_factory_copy(const Quat& o) { return new_quat(o); }
static void quat_release(Quat* q) { q->~Quat(); JPH::AlignedFree(q); }
static Quat& quat_opAssign(Quat& self, const Quat& other) { self = other; return self; }
static Quat* quat_mul_quat(const Quat& self, const Quat& other) { return new_quat(self * other); }
static Vec3* quat_mul_vec3(const Quat& q, const Vec3& v) { return new_vec3(q * v); }
static bool quat_equals(const Quat& self, const Quat& other) { return self == other; }
static float quat_dot(const Quat& self, const Quat& other) { return self.Dot(other); }
static float quat_get_rotation_angle(const Quat& self, const Vec3& axis) { return self.GetRotationAngle(axis); }
static Quat* quat_slerp(const Quat& self, const Quat& dest, float t) { return new_quat(self.SLERP(dest, t)); }
static Quat* quat_lerp(const Quat& self, const Quat& dest, float t) { return new_quat(self.LERP(dest, t)); }
static Quat* quat_sIdentity() { return new_quat(Quat::sIdentity()); }
static Quat* quaternion_from_axis_angle(const Vec3& axis, float angle) { return new_quat(Quat::sRotation(axis.Normalized(), angle)); }
static Quat* quaternion_from_euler_angles(const Vec3& angles) { return new_quat(Quat::sEulerAngles(angles)); }
static physics_transform jolt_identity_transform() { return physics_transform(); }
static string quat_to_string(const Quat& q) {
	return "quaternion(" + to_string(q.GetX()) + ", " + to_string(q.GetY()) + ", " + to_string(q.GetZ()) + ", " + to_string(q.GetW()) + ")";
}

// -- AABox factory/release for scoped reference type (ensures 16-byte SIMD alignment) --
static AABox* aabb_factory_default() { return ::new (scoped_alloc<AABox>()) AABox(); }
static AABox* aabb_factory_minmax(const Vec3& mn, const Vec3& mx) { return ::new (scoped_alloc<AABox>()) AABox(mn, mx); }
static AABox* aabb_factory_center_radius(const Vec3& center, float radius) { return ::new (scoped_alloc<AABox>()) AABox(center, radius); }
static AABox* aabb_factory_copy(const AABox* o) { return ::new (scoped_alloc<AABox>()) AABox(*o); }
static void aabb_release(AABox* b) { b->~AABox(); JPH::AlignedFree(b); }
static AABox& aabb_opAssign(AABox* self, const AABox& other) { *self = other; return *self; }
static Vec3* aabb_get_min(const AABox& b) { return new_vec3(b.mMin); }
static Vec3* aabb_get_max(const AABox& b) { return new_vec3(b.mMax); }
static void aabb_set_min(AABox& b, const Vec3& v) { b.mMin = v; }
static void aabb_set_max(AABox& b, const Vec3& v) { b.mMax = v; }
static bool aabb_contains_point(const AABox& b, const Vec3& p) { return b.Contains(p); }
static void aabb_encapsulate_point(AABox& b, const Vec3& p) { b.Encapsulate(p); }

// -- Plane factory/release/assign for scoped reference type; the normal is always kept at unit length, as Jolt's plane shape and distance functions require, so a constant passed with a longer normal is scaled with it to describe the same plane. A zero normal is left as is rather than becoming NaN, and makes physics_plane_shape_create fail --
static Plane normalized_plane(Vec3Arg normal, float constant) { float len = normal.Length(); return len > 0.0f ? Plane(normal / len, constant / len) : Plane(normal, constant); }
static Plane* plane_factory_default() { return new_plane(Plane(Vec3::sAxisZ(), 0.0f)); }
static Plane* plane_factory_normal_constant(const Vec3& normal, float constant) { return new_plane(normalized_plane(normal, constant)); }
static Plane* plane_factory_point_normal(const Vec3& point, const Vec3& normal) { return new_plane(Plane::sFromPointAndNormal(point, normal.NormalizedOr(Vec3::sZero()))); }
static Plane* plane_factory_points(const Vec3& v1, const Vec3& v2, const Vec3& v3) { return new_plane(Plane::sFromPointAndNormal(v1, (v2 - v1).Cross(v3 - v1).NormalizedOr(Vec3::sZero()))); } // Plane::sFromPointsCCW would give a NaN normal for points in a line.
static Plane* plane_factory_copy(const Plane& o) { return new_plane(o); }
static void plane_release(Plane* p) { p->~Plane(); JPH::AlignedFree(p); }
static Plane& plane_opAssign(Plane& self, const Plane& other) { self = other; return self; }
static bool plane_equals(const Plane& a, const Plane& b) { return a.GetNormal() == b.GetNormal() && a.GetConstant() == b.GetConstant(); }
static Vec3* plane_get_normal(const Plane& p) { return new_vec3(p.GetNormal()); }
static void plane_set_normal(Plane& p, const Vec3& normal) { p.SetNormal(normal.NormalizedOr(Vec3::sZero())); }
static float plane_signed_distance(const Plane& p, const Vec3& point) { return p.SignedDistance(point); }
static Vec3* plane_project_point(const Plane& p, const Vec3& point) { return new_vec3(p.ProjectPointOnPlane(point)); }
static Plane* plane_offset(const Plane& p, float distance) { return new_plane(p.Offset(distance)); }
static Plane* plane_scaled(const Plane& p, const Vec3& scale) { return new_plane(p.Scaled(scale)); }
static Plane* plane_transformed(const Plane& p, const Vec3& position, const Quat& rotation) { return new_plane(p.GetTransformed(Mat44::sRotationTranslation(rotation, position))); }
static string plane_to_string(const Plane& p) { Vec3 n = p.GetNormal(); return "plane(" + to_string(n.GetX()) + ", " + to_string(n.GetY()) + ", " + to_string(n.GetZ()) + ", " + to_string(p.GetConstant()) + ")"; }

// -- BodyID as a value type --
static void body_id_default_construct(void* mem) { new (mem) BodyID(); }
static void body_id_uint_construct(void* mem, uint32_t id) { new (mem) BodyID(id); }
static void body_id_copy_construct(void* mem, const BodyID& o) { new (mem) BodyID(o); }
static string body_id_to_string(const BodyID& b) {
	if (b.IsInvalid()) return "jolt_body_id(invalid)";
	return "jolt_body_id(" + to_string(b.GetIndex()) + ":" + to_string(b.GetSequenceNumber()) + ")";
}

// -- Contact events queued from worker threads --
// world_normal is stored as plain floats to avoid SIMD alignment issues in std::vector
struct jolt_contact_event {
	enum Type : int { Added = 0, Persisted = 1, Removed = 2 };
	Type type;
	BodyID body1, body2;
	float nx = 0, ny = 0, nz = 0;
	float penetration_depth;
};

// -- forward declaration --
struct jolt_physics_world;
struct jolt_character;
struct jolt_constraint;
struct jolt_vehicle;
struct jolt_soft_body;
static uint64_t body_pair_key(uint32_t a, uint32_t b) { return (uint64_t)max(a, b) << 32 | min(a, b); }

class jolt_contact_listener : public ContactListener {
public:
	jolt_physics_world* world = nullptr;
	mutex events_mutex;
	vector<jolt_contact_event> pending;
	unordered_map<uint64_t, uint32_t> connected_pairs; // How many constraints without collide_connected connect two bodies. Never changed during an update, so the threads of the update need no lock.

	ValidateResult OnContactValidate(const Body& b1, const Body& b2, RVec3Arg, const CollideShapeResult&) override {
		if (connected_pairs.empty() || !connected_pairs.count(body_pair_key(b1.GetID().GetIndexAndSequenceNumber(), b2.GetID().GetIndexAndSequenceNumber()))) return ValidateResult::AcceptAllContactsForThisBodyPair;
		return ValidateResult::RejectAllContactsForThisBodyPair;
	}
	void OnContactAdded(const Body& b1, const Body& b2, const ContactManifold& m, ContactSettings&) override {
		lock_guard<mutex> lk(events_mutex);
		const Vec3 n = m.mWorldSpaceNormal;
		pending.push_back({ jolt_contact_event::Added, b1.GetID(), b2.GetID(), n.GetX(), n.GetY(), n.GetZ(), m.mPenetrationDepth });
	}
	void OnContactPersisted(const Body& b1, const Body& b2, const ContactManifold& m, ContactSettings&) override {
		lock_guard<mutex> lk(events_mutex);
		const Vec3 n = m.mWorldSpaceNormal;
		pending.push_back({ jolt_contact_event::Persisted, b1.GetID(), b2.GetID(), n.GetX(), n.GetY(), n.GetZ(), m.mPenetrationDepth });
	}
	void OnContactRemoved(const SubShapeIDPair& pair) override {
		lock_guard<mutex> lk(events_mutex);
		pending.push_back({ jolt_contact_event::Removed, pair.GetBody1ID(), pair.GetBody2ID(), 0.0f, 0.0f, 0.0f, 0.0f });
	}
};

class jolt_soft_contact_listener : public SoftBodyContactListener { // Jolt reports the contacts of soft bodies separately, and doesn't tell when they begin or end.
public:
	jolt_physics_world* world = nullptr;
	void OnSoftBodyContactAdded(const Body& body, const SoftBodyManifold& manifold) override;
};

// -- Physics world wrapper --
struct jolt_physics_world : public nvgt_raycast_provider {
	atomic<int> refcount = 1; // Atomic as acoustic simulation threads may hold references through the raycast provider interface.
	TempAllocatorImplWithMallocFallback* temp_alloc; // A plain TempAllocatorImpl ends the process when it is full, as it was for worlds allowing more than about 20000 contact constraints.
	JobSystemThreadPool* job_system;
	JoltBPLayerInterface bp_layer_iface;
	JoltObjVsBPFilter obj_vs_bp_filter;
	JoltObjLayerPairFilter obj_layer_pair_filter;
	PhysicsSystem system;
	jolt_contact_listener contact_listener;
	jolt_soft_contact_listener soft_contact_listener;
	asIScriptFunction* cb_contact_added = nullptr;
	asIScriptFunction* cb_contact_persisted = nullptr;
	asIScriptFunction* cb_contact_removed = nullptr;
	mutex user_data_mutex;
	unordered_map<uint32_t, CScriptAny*> user_data; // keyed by BodyID raw value
	vector<jolt_constraint*> constraints; // The world owns a reference to each, whereas constraints don't keep their world alive.
	vector<jolt_vehicle*> vehicles; // Owned in the same way.
	map<uint32_t, jolt_soft_body*> soft_bodies; // Owned in the same way, by the id of the body. Never changed during an update.
	asIScriptFunction* cb_constraint_broken = nullptr;
	float last_step_time = 0.0f; // Divides the impulses of constraints into forces.
	vector<jolt_character*> characters; // Non-owning, characters hold a reference to their world and remove themselves from this list when destroyed. PostSimulation is called on each after every update.

	jolt_physics_world(uint32_t max_bodies, uint32_t max_body_pairs, uint32_t max_contact_constraints) {
		const uint32_t temp_alloc_size = 10 * 1024 * 1024;
		temp_alloc = new TempAllocatorImplWithMallocFallback(temp_alloc_size);
		int num_threads = max(1, (int)thread::hardware_concurrency() - 1);
		job_system = new JobSystemThreadPool(cMaxPhysicsJobs, cMaxPhysicsBarriers, num_threads);
		system.Init(max_bodies, 0, max_body_pairs, max_contact_constraints, bp_layer_iface, obj_vs_bp_filter, obj_layer_pair_filter);
		contact_listener.world = this;
		system.SetContactListener(&contact_listener);
		soft_contact_listener.world = this;
		system.SetSoftBodyContactListener(&soft_contact_listener);
		system.SetGravity(Vec3(0.0f, 0.0f, -9.81f)); // NVGT's coordinate system has z up, whereas Jolt's default gravity points down the y axis.
	}
	~jolt_physics_world() {
		detach_soft_bodies();
		detach_vehicles();
		detach_constraints();
		if (cb_constraint_broken) { cb_constraint_broken->Release(); cb_constraint_broken = nullptr; }
		if (cb_contact_added) { cb_contact_added->Release(); cb_contact_added = nullptr; }
		if (cb_contact_persisted) { cb_contact_persisted->Release(); cb_contact_persisted = nullptr; }
		if (cb_contact_removed) { cb_contact_removed->Release(); cb_contact_removed = nullptr; }
		for (auto& [id, any] : user_data) if (any) any->Release();
		delete job_system;
		delete temp_alloc;
	}
	void detach_constraints();
	void detach_vehicles();
	void detach_soft_bodies();
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
	void retain() override { AddRef(); }
	void release() override { Release(); }
	void closest_hits(int count, const nvgt_ray* rays, const float* min_distances, const float* max_distances, nvgt_ray_hit* hits) override;
	void any_hits(int count, const nvgt_ray* rays, const float* min_distances, const float* max_distances, unsigned char* occluded) override;
};

static jolt_physics_world* jolt_world_factory(uint32_t max_bodies, uint32_t max_body_pairs, uint32_t max_contact_constraints) {
	if (max_bodies < 1 || max_bodies > PhysicsSystem::cMaxBodiesLimit) {
		if (asIScriptContext* ctx = asGetActiveContext()) ctx->SetException(("max_bodies must be between 1 and " + to_string(PhysicsSystem::cMaxBodiesLimit)).c_str());
		return nullptr;
	}
	return new jolt_physics_world(max_bodies, max_body_pairs, max_contact_constraints);
}

// -- Dispatch a queued contact event to script --
static void dispatch_contact_event(asIScriptFunction* cb, const jolt_contact_event& ev) {
	if (!cb) return;
	asIScriptContext* ctx = asGetActiveContext();
	bool new_ctx = !ctx || ctx->PushState() < 0;
	if (new_ctx) ctx = g_script_engine->RequestContext();
	if (!ctx) return;
	if (ctx->Prepare(cb) < 0) { end_nested_call(ctx, new_ctx); return; }
	ctx->SetArgObject(0, (void*)&ev.body1);
	ctx->SetArgObject(1, (void*)&ev.body2);
	if (ev.type != jolt_contact_event::Removed) {
		Vec3 normal(ev.nx, ev.ny, ev.nz);
		ctx->SetArgObject(2, &normal);
		ctx->SetArgFloat(3, ev.penetration_depth);
	}
	ctx->Execute();
	end_nested_call(ctx, new_ctx);
}

static void jolt_characters_post_simulation(jolt_physics_world* w);
static void jolt_constraints_post_simulation(jolt_physics_world* w);
static void jolt_vehicles_pre_simulation(jolt_physics_world* w);
static void jolt_vehicles_post_simulation(jolt_physics_world* w);
static void jolt_soft_bodies_pre_simulation(jolt_physics_world* w);
static void jolt_soft_bodies_post_simulation(jolt_physics_world* w);
static void jolt_world_update(jolt_physics_world* w, float delta_time, int steps) {
	Ref<jolt_physics_world> keep(w); // A callback may drop the last handle of the script.
	jolt_vehicles_pre_simulation(w);
	jolt_soft_bodies_pre_simulation(w);
	w->system.Update(delta_time, max(steps, 1), w->temp_alloc, w->job_system);
	if (delta_time > 0.0f) w->last_step_time = delta_time / max(steps, 1);
	jolt_characters_post_simulation(w);
	jolt_vehicles_post_simulation(w);
	jolt_constraints_post_simulation(w);
	if (delta_time > 0.0f) jolt_soft_bodies_post_simulation(w); // Otherwise Jolt does nothing.
	// Dispatch queued contact events on the main thread
	vector<jolt_contact_event> events;
	{ lock_guard<mutex> lk(w->contact_listener.events_mutex); events.swap(w->contact_listener.pending); }
	for (const auto& ev : events) {
		if (ev.type == jolt_contact_event::Added) dispatch_contact_event(w->cb_contact_added, ev);
		else if (ev.type == jolt_contact_event::Persisted) dispatch_contact_event(w->cb_contact_persisted, ev);
		else dispatch_contact_event(w->cb_contact_removed, ev);
	}
}

static void jolt_world_set_contact_listener(jolt_physics_world* w, asIScriptFunction* on_added, asIScriptFunction* on_persisted, asIScriptFunction* on_removed) {
	if (w->cb_contact_added) w->cb_contact_added->Release();
	if (w->cb_contact_persisted) w->cb_contact_persisted->Release();
	if (w->cb_contact_removed) w->cb_contact_removed->Release();
	w->cb_contact_added = on_added;
	w->cb_contact_persisted = on_persisted;
	w->cb_contact_removed = on_removed;
}

static bool jolt_check_dynamic_shape(const Shape* shape) { // A dynamic body whose mass is 0 has an infinite inverse mass, so that its position is not a number after the next update.
	const float mass = shape->GetMassProperties().mMass;
	if (mass > 0.0f && isfinite(mass)) return true;
	jolt_exception("the shape of a dynamic body needs a mass, but this one has a volume of " + to_string(shape->GetVolume()) + " and a mass of " + to_string(mass));
	return false;
}
static BodyID jolt_world_create_and_add_body(jolt_physics_world* w, jolt_shape_ref* shape, const Vec3& pos, const Quat& rot, int motion_type, uint16_t layer, int activation) {
	if (!shape || !shape->shape) return BodyID();
	if (motion_type == (int)EMotionType::Dynamic && shape->shape->MustBeStatic()) return BodyID(); // Jolt only asserts on this in debug builds, otherwise creating a massless dynamic body.
	if (motion_type == (int)EMotionType::Dynamic && !jolt_check_dynamic_shape(shape->shape)) return BodyID();
	BodyCreationSettings settings(shape->shape.GetPtr(), pos, rot, (EMotionType)motion_type, (ObjectLayer)layer);
	const PhysicsMaterial* material = jolt_shape_first_material(shape->shape);
	if (material && material != PhysicsMaterial::sDefault.GetPtr()) { // Jolt only gives bodies friction and restitution, so those of the shape's material are copied to the body, which can still change them afterwards.
		settings.mFriction = static_cast<const nvgt_physics_material*>(material)->friction;
		settings.mRestitution = static_cast<const nvgt_physics_material*>(material)->restitution;
	}
	settings.mAllowDynamicOrKinematic = !shape->shape->MustBeStatic(); // Otherwise a static body has no motion properties, which set_motion_type needs to make it move later.
	if (shape->shape->MustBeStatic()) { // Shapes without a mass would give a kinematic body an infinite inverse mass.
		settings.mOverrideMassProperties = EOverrideMassProperties::MassAndInertiaProvided;
		settings.mMassPropertiesOverride.SetMassAndInertiaOfSolidBox(Vec3::sOne(), 1.0f);
	}
	return w->system.GetBodyInterface().CreateAndAddBody(settings, (EActivation)activation);
}

static void jolt_constraints_remove_body(jolt_physics_world* w, const BodyID& id);
static void jolt_vehicles_remove_body(jolt_physics_world* w, const BodyID& id);
static void jolt_soft_bodies_remove_body(jolt_physics_world* w, const BodyID& id, bool destroyed);
static void jolt_constraints_shape_changed(jolt_physics_world* w, const BodyID& id, Vec3Arg center_of_mass_change);
static void jolt_world_remove_body(jolt_physics_world* w, const BodyID& id) {
	jolt_constraints_remove_body(w, id); // Otherwise they would activate the removed body in the next update.
	jolt_vehicles_remove_body(w, id);
	jolt_soft_bodies_remove_body(w, id, false);
	w->system.GetBodyInterface().RemoveBody(id);
}

static bool jolt_character_owns_body(jolt_physics_world* w, const BodyID& id);
static void jolt_world_set_user_data(jolt_physics_world* w, const BodyID& id, CScriptAny* any);
static void jolt_world_destroy_body(jolt_physics_world* w, const BodyID& id) {
	{
		BodyLockRead lock(w->system.GetBodyLockInterface(), id);
		if (!lock.Succeeded()) return; // Jolt doesn't check whether the body exists here, and would access invalid memory.
	}
	if (jolt_character_owns_body(w, id)) return; // The character destroys it when it is released.
	jolt_constraints_remove_body(w, id);
	jolt_vehicles_remove_body(w, id);
	jolt_soft_bodies_remove_body(w, id, true);
	jolt_world_set_user_data(w, id, nullptr);
	w->system.GetBodyInterface().RemoveBody(id); // Does nothing if the body was removed already. Destroying a body that is still in the world would leave a dangling pointer to it.
	w->system.GetBodyInterface().DestroyBody(id);
}

static void jolt_world_remove_and_destroy_body(jolt_physics_world* w, const BodyID& id) {
	jolt_world_remove_body(w, id);
	jolt_world_destroy_body(w, id);
}

static void jolt_world_optimize_broadphase(jolt_physics_world* w) { w->system.OptimizeBroadPhase(); }
static Vec3* jolt_world_get_gravity(jolt_physics_world* w) { return new_vec3(w->system.GetGravity()); }
static void jolt_world_set_gravity(jolt_physics_world* w, const Vec3& g) { w->system.SetGravity(g); }
static uint32_t jolt_world_get_num_bodies(jolt_physics_world* w) { return w->system.GetNumBodies(); }
static uint32_t jolt_world_get_num_active_bodies(jolt_physics_world* w) { return w->system.GetNumActiveBodies(EBodyType::RigidBody) + w->system.GetNumActiveBodies(EBodyType::SoftBody); }
static bool jolt_soft_body_were_in_contact(jolt_physics_world* w, const BodyID& a, const BodyID& b);
static bool jolt_world_were_bodies_in_contact(jolt_physics_world* w, const BodyID& a, const BodyID& b) { return w->system.WereBodiesInContact(a, b) || jolt_soft_body_were_in_contact(w, a, b); }
static bool jolt_soft_body_is_open(jolt_physics_world* w, const BodyID& id);
static bool jolt_soft_body_change_velocity(jolt_physics_world* w, const BodyID& id, Vec3Arg value, bool add, bool impulse = false, const Vec3* point = nullptr);
static bool jolt_soft_body_refuse(jolt_physics_world* w, const BodyID& id, const char* what);
static bool jolt_is_soft_body(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().GetBodyType(id) == EBodyType::SoftBody; }

// Position/rotation
static Vec3* jolt_world_get_position(jolt_physics_world* w, const BodyID& id) { return new_vec3(w->system.GetBodyInterface().GetPosition(id)); }
static void jolt_world_set_position(jolt_physics_world* w, const BodyID& id, const Vec3& pos, int activation) { w->system.GetBodyInterface().SetPosition(id, pos, (EActivation)activation); }
static Quat* jolt_world_get_rotation(jolt_physics_world* w, const BodyID& id) { return new_quat(w->system.GetBodyInterface().GetRotation(id)); }
static void jolt_world_set_rotation(jolt_physics_world* w, const BodyID& id, const Quat& rot, int activation) { w->system.GetBodyInterface().SetRotation(id, rot, (EActivation)activation); }
static void jolt_world_set_position_and_rotation(jolt_physics_world* w, const BodyID& id, const Vec3& pos, const Quat& rot, int activation) { w->system.GetBodyInterface().SetPositionAndRotation(id, pos, rot, (EActivation)activation); }
static Vec3* jolt_world_get_center_of_mass_position(jolt_physics_world* w, const BodyID& id) { return new_vec3(w->system.GetBodyInterface().GetCenterOfMassPosition(id)); }
static physics_transform jolt_world_get_transform(jolt_physics_world* w, const BodyID& id) {
	RVec3 pos; Quat rot;
	w->system.GetBodyInterface().GetPositionAndRotation(id, pos, rot);
	return physics_transform(pos, rot);
}

// Velocity
static Vec3* jolt_world_get_linear_velocity(jolt_physics_world* w, const BodyID& id) { return new_vec3(w->system.GetBodyInterface().GetLinearVelocity(id)); }
static void jolt_world_set_linear_velocity(jolt_physics_world* w, const BodyID& id, const Vec3& v) { if (!jolt_soft_body_change_velocity(w, id, v, false)) w->system.GetBodyInterface().SetLinearVelocity(id, v); }
static Vec3* jolt_world_get_angular_velocity(jolt_physics_world* w, const BodyID& id) { return new_vec3(w->system.GetBodyInterface().GetAngularVelocity(id)); }
static void jolt_world_set_angular_velocity(jolt_physics_world* w, const BodyID& id, const Vec3& v) { if (!jolt_is_soft_body(w, id)) w->system.GetBodyInterface().SetAngularVelocity(id, v); }
static void jolt_world_add_linear_velocity(jolt_physics_world* w, const BodyID& id, const Vec3& v) { if (!jolt_soft_body_change_velocity(w, id, v, true)) w->system.GetBodyInterface().AddLinearVelocity(id, v); }

// Forces / impulses. These and activation are skipped for bodies that were removed from the world, which Jolt would otherwise activate, and then crash in the next update.
static bool jolt_world_is_added(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().IsAdded(id); }
static void jolt_world_add_force(jolt_physics_world* w, const BodyID& id, const Vec3& force) { if (jolt_world_is_added(w, id)) w->system.GetBodyInterface().AddForce(id, force); }
static void jolt_world_add_force_at(jolt_physics_world* w, const BodyID& id, const Vec3& force, const Vec3& point) { if (jolt_world_is_added(w, id)) w->system.GetBodyInterface().AddForce(id, force, point); }
static void jolt_world_add_torque(jolt_physics_world* w, const BodyID& id, const Vec3& torque) { if (jolt_world_is_added(w, id) && !jolt_is_soft_body(w, id)) w->system.GetBodyInterface().AddTorque(id, torque); }
static void jolt_world_add_impulse(jolt_physics_world* w, const BodyID& id, const Vec3& impulse) { if (jolt_world_is_added(w, id) && !jolt_soft_body_change_velocity(w, id, impulse, true, true)) w->system.GetBodyInterface().AddImpulse(id, impulse); }
static void jolt_world_add_impulse_at(jolt_physics_world* w, const BodyID& id, const Vec3& impulse, const Vec3& point) { if (jolt_world_is_added(w, id) && !jolt_soft_body_change_velocity(w, id, impulse, true, true, &point)) w->system.GetBodyInterface().AddImpulse(id, impulse, point); }
static void jolt_world_add_angular_impulse(jolt_physics_world* w, const BodyID& id, const Vec3& impulse) { if (jolt_world_is_added(w, id) && !jolt_is_soft_body(w, id)) w->system.GetBodyInterface().AddAngularImpulse(id, impulse); }

// Activation
static void jolt_world_activate_body(jolt_physics_world* w, const BodyID& id) { if (jolt_world_is_added(w, id)) w->system.GetBodyInterface().ActivateBody(id); }
static void jolt_world_deactivate_body(jolt_physics_world* w, const BodyID& id) { w->system.GetBodyInterface().DeactivateBody(id); }
static bool jolt_world_is_active(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().IsActive(id); }

// Motion type
static void jolt_world_set_motion_type(jolt_physics_world* w, const BodyID& id, int motion_type, int activation) {
	if (motion_type != (int)EMotionType::Dynamic && jolt_soft_body_refuse(w, id, "become static or kinematic, but its vertices can be pinned")) return;
	if (jolt_is_soft_body(w, id)) return;
	{
		BodyLockRead lock(w->system.GetBodyLockInterface(), id);
		if (!lock.Succeeded()) return;
		const Body& body = lock.GetBody();
		if (motion_type != (int)EMotionType::Static && !body.GetMotionPropertiesUnchecked() || motion_type == (int)EMotionType::Dynamic && body.GetShape()->MustBeStatic()) return; // Such as a plane, for which Jolt would use a null pointer or a mass of 0.
		if (motion_type == (int)EMotionType::Dynamic && !(body.GetMotionPropertiesUnchecked()->GetInverseMassUnchecked() < INFINITY)) { // A shape without a volume.
			jolt_exception("a body whose shape has no mass can't become dynamic");
			return;
		}
	}
	w->system.GetBodyInterface().SetMotionType(id, (EMotionType)motion_type, (EActivation)activation);
}
static int jolt_world_get_motion_type(jolt_physics_world* w, const BodyID& id) { return (int)w->system.GetBodyInterface().GetMotionType(id); }

// Shape
static void jolt_world_set_shape(jolt_physics_world* w, const BodyID& id, jolt_shape_ref* shape, bool update_mass, int activation) {
	if (!shape || !shape->shape || jolt_soft_body_refuse(w, id, "be given another shape")) return;
	if (shape->shape->MustBeStatic() && w->system.GetBodyInterface().GetMotionType(id) == EMotionType::Dynamic) return; // As in create_and_add_body.
	if (update_mass && w->system.GetBodyInterface().GetMotionType(id) == EMotionType::Dynamic && !jolt_check_dynamic_shape(shape->shape)) return;
	RefConst<Shape> previous = w->system.GetBodyInterface().GetShape(id);
	if (!previous) return;
	w->system.GetBodyInterface().SetShape(id, shape->shape.GetPtr(), update_mass && !shape->shape->MustBeStatic(), (EActivation)activation);
	jolt_constraints_shape_changed(w, id, shape->shape->GetCenterOfMass() - previous->GetCenterOfMass());
}

// User data
static void jolt_world_set_user_data(jolt_physics_world* w, const BodyID& id, CScriptAny* any) {
	CScriptAny* previous = nullptr;
	{
		lock_guard<mutex> lk(w->user_data_mutex);
		uint32_t key = id.GetIndexAndSequenceNumber();
		auto it = w->user_data.find(key);
		if (it != w->user_data.end()) previous = it->second;
		if (any) { any->AddRef(); w->user_data[key] = any; } else { w->user_data.erase(key); }
	}
	if (previous) previous->Release(); // Not while the mutex is locked, as this can run a script destructor that uses the user data of this world.
}
static CScriptAny* jolt_world_get_user_data(jolt_physics_world* w, const BodyID& id) {
	lock_guard<mutex> lk(w->user_data_mutex);
	auto it = w->user_data.find(id.GetIndexAndSequenceNumber());
	if (it == w->user_data.end() || !it->second) return nullptr;
	it->second->AddRef();
	return it->second;
}

// Kinematic move
static void jolt_world_move_kinematic(jolt_physics_world* w, const BodyID& id, const Vec3& target_pos, const Quat& target_rot, float delta_time) {
	if (jolt_soft_body_refuse(w, id, "be moved as a whole, but its pinned vertices can")) return;
	if (w->system.GetBodyInterface().GetMotionType(id) == EMotionType::Static) return; // A static body may have no motion properties, which Jolt doesn't check.
	w->system.GetBodyInterface().MoveKinematic(id, target_pos, target_rot, delta_time);
}

// Sensors report contacts without colliding
static bool jolt_world_get_sensor(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().IsSensor(id); }
static void jolt_world_set_sensor(jolt_physics_world* w, const BodyID& id, bool sensor) { if (!(sensor ? jolt_soft_body_refuse(w, id, "be a sensor") : jolt_is_soft_body(w, id))) w->system.GetBodyInterface().SetIsSensor(id, sensor); }
class solid_body_filter : public IgnoreSingleBodyFilter { // For casts, which look for what is in the way.
public:
	using IgnoreSingleBodyFilter::IgnoreSingleBodyFilter;
	bool ShouldCollideLocked(const Body& body) const override { return !body.IsSensor(); }
};

// Raycast: returns true if hit, fills out_body_id and out_fraction
static bool jolt_world_cast_ray(jolt_physics_world* w, const Vec3& origin, const Vec3& direction, BodyID& out_body, float& out_fraction, const BodyID& ignore) {
	RRayCast ray(origin, direction);
	RayCastResult result;
	if (w->system.GetNarrowPhaseQuery().CastRay(ray, result, {}, {}, solid_body_filter(ignore))) {
		out_body = result.mBodyID;
		out_fraction = result.mFraction;
		return true;
	}
	return false;
}
// Shape casts and overlap queries. Shapes are positioned by their origin like bodies are, not by their center of mass.
static bool jolt_world_cast_shape(jolt_physics_world* w, jolt_shape_ref* shape, const Vec3& origin, const Quat& rotation, const Vec3& direction, BodyID& out_body, float& out_fraction, Vec3& out_point, Vec3& out_normal, const BodyID& ignore) {
	if (!shape || !shape->shape || shape->shape->MustBeStatic()) return false; // Jolt can't move a plane.
	ShapeCastSettings settings;
	settings.mReturnDeepestPoint = true; // Otherwise the normal is meaningless if the shape already touches something at the start.
	ClosestHitCollisionCollector<CastShapeCollector> collector;
	w->system.GetNarrowPhaseQuery().CastShape(RShapeCast::sFromWorldTransform(shape->shape.GetPtr(), Vec3::sOne(), RMat44::sRotationTranslation(rotation, origin), direction), settings, origin, collector, {}, {}, solid_body_filter(ignore));
	if (!collector.HadHit()) return false;
	out_body = collector.mHit.mBodyID2;
	out_fraction = collector.mHit.mFraction;
	out_point = origin + collector.mHit.mContactPointOn2;
	out_normal = -collector.mHit.mPenetrationAxis.NormalizedOr(Vec3::sZero());
	return true;
}
static bool jolt_world_cast_shape_simple(jolt_physics_world* w, jolt_shape_ref* shape, const Vec3& origin, const Quat& rotation, const Vec3& direction, BodyID& out_body, float& out_fraction, const BodyID& ignore) {
	Vec3 point, normal;
	return jolt_world_cast_shape(w, shape, origin, rotation, direction, out_body, out_fraction, point, normal, ignore);
}
static CScriptArray* body_id_array(vector<BodyID>& ids) { // Sorted, so that the order doesn't depend on that of the broadphase, and without the duplicates that shapes with several parts cause.
	sort(ids.begin(), ids.end());
	ids.erase(unique(ids.begin(), ids.end()), ids.end());
	CScriptArray* array = CScriptArray::Create(g_script_engine->GetTypeInfoByDecl("array<physics_body_id>"), (uint32_t)ids.size());
	for (uint32_t i = 0; i < ids.size(); i++) array->SetValue(i, &ids[i]);
	return array;
}
static CScriptArray* jolt_world_get_overlapping_bodies(jolt_physics_world* w, jolt_shape_ref* shape, const Vec3& position, const Quat& rotation, const BodyID& ignore) {
	vector<BodyID> ids;
	if (shape && shape->shape) {
		AllHitCollisionCollector<CollideShapeCollector> collector;
		w->system.GetNarrowPhaseQuery().CollideShape(shape->shape.GetPtr(), Vec3::sOne(), RMat44::sRotationTranslation(rotation, position).PreTranslated(shape->shape->GetCenterOfMass()), CollideShapeSettings(), position, collector, {}, {}, IgnoreSingleBodyFilter(ignore));
		for (const auto& hit : collector.mHits) ids.push_back(hit.mBodyID2);
	}
	return body_id_array(ids);
}
static CScriptArray* jolt_world_get_bodies_at(jolt_physics_world* w, const Vec3& point, const BodyID& ignore) {
	AllHitCollisionCollector<CollidePointCollector> collector;
	w->system.GetNarrowPhaseQuery().CollidePoint(point, collector, {}, {}, IgnoreSingleBodyFilter(ignore));
	vector<BodyID> ids;
	for (const auto& hit : collector.mHits) {
		if (!jolt_soft_body_is_open(w, hit.mBodyID)) ids.push_back(hit.mBodyID); // Jolt takes what is below a cloth for its inside.
	}
	return body_id_array(ids);
}

// -- physics_material factory and accessors --
static nvgt_physics_material* physics_material_create(float friction, float restitution, const string& name) {
	auto* m = new nvgt_physics_material(friction, restitution, name);
	m->AddRef();
	auto it = g_physics_materials->find(name);
	if (it != g_physics_materials->end()) {
		m->acoustic = it->second->acoustic;
		m->acoustically_transparent = it->second->acoustically_transparent;
	}
	return m;
}
static nvgt_physics_material* physics_material_get(const string& name) {
	auto it = g_physics_materials->find(name);
	if (it == g_physics_materials->end()) return nullptr;
	it->second->AddRef();
	return it->second.GetPtr();
}
static bool physics_material_register(nvgt_physics_material* m) {
	if (!m || m->debug_name.empty()) return false;
	(*g_physics_materials)[m->debug_name] = m;
	return true;
}
static CScriptArray* physics_material_list() {
	asIScriptContext* ctx = asGetActiveContext();
	CScriptArray* names = CScriptArray::Create(ctx->GetEngine()->GetTypeInfoByDecl("array<string>"));
	for (const auto& [name, mat] : *g_physics_materials) names->InsertLast((void*)&name);
	return names;
}

// -- Body interface: material properties --
static float jolt_world_get_friction(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().GetFriction(id); }
static void jolt_world_set_friction(jolt_physics_world* w, const BodyID& id, float v) { w->system.GetBodyInterface().SetFriction(id, v); }
static float jolt_world_get_restitution(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().GetRestitution(id); }
static void jolt_world_set_restitution(jolt_physics_world* w, const BodyID& id, float v) { w->system.GetBodyInterface().SetRestitution(id, v); }
static float jolt_world_get_gravity_factor(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().GetGravityFactor(id); }
// NVGT uses Jolt's per body user data for flags. The raycast provider ignores the bodies of acoustically transparent characters, which contain the listener or the sounds they make and would otherwise block every path sound could take to or from them. Anything else is made acoustically transparent through its physics_material.
static constexpr uint64_t BODY_ACOUSTICALLY_TRANSPARENT = 1;
static void jolt_body_set_acoustically_transparent(jolt_physics_world* w, const BodyID& id, bool transparent) {
	BodyInterface& bi = w->system.GetBodyInterface();
	uint64_t data = bi.GetUserData(id);
	bi.SetUserData(id, transparent ? data | BODY_ACOUSTICALLY_TRANSPARENT : data & ~BODY_ACOUSTICALLY_TRANSPARENT);
}
static bool jolt_body_get_acoustically_transparent(jolt_physics_world* w, const BodyID& id) { return (w->system.GetBodyInterface().GetUserData(id) & BODY_ACOUSTICALLY_TRANSPARENT) != 0; }
static void jolt_world_set_gravity_factor(jolt_physics_world* w, const BodyID& id, float v) { w->system.GetBodyInterface().SetGravityFactor(id, v); }

// -- Body interface: spatial queries --
// The point of a body closest to a point in the world, which is the point itself when it is inside the body or the body doesn't exist.
static jolt_soft_body* jolt_soft_body_find(jolt_physics_world* w, const BodyID& id);
static Vec3 jolt_soft_body_closest_point(const jolt_soft_body* s, Vec3Arg point);
static Vec3* jolt_world_get_closest_point(jolt_physics_world* w, const BodyID& id, const Vec3& point) {
	BodyLockRead lock(w->system.GetBodyLockInterface(), id);
	if (!lock.Succeeded()) return new_vec3(point);
	const Body& body = lock.GetBody();
	Mat44 transform = body.GetCenterOfMassTransform();
	const Vec3 local = transform.InversedRotationTranslation() * point;
	if (body.IsSoftBody() && static_cast<const SoftBodyMotionProperties*>(body.GetMotionProperties())->GetFaces().empty()) return new_vec3(transform * jolt_soft_body_closest_point(jolt_soft_body_find(w, id), local));
	return new_vec3(transform * jolt_closest_point(body.GetShape(), local, !jolt_soft_body_is_open(w, id)));
}
static AABox* jolt_world_get_world_space_bounds(jolt_physics_world* w, const BodyID& id) {
	BodyLockRead lock(w->system.GetBodyLockInterface(), id);
	if (!lock.Succeeded()) return ::new (scoped_alloc<AABox>()) AABox();
	return ::new (scoped_alloc<AABox>()) AABox(lock.GetBody().GetWorldSpaceBounds());
}

// -- Body interface: velocity limits --
static float jolt_world_get_max_linear_velocity(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().GetMaxLinearVelocity(id); }
static void jolt_world_set_max_linear_velocity(jolt_physics_world* w, const BodyID& id, float v) { w->system.GetBodyInterface().SetMaxLinearVelocity(id, v); }
static float jolt_world_get_max_angular_velocity(jolt_physics_world* w, const BodyID& id) { return w->system.GetBodyInterface().GetMaxAngularVelocity(id); }
static void jolt_world_set_max_angular_velocity(jolt_physics_world* w, const BodyID& id, float v) { w->system.GetBodyInterface().SetMaxAngularVelocity(id, v); }

// -- Body interface: buoyancy --
static bool jolt_world_apply_buoyancy_impulse(jolt_physics_world* w, const BodyID& id, const Vec3& surface_pos, const Vec3& surface_normal, float buoyancy, float linear_drag, float angular_drag, const Vec3& fluid_velocity, const Vec3& gravity, float delta_time) {
	return jolt_world_is_added(w, id) && !jolt_is_soft_body(w, id) && w->system.GetBodyInterface().ApplyBuoyancyImpulse(id, surface_pos, surface_normal, buoyancy, linear_drag, angular_drag, fluid_velocity, gravity, delta_time);
}

// -- Global Jolt initialization (called once) --
static void jolt_trace(const char* fmt, ...) {
	va_list args;
	va_start(args, fmt);
	vfprintf(stderr, fmt, args);
	va_end(args);
	fputc('\n', stderr);
}
static bool g_jolt_initialized = false;
static void jolt_ensure_init() {
	if (g_jolt_initialized) return;
	g_jolt_initialized = true;
	Trace = jolt_trace;
	RegisterDefaultAllocator();
	if (!VerifyJoltVersionID()) {
		Trace("Jolt was built with different settings than NVGT expects");
		std::abort();
	}
	Factory::sInstance = new Factory();
	// Rather than RegisterTypes(), only the shapes NVGT exposes are registered so that the linker can leave out the rest of Jolt (hair and so on). A shape type NVGT exposes in future must be registered here, or collisions with it will crash.
	CollisionDispatch::sInit();
	CompoundShape::sRegister(); // The order is that of RegisterTypes, as later shapes replace some of what earlier ones register.
	ConvexShape::sRegister();
	MutableCompoundShape::sRegister();
	StaticCompoundShape::sRegister();
	PlaneShape::sRegister();
	SphereShape::sRegister();
	BoxShape::sRegister();
	CapsuleShape::sRegister();
	TaperedCapsuleShape::sRegister();
	CylinderShape::sRegister();
	TaperedCylinderShape::sRegister();
	ConvexHullShape::sRegister();
	MeshShape::sRegister();
	HeightFieldShape::sRegister();
	RotatedTranslatedShape::sRegister();
	OffsetCenterOfMassShape::sRegister();
	ScaledShape::sRegister();
	EmptyShape::sRegister();
	SoftBodyShape::sRegister();
	if (!PhysicsMaterial::sDefault) PhysicsMaterial::sDefault = new PhysicsMaterialSimple("Default", Color::sGrey);
	physics_material_registry_init();
}

// -- Raycast provider --
// Rays are cast with convex shapes treated as hollow and back faces ignored, so that a ray starting inside a body (such as the listener inside a character's capsule) or one continuing from a point just inside a wall it previously hit passes out of that body rather than reporting a hit at its origin. Rays are offset to start at their minimum distance so that hits nearer than it can't hide farther ones.
static thread_local vector<nvgt_acoustic_material> g_raycast_hit_materials; // Per thread copies of hit materials, as a body and its material could be destroyed by another thread while the caller is still reading the hit.
static inline RRayCast make_jolt_ray(const nvgt_ray& ray, float min_dist, float max_dist, const AABox& world_bounds, float& length) { // Callers such as Steam Audio's reflection simulation pass an infinite maximum distance, so rays are clamped to the farthest distance at which they could still hit anything in the world.
	Vec3 dir(ray.direction[0], ray.direction[1], ray.direction[2]);
	Vec3 origin = Vec3(ray.origin[0], ray.origin[1], ray.origin[2]) + dir * min_dist;
	length = min(max_dist - min_dist, (origin - world_bounds.GetCenter()).Length() + world_bounds.GetExtent().Length() + 0.01f);
	return RRayCast(origin, dir * length);
}
static RayCastSettings make_jolt_ray_settings() {
	RayCastSettings settings;
	settings.SetBackFaceMode(EBackFaceMode::IgnoreBackFaces);
	settings.mTreatConvexAsSolid = false;
	return settings;
}
// Rays are traced in batches through BroadPhaseQuery::CastRays, added by NVGT's Jolt patch, which takes the broadphase's query lock once per batch rather than once per ray. Acoustic simulation traces millions of rays a second from many threads, and that lock alone made each ray cost four times as much with eight threads as with one. Each candidate body's shape is cast against directly while the body is locked, rather than through NarrowPhaseQuery, so the material and normal of a hit are read under the same lock.
template <class base> class acoustic_shape_collector : public base { // Skips hits on acoustically transparent materials.
public:
	const Shape* shape = nullptr;
	void AddHit(const RayCastResult& result) override {
		const PhysicsMaterial* m = shape->GetMaterial(result.mSubShapeID2);
		if (m && m != PhysicsMaterial::sDefault.GetPtr() && static_cast<const nvgt_physics_material*>(m)->acoustically_transparent) return;
		base::AddHit(result);
	}
};
using acoustic_closest_shape_hit = acoustic_shape_collector<ClosestHitCollisionCollector<CastRayCollector>>;
using acoustic_any_shape_hit = acoustic_shape_collector<AnyHitCollisionCollector<CastRayCollector>>;
template <class shape_collector> class acoustic_ray_collector : public RayCastBodyCollector {
public:
	const BodyLockInterface& locks;
	RayCast ray;
	const RayCastSettings& settings;
	acoustic_ray_collector(const BodyLockInterface& locks, const RayCast& ray, const RayCastSettings& settings) : locks(locks), ray(ray), settings(settings) {}
	virtual bool hit_body(const Body& body, shape_collector& collector) = 0; // Called with the body locked when its shape was hit, returns false to stop the query.
	void AddHit(const BroadPhaseCastResult& result) override {
		BodyLockRead lock(locks, result.mBodyID);
		if (!lock.SucceededAndIsInBroadPhase()) return; // The body could have been removed since the broadphase found it.
		const Body& body = lock.GetBody();
		if (body.IsSensor() || body.GetUserData() & BODY_ACOUSTICALLY_TRANSPARENT) return;
		shape_collector collector;
		collector.shape = body.GetShape();
		collector.UpdateEarlyOutFraction(GetEarlyOutFraction());
		body.GetShape()->CastRay(ray.Transformed(body.GetInverseCenterOfMassTransform()), settings, SubShapeIDCreator(), collector, {});
		if (collector.HadHit() && !hit_body(body, collector)) ForceEarlyOut();
	}
};
class acoustic_closest_hit : public acoustic_ray_collector<acoustic_closest_shape_hit> {
public:
	float fraction = 1.0f;
	Vec3 normal;
	nvgt_acoustic_material material;
	int object_index = -1;
	bool had_hit = false;
	using acoustic_ray_collector::acoustic_ray_collector;
	bool hit_body(const Body& body, acoustic_closest_shape_hit& collector) override {
		const RayCastResult& result = collector.mHit;
		had_hit = true;
		fraction = result.mFraction;
		normal = body.GetWorldSpaceSurfaceNormal(result.mSubShapeID2, ray.GetPointOnRay(result.mFraction));
		const PhysicsMaterial* m = body.GetShape()->GetMaterial(result.mSubShapeID2);
		material = m && m != PhysicsMaterial::sDefault.GetPtr() ? static_cast<const nvgt_physics_material*>(m)->acoustic : g_default_acoustic_material; // NVGT only ever creates nvgt_physics_material, Jolt substitutes sDefault for shapes without one.
		object_index = (int)body.GetID().GetIndex();
		UpdateEarlyOutFraction(fraction); // Farther bodies can be skipped.
		return true;
	}
};
class acoustic_any_hit : public acoustic_ray_collector<acoustic_any_shape_hit> {
public:
	bool had_hit = false;
	using acoustic_ray_collector::acoustic_ray_collector;
	bool hit_body(const Body& body, acoustic_any_shape_hit& collector) override {
		had_hit = true;
		return false;
	}
};
static constexpr int ACOUSTIC_RAY_BATCH = 64; // Rays are passed to the broadphase in batches of up to this many.
void jolt_physics_world::closest_hits(int count, const nvgt_ray* rays, const float* min_distances, const float* max_distances, nvgt_ray_hit* hits) {
	if (count < 1) return;
	if (g_raycast_hit_materials.size() < (size_t)count) g_raycast_hit_materials.resize(count);
	const BroadPhaseQuery& query = system.GetBroadPhaseQuery();
	const BodyLockInterface& locks = system.GetBodyLockInterface();
	const RayCastSettings settings = make_jolt_ray_settings();
	const AABox bounds = system.GetBounds();
	optional<acoustic_closest_hit> collectors[ACOUSTIC_RAY_BATCH];
	RayCast batch_rays[ACOUSTIC_RAY_BATCH];
	RayCastBodyCollector* batch_collectors[ACOUSTIC_RAY_BATCH];
	int indices[ACOUSTIC_RAY_BATCH];
	float lengths[ACOUSTIC_RAY_BATCH];
	for (int start = 0; start < count; start += ACOUSTIC_RAY_BATCH) {
		int n = 0;
		for (int i = start; i < count && i < start + ACOUSTIC_RAY_BATCH; i++) {
			hits[i] = {INFINITY, -1, -1, -1, {0.0f, 0.0f, 0.0f}, nullptr};
			if (max_distances[i] <= min_distances[i] || !bounds.IsValid()) continue;
			batch_rays[n] = RayCast(make_jolt_ray(rays[i], min_distances[i], max_distances[i], bounds, lengths[n]));
			batch_collectors[n] = &collectors[n].emplace(locks, batch_rays[n], settings);
			indices[n++] = i;
		}
		if (n) query.CastRays(n, batch_rays, batch_collectors);
		for (int j = 0; j < n; j++) {
			const acoustic_closest_hit& c = *collectors[j];
			if (c.had_hit) {
				const int i = indices[j];
				nvgt_ray_hit& hit = hits[i];
				g_raycast_hit_materials[i] = c.material;
				hit.distance = min_distances[i] + c.fraction * lengths[j];
				hit.normal[0] = c.normal.GetX();
				hit.normal[1] = c.normal.GetY();
				hit.normal[2] = c.normal.GetZ();
				hit.object_index = c.object_index;
				hit.material_index = 0;
				hit.material = &g_raycast_hit_materials[i];
			}
			collectors[j].reset();
		}
	}
}
void jolt_physics_world::any_hits(int count, const nvgt_ray* rays, const float* min_distances, const float* max_distances, unsigned char* occluded) {
	const BroadPhaseQuery& query = system.GetBroadPhaseQuery();
	const BodyLockInterface& locks = system.GetBodyLockInterface();
	const RayCastSettings settings = make_jolt_ray_settings();
	const AABox bounds = system.GetBounds();
	optional<acoustic_any_hit> collectors[ACOUSTIC_RAY_BATCH];
	RayCast batch_rays[ACOUSTIC_RAY_BATCH];
	RayCastBodyCollector* batch_collectors[ACOUSTIC_RAY_BATCH];
	int indices[ACOUSTIC_RAY_BATCH];
	for (int start = 0; start < count; start += ACOUSTIC_RAY_BATCH) {
		int n = 0;
		for (int i = start; i < count && i < start + ACOUSTIC_RAY_BATCH; i++) {
			occluded[i] = max_distances[i] <= min_distances[i] ? 1 : 0; // Rays of no length, such as those Steam Audio passes for paths it has already ruled out, count as occluded.
			if (occluded[i] || !bounds.IsValid()) continue;
			float length;
			batch_rays[n] = RayCast(make_jolt_ray(rays[i], min_distances[i], max_distances[i], bounds, length));
			batch_collectors[n] = &collectors[n].emplace(locks, batch_rays[n], settings);
			indices[n++] = i;
		}
		if (n) query.CastRays(n, batch_rays, batch_collectors);
		for (int j = 0; j < n; j++) {
			if (collectors[j]->had_hit) occluded[indices[j]] = 1;
			collectors[j].reset();
		}
	}
}
static nvgt_raycast_provider* jolt_world_get_raycast_provider(void* world) {
	jolt_physics_world* w = static_cast<jolt_physics_world*>(world);
	w->retain();
	return w;
}

// -- Characters --
// jolt_character owns a JPH::Character, a keyframed body that the script moves by setting its velocity, which Jolt keeps on the ground and out of other bodies. The character's position is the bottom of its shape.
struct jolt_character {
	atomic<int> refcount = 1;
	jolt_physics_world* world;
	Ref<Character> character;
	float max_separation_distance = 0.05f; // Passed to PostSimulation after each world update, contacts within this distance are considered for ground detection.
	jolt_character(jolt_physics_world* world, const Shape* shape, Vec3Arg up, RVec3Arg position, QuatArg rotation, float mass, float friction, ObjectLayer layer) : world(world) {
		world->AddRef();
		CharacterSettings settings;
		settings.mShape = shape;
		settings.mUp = up;
		settings.mSupportingVolume = Plane(up, -1.0e10f);
		settings.mMass = mass;
		settings.mFriction = friction;
		settings.mLayer = layer;
		character = new Character(&settings, position, rotation, 0, &world->system);
		character->AddToPhysicsSystem(EActivation::Activate);
		jolt_body_set_acoustically_transparent(world, character->GetBodyID(), true); // The listener and the character's own sounds are usually inside its shape.
		world->characters.push_back(this);
	}
	~jolt_character() {
		jolt_constraints_remove_body(world, character->GetBodyID());
		character->RemoveFromPhysicsSystem();
		character = nullptr;
		world->characters.erase(std::find(world->characters.begin(), world->characters.end(), this));
		world->Release();
	}
	CharacterBase* base() const { return character.GetPtr(); }
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
};
static void jolt_characters_post_simulation(jolt_physics_world* w) {
	for (jolt_character* c : w->characters) c->character->PostSimulation(c->max_separation_distance);
}
static bool jolt_character_owns_body(jolt_physics_world* w, const BodyID& id) {
	for (jolt_character* c : w->characters) {
		if (c->character->GetBodyID() == id) return true;
	}
	return false;
}
static Vec3 jolt_world_up(jolt_physics_world* w) {
	Vec3 g = w->system.GetGravity();
	return g.IsNearZero() ? Vec3::sAxisY() : -g.Normalized();
}
static bool jolt_character_check_mass(float mass) {
	if (mass > 0.0f && isfinite(mass)) return true;
	jolt_exception("the mass of a character must be a positive number");
	return false;
}
static jolt_character* jolt_character_failed(const char* reason) {
	set_last_error(LAST_ERROR_INVALID_ARGUMENT, string("the character can't be created: ") + reason);
	return nullptr;
}
static jolt_character* jolt_world_is_full() {
	set_last_error(LAST_ERROR_INVALID_STATE, "the character can't be created: the world already holds as many bodies as it can");
	return nullptr;
}
static jolt_character* jolt_character_create(jolt_physics_world* w, jolt_shape_ref* shape, const Vec3& position, const Quat& rotation, float mass, float friction, uint16_t layer) {
	if (!w || !shape || shape->shape->MustBeStatic()) return jolt_character_failed("a world and a shape that can move are needed");
	if (w->system.GetNumBodies() >= w->system.GetMaxBodies()) return jolt_world_is_full(); // Jolt crashes when destroying a character for whose body there was no room.
	if (!jolt_character_check_mass(mass)) return nullptr;
	return new jolt_character(w, shape->shape.GetPtr(), jolt_world_up(w), position, rotation, mass, friction, layer);
}
static jolt_character* jolt_character_create_capsule(jolt_physics_world* w, float height, float radius, const Vec3& position, float mass, float friction, uint16_t layer) { // A capsule standing on the character's position along its up axis, which is derived from the world's gravity.
	if (!jolt_check_shape_size({height, radius}) || !jolt_character_check_mass(mass)) return nullptr;
	if (!w || radius <= 0.0f || height < radius * 2.0f) return jolt_character_failed("a world and a radius above 0 are needed, and the height must be at least twice the radius");
	if (w->system.GetNumBodies() >= w->system.GetMaxBodies()) return jolt_world_is_full();
	Vec3 up = jolt_world_up(w);
	float half_height = height * 0.5f - radius;
	RefConst<Shape> capsule = half_height > 0.0f ? (const Shape*)new CapsuleShape(half_height, radius) : (const Shape*)new SphereShape(radius);
	RefConst<Shape> shape = new RotatedTranslatedShape(up * (height * 0.5f), Quat::sFromTo(Vec3::sAxisY(), up), capsule);
	return new jolt_character(w, shape, up, position, Quat::sIdentity(), mass, friction, layer);
}

// Functions shared by every character type, registered for each through jolt_register_character_base. T must provide CharacterBase* base().
template <class T> static float jolt_character_get_max_slope_angle(const T* c) { return acos(c->base()->GetCosMaxSlopeAngle()); }
template <class T> static void jolt_character_set_max_slope_angle(T* c, float angle) { c->base()->SetMaxSlopeAngle(angle); }
template <class T> static Vec3* jolt_character_get_up(const T* c) { return new_vec3(c->base()->GetUp()); }
template <class T> static void jolt_character_set_up(T* c, const Vec3& up) { c->base()->SetUp(up.Normalized()); }
template <class T> static bool jolt_character_is_slope_too_steep(const T* c, const Vec3& normal) { return c->base()->IsSlopeTooSteep(normal); }
template <class T> static int jolt_character_get_ground_state(const T* c) { return (int)c->base()->GetGroundState(); }
template <class T> static bool jolt_character_get_supported(const T* c) { return c->base()->IsSupported(); }
template <class T> static Vec3* jolt_character_get_ground_position(const T* c) { return new_vec3(Vec3(c->base()->GetGroundPosition())); }
template <class T> static Vec3* jolt_character_get_ground_normal(const T* c) { return new_vec3(c->base()->GetGroundNormal()); }
template <class T> static Vec3* jolt_character_get_ground_velocity(const T* c) { return new_vec3(c->base()->GetGroundVelocity()); }
template <class T> static BodyID jolt_character_get_ground_body(const T* c) { return c->base()->GetGroundBodyID(); }
template <class T> static nvgt_physics_material* jolt_character_get_ground_material(const T* c) {
	const PhysicsMaterial* m = c->base()->GetGroundMaterial();
	if (!m || m == PhysicsMaterial::sDefault.GetPtr()) return nullptr;
	nvgt_physics_material* mat = const_cast<nvgt_physics_material*>(static_cast<const nvgt_physics_material*>(m));
	mat->AddRef();
	return mat;
}
template <class T> static jolt_shape_ref* jolt_character_get_shape(const T* c) { return c->base()->GetShape() ? new jolt_shape_ref(c->base()->GetShape()) : nullptr; }
template <class T> static void jolt_register_character_base(asIScriptEngine* engine, const char* type) {
	engine->RegisterObjectMethod(type, "float get_max_slope_angle() const property", asFUNCTION(jolt_character_get_max_slope_angle<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_max_slope_angle(float radians) property", asFUNCTION(jolt_character_set_max_slope_angle<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_up() const property", asFUNCTION(jolt_character_get_up<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_up(const vector&in up) property", asFUNCTION(jolt_character_set_up<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool is_slope_too_steep(const vector&in normal) const", asFUNCTION(jolt_character_is_slope_too_steep<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_ground_state get_ground_state() const property", asFUNCTION(jolt_character_get_ground_state<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_supported() const property", asFUNCTION(jolt_character_get_supported<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_ground_position() const property", asFUNCTION(jolt_character_get_ground_position<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_ground_normal() const property", asFUNCTION(jolt_character_get_ground_normal<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_ground_velocity() const property", asFUNCTION(jolt_character_get_ground_velocity<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_body_id get_ground_body() const property", asFUNCTION(jolt_character_get_ground_body<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_material@ get_ground_material() const property", asFUNCTION(jolt_character_get_ground_material<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_shape@ get_shape() const property", asFUNCTION(jolt_character_get_shape<T>), asCALL_CDECL_OBJFIRST);
}

// physics_character specific
static BodyID jolt_character_get_body(const jolt_character* c) { return c->character->GetBodyID(); }
static Vec3* jolt_character_get_position(const jolt_character* c) { return new_vec3(Vec3(c->character->GetPosition())); }
static void jolt_character_set_position(jolt_character* c, const Vec3& p) { c->character->SetPosition(p); }
static Quat* jolt_character_get_rotation(const jolt_character* c) { return new_quat(c->character->GetRotation()); }
static void jolt_character_set_rotation(jolt_character* c, const Quat& r) { c->character->SetRotation(r); }
static Vec3* jolt_character_get_center_of_mass_position(const jolt_character* c) { return new_vec3(Vec3(c->character->GetCenterOfMassPosition())); }
static Vec3* jolt_character_get_linear_velocity(const jolt_character* c) { return new_vec3(c->character->GetLinearVelocity()); }
static void jolt_character_set_linear_velocity(jolt_character* c, const Vec3& v) { c->character->SetLinearVelocity(v); }
static void jolt_character_add_linear_velocity(jolt_character* c, const Vec3& v) { c->character->AddLinearVelocity(v); }
static void jolt_character_add_impulse(jolt_character* c, const Vec3& v) { jolt_world_add_impulse(c->world, c->character->GetBodyID(), v); }
static void jolt_character_activate(jolt_character* c) { jolt_world_activate_body(c->world, c->character->GetBodyID()); }
static bool jolt_character_get_acoustically_transparent(const jolt_character* c) { return jolt_body_get_acoustically_transparent(c->world, c->character->GetBodyID()); }
static void jolt_character_set_acoustically_transparent(jolt_character* c, bool transparent) { jolt_body_set_acoustically_transparent(c->world, c->character->GetBodyID(), transparent); }
static uint16_t jolt_character_get_layer(const jolt_character* c) { return c->character->GetLayer(); }
static void jolt_character_set_layer(jolt_character* c, uint16_t layer) { c->character->SetLayer(layer); }
static bool jolt_character_set_shape(jolt_character* c, jolt_shape_ref* shape, float max_penetration_depth) {
	if (!shape || shape->shape->MustBeStatic()) return false;
	const Vec3 center_of_mass = c->character->GetShape()->GetCenterOfMass();
	if (!c->character->SetShape(shape->shape.GetPtr(), max_penetration_depth)) return false;
	jolt_constraints_shape_changed(c->world, c->character->GetBodyID(), shape->shape->GetCenterOfMass() - center_of_mass);
	return true;
}
static jolt_physics_world* jolt_character_get_world(const jolt_character* c) { c->world->AddRef(); return c->world; }

// -- Constraints --
// jolt_constraint is the handle a script has for a JPH::TwoBodyConstraint. A Jolt constraint has pointers to its bodies, so it is let go of as soon as one of them leaves the world or the world is destroyed. The handle then has no constraint anymore, and its functions do nothing.
struct jolt_constraint {
	atomic<int> refcount = 1;
	jolt_physics_world* world = nullptr; // Null once the constraint was removed, not a reference as the world owns its constraints.
	size_t index = 0; // In the list of the world.
	Ref<TwoBodyConstraint> constraint;
	EConstraintSubType type;
	bool collide_connected = false;
	bool broken = false;
	float break_force = 0.0f; // 0 for unbreakable.
	float break_torque = 0.0f;
	explicit jolt_constraint(TwoBodyConstraint* c) : constraint(c), type(c->GetSubType()) {}
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
	// Only for functions that are registered on the class of that type.
	template <class T> T* get() const { return static_cast<T*>(constraint.GetPtr()); }
};
static BodyID jolt_constraint_get_body1(const jolt_constraint* c) { return c->constraint ? c->constraint->GetBody1()->GetID() : BodyID(); }
static BodyID jolt_constraint_get_body2(const jolt_constraint* c) { return c->constraint ? c->constraint->GetBody2()->GetID() : BodyID(); }
static void jolt_constraint_activate(jolt_constraint* c) { // Sleeping bodies would ignore a change until something else wakes them up.
	if (!c->constraint) return;
	jolt_world_activate_body(c->world, jolt_constraint_get_body1(c));
	jolt_world_activate_body(c->world, jolt_constraint_get_body2(c));
}
static void jolt_constraint_count_pair(jolt_constraint* c, bool add) { // Makes the bodies of a constraint without collide_connected ignore each other, or undoes that.
	const BodyID a = jolt_constraint_get_body1(c), b = jolt_constraint_get_body2(c);
	if (a.IsInvalid() || b.IsInvalid()) return; // One is the world.
	auto& pairs = c->world->contact_listener.connected_pairs;
	const uint64_t key = body_pair_key(a.GetIndexAndSequenceNumber(), b.GetIndexAndSequenceNumber());
	if (add) pairs[key]++;
	else {
		auto it = pairs.find(key);
		if (it != pairs.end() && --it->second == 0) pairs.erase(it);
	}
	c->world->system.GetBodyInterface().InvalidateContactCache(a); // Contacts of bodies that don't move are otherwise kept without asking the listener again.
	c->world->system.GetBodyInterface().InvalidateContactCache(b);
}
static void jolt_constraint_remove(jolt_constraint* c) {
	if (!c->world) return;
	jolt_constraint_activate(c);
	if (!c->collide_connected) jolt_constraint_count_pair(c, false);
	c->world->system.RemoveConstraint(c->constraint);
	c->constraint = nullptr;
	auto& constraints = c->world->constraints;
	constraints[c->index] = constraints.back();
	constraints[c->index]->index = c->index;
	constraints.pop_back();
	c->world = nullptr;
	c->Release();
}
void jolt_physics_world::detach_constraints() {
	for (jolt_constraint* c : constraints) {
		system.RemoveConstraint(c->constraint);
		c->constraint = nullptr;
		c->world = nullptr;
		c->Release();
	}
	constraints.clear();
}
static void jolt_constraints_remove_body(jolt_physics_world* w, const BodyID& id) {
	if (id.IsInvalid()) return; // That of the world, for constraints that hold a body in place.
	for (size_t i = w->constraints.size(); i-- > 0;) { // Backwards, as removing one moves the last into its place.
		jolt_constraint* c = w->constraints[i];
		if (jolt_constraint_get_body1(c) == id || jolt_constraint_get_body2(c) == id) jolt_constraint_remove(c);
	}
}
static void jolt_constraints_shape_changed(jolt_physics_world* w, const BodyID& id, Vec3Arg center_of_mass_change) {
	for (jolt_constraint* c : w->constraints) c->constraint->NotifyShapeChanged(id, center_of_mass_change);
}

// The force and torque a constraint needed in the last step to keep its bodies in place. Motors and friction aren't included, as they have limits of their own.
static float jolt_constraint_get_force(const jolt_constraint* c) {
	if (!c->constraint || !c->constraint->GetEnabled() || c->world->last_step_time <= 0.0f) return 0.0f;
	float impulse = 0.0f;
	switch (c->type) {
		case EConstraintSubType::Fixed: impulse = c->get<FixedConstraint>()->GetTotalLambdaPosition().Length(); break;
		case EConstraintSubType::Point: impulse = c->get<PointConstraint>()->GetTotalLambdaPosition().Length(); break;
		case EConstraintSubType::Hinge: impulse = c->get<HingeConstraint>()->GetTotalLambdaPosition().Length(); break;
		case EConstraintSubType::Slider: {
			const Vector<2> sideways = c->get<SliderConstraint>()->GetTotalLambdaPosition();
			impulse = Vec3(sideways[0], sideways[1], c->get<SliderConstraint>()->GetTotalLambdaPositionLimits()).Length();
			break;
		}
		case EConstraintSubType::Cone: impulse = c->get<ConeConstraint>()->GetTotalLambdaPosition().Length(); break;
		case EConstraintSubType::Pulley: impulse = fabs(c->get<PulleyConstraint>()->GetTotalLambdaPosition()); break;
		case EConstraintSubType::SixDOF: impulse = c->get<SixDOFConstraint>()->GetTotalLambdaPosition().Length(); break;
		case EConstraintSubType::Distance: impulse = fabs(c->get<DistanceConstraint>()->GetTotalLambdaPosition()); break;
		default: break;
	}
	return impulse / c->world->last_step_time;
}
static float jolt_constraint_get_torque(const jolt_constraint* c) {
	if (!c->constraint || !c->constraint->GetEnabled() || c->world->last_step_time <= 0.0f) return 0.0f;
	float impulse = 0.0f;
	switch (c->type) {
		case EConstraintSubType::Fixed: impulse = c->get<FixedConstraint>()->GetTotalLambdaRotation().Length(); break;
		case EConstraintSubType::Hinge: {
			const Vector<2> sideways = c->get<HingeConstraint>()->GetTotalLambdaRotation();
			impulse = Vec3(sideways[0], sideways[1], c->get<HingeConstraint>()->GetTotalLambdaRotationLimits()).Length();
			break;
		}
		case EConstraintSubType::Slider: impulse = c->get<SliderConstraint>()->GetTotalLambdaRotation().Length(); break;
		case EConstraintSubType::Cone: impulse = fabs(c->get<ConeConstraint>()->GetTotalLambdaRotation()); break;
		case EConstraintSubType::SixDOF: impulse = c->get<SixDOFConstraint>()->GetTotalLambdaRotation().Length(); break;
		default: break;
	}
	return impulse / c->world->last_step_time;
}
static void jolt_constraints_post_simulation(jolt_physics_world* w) {
	vector<jolt_constraint*> broken;
	for (jolt_constraint* c : w->constraints) {
		if (c->break_force > 0.0f && jolt_constraint_get_force(c) > c->break_force || c->break_torque > 0.0f && jolt_constraint_get_torque(c) > c->break_torque) broken.push_back(c);
	}
	if (broken.empty()) return;
	for (jolt_constraint* c : broken) {
		c->AddRef();
		c->broken = true;
		jolt_constraint_remove(c);
	}
	for (jolt_constraint* c : broken) { // Only once all are removed, as a callback may do anything to the world.
		asIScriptFunction* cb = w->cb_constraint_broken;
		if (cb) {
			asIScriptContext* ctx = asGetActiveContext();
			const bool new_ctx = !ctx || ctx->PushState() < 0;
			if (new_ctx) ctx = g_script_engine->RequestContext();
			if (ctx) {
				cb->AddRef(); // The callback may replace itself.
				if (ctx->Prepare(cb) >= 0) {
					ctx->SetArgObject(0, c);
					ctx->Execute();
				}
				end_nested_call(ctx, new_ctx);
				cb->Release();
			}
		}
		c->Release();
	}
}
static void jolt_world_set_constraint_listener(jolt_physics_world* w, asIScriptFunction* on_broken) {
	if (w->cb_constraint_broken) w->cb_constraint_broken->Release();
	w->cb_constraint_broken = on_broken;
}
static uint32_t jolt_world_get_num_constraints(jolt_physics_world* w) { return (uint32_t)w->constraints.size(); }
static CScriptArray* jolt_world_get_constraints(jolt_physics_world* w, const BodyID& body) {
	CScriptArray* array = CScriptArray::Create(g_script_engine->GetTypeInfoByDecl("array<physics_constraint@>"));
	for (jolt_constraint* c : w->constraints) {
		if (body.IsInvalid() || jolt_constraint_get_body1(c) == body || jolt_constraint_get_body2(c) == body) array->InsertLast(&c);
	}
	return array;
}

// Creation. An invalid id stands for the world, so that a body can be attached to a place.
static Body* jolt_constraint_find_body(jolt_physics_world* w, const BodyID& id) {
	if (id.IsInvalid()) return &Body::sFixedToWorld;
	if (jolt_soft_body_refuse(w, id, "be attached to a constraint, but its vertices can be pinned and moved")) return nullptr;
	Body* body = w->system.GetBodyLockInterfaceNoLock().TryGetBody(id);
	if (body && body->IsInBroadPhase()) return body;
	jolt_exception("a body given to a constraint is not in this world");
	return nullptr;
}
static bool jolt_constraint_find_bodies(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, Body*& body1, Body*& body2) {
	if (id1 == id2) {
		jolt_exception(id1.IsInvalid() ? "at least one of the bodies of a constraint must be valid" : "a constraint can't connect a body to itself");
		return false;
	}
	return (body1 = jolt_constraint_find_body(w, id1)) && (body2 = jolt_constraint_find_body(w, id2));
}
static bool jolt_constraint_check_point(const Vec3& point) {
	if (jolt_is_finite(point)) return true;
	jolt_exception("the point of a constraint is not valid");
	return false;
}
static bool jolt_constraint_check_axis(const Vec3& axis) {
	if (jolt_is_in_range(axis, 1.0e15f) && axis.LengthSq() > 1.0e-12f) return true;
	jolt_exception("the axis of a constraint must be a direction, not zero or invalid");
	return false;
}
static bool jolt_constraint_check_setting(float value, const char* name) {
	if (value >= 0.0f && isfinite(value)) return true;
	jolt_exception(string(name) + " must be a number that is not negative");
	return false;
}
static bool jolt_constraint_check_target(float value, const char* name) {
	if (isfinite(value)) return true;
	jolt_exception(string(name) + " is not a valid number");
	return false;
}
static bool jolt_hinge_check_limits(float& min_limit, float& max_limit) {
	if (!(min_limit >= -JPH_PI - 1.0e-4f && min_limit <= 0.0f && max_limit >= 0.0f && max_limit <= JPH_PI + 1.0e-4f)) {
		jolt_exception("the minimum limit of a hinge must be between -pi and 0, and the maximum between 0 and pi");
		return false;
	}
	min_limit = max(min_limit, -JPH_PI); // Pi that was rounded by the script must not count as a limit.
	max_limit = min(max_limit, JPH_PI);
	return true;
}
static bool jolt_slider_check_limits(float min_limit, float max_limit) {
	if (min_limit <= 0.0f && max_limit >= 0.0f && isfinite(min_limit) && isfinite(max_limit)) return true;
	jolt_exception("the minimum limit of a slider must not be greater than 0, and the maximum not less");
	return false;
}
static jolt_constraint* jolt_world_add_constraint(jolt_physics_world* w, TwoBodyConstraint* constraint) {
	jolt_constraint* c = new jolt_constraint(constraint);
	c->world = w;
	c->index = w->constraints.size();
	w->constraints.push_back(c);
	c->AddRef();
	w->system.AddConstraint(constraint);
	jolt_constraint_count_pair(c, true);
	jolt_constraint_activate(c);
	return c;
}
static Vec3 jolt_constraint_anchor(const Body* body1, const Body* body2) { // Where to hold bodies whose constraint has no point of its own: the center of mass that can move, or a point between two, nearer to the lighter body.
	const float mass1 = body1->IsDynamic() ? body1->GetMotionProperties()->GetInverseMass() : 0.0f, mass2 = body2->IsDynamic() ? body2->GetMotionProperties()->GetInverseMass() : 0.0f;
	if (mass1 + mass2 <= 0.0f) return body2 != &Body::sFixedToWorld ? body2->GetCenterOfMassPosition() : body1->GetCenterOfMassPosition();
	return (mass1 * body1->GetCenterOfMassPosition() + mass2 * body2->GetCenterOfMassPosition()) / (mass1 + mass2);
}
static jolt_constraint* jolt_world_create_fixed_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2)) return nullptr;
	FixedConstraintSettings settings;
	settings.mPoint1 = settings.mPoint2 = jolt_constraint_anchor(body1, body2);
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static jolt_constraint* jolt_world_create_point_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& point) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2) || !jolt_constraint_check_point(point)) return nullptr;
	PointConstraintSettings settings;
	settings.mPoint1 = settings.mPoint2 = point;
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static jolt_constraint* jolt_world_create_hinge_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& point, const Vec3& axis, float min_limit, float max_limit) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2) || !jolt_constraint_check_point(point) || !jolt_constraint_check_axis(axis) || !jolt_hinge_check_limits(min_limit, max_limit)) return nullptr;
	HingeConstraintSettings settings;
	settings.mPoint1 = settings.mPoint2 = point;
	settings.mHingeAxis1 = settings.mHingeAxis2 = axis.Normalized();
	settings.mNormalAxis1 = settings.mNormalAxis2 = settings.mHingeAxis1.GetNormalizedPerpendicular();
	settings.mLimitsMin = min_limit;
	settings.mLimitsMax = max_limit;
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static jolt_constraint* jolt_world_create_slider_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& axis, float min_limit, float max_limit) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2) || !jolt_constraint_check_axis(axis) || !jolt_slider_check_limits(min_limit, max_limit)) return nullptr;
	SliderConstraintSettings settings;
	settings.mPoint1 = settings.mPoint2 = jolt_constraint_anchor(body1, body2);
	settings.SetSliderAxis(axis.Normalized());
	settings.mLimitsMin = min_limit;
	settings.mLimitsMax = max_limit;
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static bool jolt_distance_check(float& min_distance, float& max_distance, float current) {
	if (min_distance < 0.0f) min_distance = max_distance < 0.0f ? current : min(current, max_distance);
	if (max_distance < 0.0f) max_distance = max(current, min_distance);
	if (min_distance <= max_distance && isfinite(max_distance)) return true;
	jolt_exception("the minimum distance of a constraint must not be greater than the maximum");
	return false;
}
static jolt_constraint* jolt_world_create_distance_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& point1, const Vec3& point2, float min_distance, float max_distance) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2) || !jolt_constraint_check_point(point1) || !jolt_constraint_check_point(point2) || !jolt_distance_check(min_distance, max_distance, (point2 - point1).Length())) return nullptr;
	DistanceConstraintSettings settings;
	settings.mPoint1 = point1;
	settings.mPoint2 = point2;
	settings.mMinDistance = min_distance;
	settings.mMaxDistance = max_distance;
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static bool jolt_cone_check_angle(float& max_angle) {
	if (!(max_angle >= 0.0f && max_angle <= JPH_PI + 1.0e-4f)) {
		jolt_exception("the angle of a cone must be between 0 and pi");
		return false;
	}
	max_angle = min(max_angle, JPH_PI);
	return true;
}
static jolt_constraint* jolt_world_create_cone_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& point, const Vec3& axis, float max_angle) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2) || !jolt_constraint_check_point(point) || !jolt_constraint_check_axis(axis) || !jolt_cone_check_angle(max_angle)) return nullptr;
	ConeConstraintSettings settings;
	settings.mPoint1 = settings.mPoint2 = point;
	settings.mTwistAxis1 = settings.mTwistAxis2 = axis.Normalized();
	settings.mHalfConeAngle = max_angle;
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static jolt_constraint* jolt_world_create_pulley_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& point1, const Vec3& point2, const Vec3& fixed_point1, const Vec3& fixed_point2, float ratio, float min_length, float max_length) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2)) return nullptr;
	for (const Vec3* point : {&point1, &point2, &fixed_point1, &fixed_point2}) {
		if (!jolt_constraint_check_point(*point)) return nullptr;
	}
	if (!(ratio > 0.0f) || !isfinite(ratio)) {
		jolt_exception("the ratio of a pulley must be a positive number");
		return nullptr;
	}
	const float length1 = (point1 - fixed_point1).Length(), length2 = (point2 - fixed_point2).Length();
	if (!(length1 > 0.0f && length2 > 0.0f)) { // The rope would have no direction to pull in.
		jolt_exception("the bodies of a pulley must not be at its fixed points");
		return nullptr;
	}
	if (!jolt_distance_check(min_length, max_length, length1 + ratio * length2)) return nullptr;
	PulleyConstraintSettings settings;
	settings.mBodyPoint1 = point1;
	settings.mBodyPoint2 = point2;
	settings.mFixedPoint1 = fixed_point1;
	settings.mFixedPoint2 = fixed_point2;
	settings.mRatio = ratio;
	settings.mMinLength = min_length;
	settings.mMaxLength = max_length;
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}
static jolt_constraint* jolt_world_create_six_axis_constraint(jolt_physics_world* w, const BodyID& id1, const BodyID& id2, const Vec3& point, const Vec3& axis_x, const Vec3& axis_y) {
	Body *body1, *body2;
	if (!jolt_constraint_find_bodies(w, id1, id2, body1, body2) || !jolt_constraint_check_point(point) || !jolt_constraint_check_axis(axis_x) || !jolt_constraint_check_axis(axis_y)) return nullptr;
	const Vec3 x = axis_x.Normalized();
	Vec3 y = axis_y.Normalized();
	y -= x.Dot(y) * x;
	if (y.LengthSq() < 1.0e-6f) {
		jolt_exception("the axes of a constraint must point in different directions");
		return nullptr;
	}
	SixDOFConstraintSettings settings;
	settings.mPosition1 = settings.mPosition2 = point;
	settings.mAxisX1 = settings.mAxisX2 = x;
	settings.mAxisY1 = settings.mAxisY2 = y.Normalized();
	settings.mSwingType = ESwingType::Pyramid; // A cone could only have limits that are the same in both directions.
	for (int i = 0; i < SixDOFConstraintSettings::Num; i++) settings.MakeFixedAxis((SixDOFConstraintSettings::EAxis)i);
	return jolt_world_add_constraint(w, settings.Create(*body1, *body2));
}

// Functions of every constraint
static jolt_physics_world* jolt_constraint_get_world(const jolt_constraint* c) { if (c->world) c->world->AddRef(); return c->world; }
static int jolt_constraint_get_type(const jolt_constraint* c) { return (int)c->type; }
static bool jolt_constraint_get_is_valid(const jolt_constraint* c) { return c->world != nullptr; }
static bool jolt_constraint_get_broken(const jolt_constraint* c) { return c->broken; }
static Vec3* jolt_constraint_get_point1(const jolt_constraint* c) { return new_vec3(c->constraint ? c->constraint->GetBody1()->GetCenterOfMassTransform() * c->constraint->GetConstraintToBody1Matrix().GetTranslation() : Vec3::sZero()); }
static Vec3* jolt_constraint_get_point2(const jolt_constraint* c) { return new_vec3(c->constraint ? c->constraint->GetBody2()->GetCenterOfMassTransform() * c->constraint->GetConstraintToBody2Matrix().GetTranslation() : Vec3::sZero()); }
static bool jolt_constraint_get_enabled(const jolt_constraint* c) { return c->constraint && c->constraint->GetEnabled(); }
static void jolt_constraint_set_enabled(jolt_constraint* c, bool enabled) {
	if (!c->constraint || c->constraint->GetEnabled() == enabled) return;
	c->constraint->SetEnabled(enabled);
	c->constraint->ResetWarmStart(); // The impulses from before are meaningless by now.
	jolt_constraint_activate(c);
}
static bool jolt_constraint_get_collide_connected(const jolt_constraint* c) { return c->collide_connected; }
static void jolt_constraint_set_collide_connected(jolt_constraint* c, bool collide) {
	if (!c->constraint || c->collide_connected == collide) return;
	c->collide_connected = collide;
	jolt_constraint_count_pair(c, !collide);
	jolt_constraint_activate(c);
}
static float jolt_constraint_get_break_force(const jolt_constraint* c) { return c->break_force; }
static void jolt_constraint_set_break_force(jolt_constraint* c, float v) { if (jolt_constraint_check_setting(v, "break_force")) c->break_force = v; }
static float jolt_constraint_get_break_torque(const jolt_constraint* c) { return c->break_torque; }
static void jolt_constraint_set_break_torque(jolt_constraint* c, float v) { if (jolt_constraint_check_setting(v, "break_torque")) c->break_torque = v; }

// The motor, friction and limits, which hinges and sliders have in common. Jolt has the same functions with other names for the two, which these give one name.
static float jolt_joint_get_friction(const HingeConstraint* c) { return c->GetMaxFrictionTorque(); }
static float jolt_joint_get_friction(const SliderConstraint* c) { return c->GetMaxFrictionForce(); }
static void jolt_joint_set_friction(HingeConstraint* c, float v) { c->SetMaxFrictionTorque(v); }
static void jolt_joint_set_friction(SliderConstraint* c, float v) { c->SetMaxFrictionForce(v); }
static float jolt_joint_get_motor_limit(const HingeConstraint* c) { return c->GetMotorSettings().mMaxTorqueLimit; }
static float jolt_joint_get_motor_limit(const SliderConstraint* c) { return c->GetMotorSettings().mMaxForceLimit; }
static void jolt_joint_set_motor_limit(HingeConstraint* c, float v) { c->GetMotorSettings().SetTorqueLimit(v); }
static void jolt_joint_set_motor_limit(SliderConstraint* c, float v) { c->GetMotorSettings().SetForceLimit(v); }
static float jolt_joint_get_current(const HingeConstraint* c) { return c->GetCurrentAngle(); }
static float jolt_joint_get_current(const SliderConstraint* c) { return c->GetCurrentPosition(); }
static float jolt_joint_get_target(const HingeConstraint* c) { return c->GetTargetAngle(); }
static float jolt_joint_get_target(const SliderConstraint* c) { return c->GetTargetPosition(); }
static void jolt_joint_set_target(HingeConstraint* c, float v) { c->SetTargetAngle(v); }
static void jolt_joint_set_target(SliderConstraint* c, float v) { c->SetTargetPosition(v); }
static float jolt_joint_get_target_velocity(const HingeConstraint* c) { return c->GetTargetAngularVelocity(); }
static float jolt_joint_get_target_velocity(const SliderConstraint* c) { return c->GetTargetVelocity(); }
static void jolt_joint_set_target_velocity(HingeConstraint* c, float v) { c->SetTargetAngularVelocity(v); }
static void jolt_joint_set_target_velocity(SliderConstraint* c, float v) { c->SetTargetVelocity(v); }
static bool jolt_joint_check_limits(HingeConstraint*, float& min_limit, float& max_limit) { return jolt_hinge_check_limits(min_limit, max_limit); }
static bool jolt_joint_check_limits(SliderConstraint*, float& min_limit, float& max_limit) { return jolt_slider_check_limits(min_limit, max_limit); }

template <class T, float (*getter)(const T*)> static float jolt_joint_get(const jolt_constraint* c) { return c->constraint ? getter(c->get<T>()) : 0.0f; }
template <class T, float (*getter)(const T*), void (*setter)(T*, float), bool may_be_negative> static void jolt_joint_set(jolt_constraint* c, float v) {
	if (may_be_negative ? !jolt_constraint_check_target(v, "the target of a motor") : !jolt_constraint_check_setting(v, "this setting of a constraint")) return;
	if (!c->constraint) return;
	const float previous = getter(c->get<T>());
	setter(c->get<T>(), v);
	if (getter(c->get<T>()) != previous) jolt_constraint_activate(c);
}
template <class T> static float jolt_joint_get_min_limit(const jolt_constraint* c) { return c->constraint ? c->get<T>()->GetLimitsMin() : 0.0f; }
template <class T> static float jolt_joint_get_max_limit(const jolt_constraint* c) { return c->constraint ? c->get<T>()->GetLimitsMax() : 0.0f; }
template <class T> static bool jolt_joint_get_has_limits(const jolt_constraint* c) { return c->constraint && c->get<T>()->HasLimits(); }
template <class T> static void jolt_joint_set_limits(jolt_constraint* c, float min_limit, float max_limit) {
	if (!jolt_joint_check_limits((T*)nullptr, min_limit, max_limit) || !c->constraint) return;
	c->get<T>()->SetLimits(min_limit, max_limit);
	jolt_joint_set_target(c->get<T>(), jolt_joint_get_target(c->get<T>())); // Moves the target of the motor into the new limits.
	jolt_constraint_activate(c);
}
template <class T> static int jolt_joint_get_motor_state(const jolt_constraint* c) { return c->constraint ? (int)c->get<T>()->GetMotorState() : (int)EMotorState::Off; }
template <class T> static void jolt_joint_set_motor_state(jolt_constraint* c, int state) {
	if (state < (int)EMotorState::Off || state > (int)EMotorState::PositionAndVelocity) {
		jolt_exception("invalid motor state");
		return;
	}
	if (!c->constraint || (int)c->get<T>()->GetMotorState() == state) return;
	c->get<T>()->SetMotorState((EMotorState)state);
	jolt_constraint_activate(c);
}
template <class T> static SpringSettings& jolt_limits_spring(T* c) { return c->GetLimitsSpringSettings(); }
template <class T> static SpringSettings& jolt_motor_spring(T* c) { return c->GetMotorSettings().mSpringSettings; }
template <class T, SpringSettings& (*spring)(T*)> static float jolt_spring_get_frequency(const jolt_constraint* c) { return c->constraint ? spring(c->get<T>()).mFrequency : 0.0f; }
template <class T, SpringSettings& (*spring)(T*)> static void jolt_spring_set_frequency(jolt_constraint* c, float v) {
	if (!jolt_constraint_check_setting(v, "the frequency of a spring") || !c->constraint || spring(c->get<T>()).mFrequency == v) return;
	spring(c->get<T>()).mFrequency = v;
	jolt_constraint_activate(c);
}
template <class T, SpringSettings& (*spring)(T*)> static float jolt_spring_get_damping(const jolt_constraint* c) { return c->constraint ? spring(c->get<T>()).mDamping : 0.0f; }
template <class T, SpringSettings& (*spring)(T*)> static void jolt_spring_set_damping(jolt_constraint* c, float v) {
	if (!jolt_constraint_check_setting(v, "the damping of a spring") || !c->constraint || spring(c->get<T>()).mDamping == v) return;
	spring(c->get<T>()).mDamping = v;
	jolt_constraint_activate(c);
}

// physics_distance_constraint specific
static float jolt_distance_constraint_get_distance(const jolt_constraint* c) {
	if (!c->constraint) return 0.0f;
	const TwoBodyConstraint* d = c->constraint;
	return (d->GetBody2()->GetCenterOfMassTransform() * d->GetConstraintToBody2Matrix().GetTranslation() - d->GetBody1()->GetCenterOfMassTransform() * d->GetConstraintToBody1Matrix().GetTranslation()).Length();
}
static float jolt_distance_constraint_get_min_distance(const jolt_constraint* c) { return c->constraint ? c->get<DistanceConstraint>()->GetMinDistance() : 0.0f; }
static float jolt_distance_constraint_get_max_distance(const jolt_constraint* c) { return c->constraint ? c->get<DistanceConstraint>()->GetMaxDistance() : 0.0f; }
static void jolt_distance_constraint_set_limits(jolt_constraint* c, float min_distance, float max_distance) {
	if (!jolt_distance_check(min_distance, max_distance, jolt_distance_constraint_get_distance(c)) || !c->constraint) return;
	c->get<DistanceConstraint>()->SetDistance(min_distance, max_distance);
	jolt_constraint_activate(c);
}

// physics_cone_constraint specific
static float jolt_cone_constraint_get_angle(const jolt_constraint* c) {
	if (!c->constraint) return 0.0f;
	const Vec3 axis1 = c->constraint->GetBody1()->GetRotation() * c->constraint->GetConstraintToBody1Matrix().GetAxisX(), axis2 = c->constraint->GetBody2()->GetRotation() * c->constraint->GetConstraintToBody2Matrix().GetAxisX();
	return atan2(axis1.Cross(axis2).Length(), axis1.Dot(axis2));
}
static float jolt_cone_constraint_get_max_angle(const jolt_constraint* c) { return c->constraint ? ACos(c->get<ConeConstraint>()->GetCosHalfConeAngle()) : 0.0f; }
static void jolt_cone_constraint_set_max_angle(jolt_constraint* c, float max_angle) {
	if (!jolt_cone_check_angle(max_angle) || !c->constraint) return;
	c->get<ConeConstraint>()->SetHalfConeAngle(max_angle);
	jolt_constraint_activate(c);
}

// physics_pulley_constraint specific
static Ref<PulleyConstraintSettings> jolt_pulley_constraint_settings(const jolt_constraint* c) { return static_cast<PulleyConstraintSettings*>(c->constraint->GetConstraintSettings().GetPtr()); } // The only way to get at the ratio and the fixed points.
static float jolt_pulley_constraint_get_length(const jolt_constraint* c) { // Jolt's own is that of the last update.
	if (!c->constraint) return 0.0f;
	const Ref<PulleyConstraintSettings> settings = jolt_pulley_constraint_settings(c);
	return (c->constraint->GetBody1()->GetCenterOfMassTransform() * settings->mBodyPoint1 - settings->mFixedPoint1).Length() + settings->mRatio * (c->constraint->GetBody2()->GetCenterOfMassTransform() * settings->mBodyPoint2 - settings->mFixedPoint2).Length();
}
static float jolt_pulley_constraint_get_ratio(const jolt_constraint* c) { return c->constraint ? jolt_pulley_constraint_settings(c)->mRatio : 0.0f; }
static Vec3* jolt_pulley_constraint_get_fixed_point1(const jolt_constraint* c) { return new_vec3(c->constraint ? jolt_pulley_constraint_settings(c)->mFixedPoint1 : Vec3::sZero()); }
static Vec3* jolt_pulley_constraint_get_fixed_point2(const jolt_constraint* c) { return new_vec3(c->constraint ? jolt_pulley_constraint_settings(c)->mFixedPoint2 : Vec3::sZero()); }
static float jolt_pulley_constraint_get_min_length(const jolt_constraint* c) { return c->constraint ? c->get<PulleyConstraint>()->GetMinLength() : 0.0f; }
static float jolt_pulley_constraint_get_max_length(const jolt_constraint* c) { return c->constraint ? c->get<PulleyConstraint>()->GetMaxLength() : 0.0f; }
static void jolt_pulley_constraint_set_limits(jolt_constraint* c, float min_length, float max_length) {
	if (!jolt_distance_check(min_length, max_length, jolt_pulley_constraint_get_length(c)) || !c->constraint) return;
	c->get<PulleyConstraint>()->SetLength(min_length, max_length);
	jolt_constraint_activate(c);
}

// physics_six_axis_constraint specific
using six_axis = SixDOFConstraint::EAxis;
static bool jolt_six_axis_check(int axis) {
	if (axis >= 0 && axis < six_axis::Num) return true;
	jolt_exception("invalid axis");
	return false;
}
static bool jolt_six_axis_is_rotation(int axis) { return axis >= six_axis::RotationX; }
static void jolt_six_axis_apply_limits(jolt_constraint* c, int axis, float min_limit, float max_limit) { // Jolt only sets those of three axes at once.
	SixDOFConstraint* s = c->get<SixDOFConstraint>();
	const bool rotation = jolt_six_axis_is_rotation(axis);
	Vec3 min_limits = rotation ? s->GetRotationLimitsMin() : s->GetTranslationLimitsMin(), max_limits = rotation ? s->GetRotationLimitsMax() : s->GetTranslationLimitsMax();
	min_limits.SetComponent(axis % 3, min_limit);
	max_limits.SetComponent(axis % 3, max_limit);
	if (rotation) {
		s->SetRotationLimits(min_limits, max_limits);
		s->SetTargetOrientationCS(s->GetTargetOrientationCS()); // Moves the target of the motors into the new limits.
	} else s->SetTranslationLimits(min_limits, max_limits);
	jolt_constraint_activate(c);
}
static void jolt_six_axis_set_limits(jolt_constraint* c, int axis, float min_limit, float max_limit) {
	if (!jolt_six_axis_check(axis)) return;
	if (jolt_six_axis_is_rotation(axis)) {
		if (!(min_limit >= -JPH_PI - 1.0e-4f && min_limit <= 0.0f && max_limit >= 0.0f && max_limit <= JPH_PI + 1.0e-4f)) {
			jolt_exception("the minimum limit of a rotation must be between -pi and 0, and the maximum between 0 and pi");
			return;
		}
	} else if (!(min_limit <= max_limit) || !isfinite(min_limit) || !isfinite(max_limit)) {
		jolt_exception("the minimum limit of an axis must not be greater than the maximum");
		return;
	}
	if (c->constraint) jolt_six_axis_apply_limits(c, axis, min_limit, max_limit);
}
static void jolt_six_axis_set_free(jolt_constraint* c, int axis) { if (jolt_six_axis_check(axis) && c->constraint) jolt_six_axis_apply_limits(c, axis, -FLT_MAX, FLT_MAX); }
static void jolt_six_axis_set_fixed(jolt_constraint* c, int axis) { if (jolt_six_axis_check(axis) && c->constraint) jolt_six_axis_apply_limits(c, axis, 0.0f, 0.0f); }
static bool jolt_six_axis_is_free(const jolt_constraint* c, int axis) { return jolt_six_axis_check(axis) && c->constraint && c->get<SixDOFConstraint>()->IsFreeAxis((six_axis)axis); }
static bool jolt_six_axis_is_fixed(const jolt_constraint* c, int axis) { return jolt_six_axis_check(axis) && c->constraint && c->get<SixDOFConstraint>()->IsFixedAxis((six_axis)axis); }
static float jolt_six_axis_get_min_limit(const jolt_constraint* c, int axis) { return jolt_six_axis_check(axis) && c->constraint ? c->get<SixDOFConstraint>()->GetLimitsMin((six_axis)axis) : 0.0f; }
static float jolt_six_axis_get_max_limit(const jolt_constraint* c, int axis) { return jolt_six_axis_check(axis) && c->constraint ? c->get<SixDOFConstraint>()->GetLimitsMax((six_axis)axis) : 0.0f; }
static void jolt_six_axis_set_limits_spring(jolt_constraint* c, int axis, float frequency, float damping) {
	if (!jolt_six_axis_check(axis) || !jolt_constraint_check_setting(frequency, "the frequency of a spring") || !jolt_constraint_check_setting(damping, "the damping of a spring")) return;
	if (jolt_six_axis_is_rotation(axis)) {
		jolt_exception("only the limits of a translation can have a spring");
		return;
	}
	if (!c->constraint) return;
	c->get<SixDOFConstraint>()->SetLimitsSpringSettings((six_axis)axis, SpringSettings(ESpringMode::FrequencyAndDamping, frequency, damping));
	c->constraint->ResetWarmStart(); // Jolt may solve the translation in another way now.
	jolt_constraint_activate(c);
}
static float jolt_six_axis_get_max_friction(const jolt_constraint* c, int axis) { return jolt_six_axis_check(axis) && c->constraint ? c->get<SixDOFConstraint>()->GetMaxFriction((six_axis)axis) : 0.0f; }
static void jolt_six_axis_set_max_friction(jolt_constraint* c, int axis, float friction) {
	if (!jolt_six_axis_check(axis) || !jolt_constraint_check_setting(friction, "the friction of a constraint") || !c->constraint) return;
	c->get<SixDOFConstraint>()->SetMaxFriction((six_axis)axis, friction);
	jolt_constraint_activate(c);
}
static int jolt_six_axis_get_motor_state(const jolt_constraint* c, int axis) { return jolt_six_axis_check(axis) && c->constraint ? (int)c->get<SixDOFConstraint>()->GetMotorState((six_axis)axis) : (int)EMotorState::Off; }
static void jolt_six_axis_set_motor_state(jolt_constraint* c, int axis, int state) {
	if (!jolt_six_axis_check(axis)) return;
	if (state < (int)EMotorState::Off || state > (int)EMotorState::PositionAndVelocity) {
		jolt_exception("invalid motor state");
		return;
	}
	if (!c->constraint) return;
	c->get<SixDOFConstraint>()->SetMotorState((six_axis)axis, (EMotorState)state);
	jolt_constraint_activate(c);
}
static void jolt_six_axis_set_motor_spring(jolt_constraint* c, int axis, float frequency, float damping) {
	if (!jolt_six_axis_check(axis) || !jolt_constraint_check_setting(frequency, "the frequency of a spring") || !jolt_constraint_check_setting(damping, "the damping of a spring") || !c->constraint) return;
	c->get<SixDOFConstraint>()->GetMotorSettings((six_axis)axis).mSpringSettings = SpringSettings(ESpringMode::FrequencyAndDamping, frequency, damping);
	jolt_constraint_activate(c);
}
static float jolt_six_axis_get_max_motor_force(const jolt_constraint* c, int axis) {
	if (!jolt_six_axis_check(axis) || !c->constraint) return 0.0f;
	const MotorSettings& motor = c->get<SixDOFConstraint>()->GetMotorSettings((six_axis)axis);
	return jolt_six_axis_is_rotation(axis) ? motor.mMaxTorqueLimit : motor.mMaxForceLimit;
}
static void jolt_six_axis_set_max_motor_force(jolt_constraint* c, int axis, float force) {
	if (!jolt_six_axis_check(axis) || !jolt_constraint_check_setting(force, "the force of a motor") || !c->constraint) return;
	MotorSettings& motor = c->get<SixDOFConstraint>()->GetMotorSettings((six_axis)axis);
	if (jolt_six_axis_is_rotation(axis)) motor.SetTorqueLimit(force);
	else motor.SetForceLimit(force);
	jolt_constraint_activate(c);
}
static Vec3* jolt_six_axis_get_position(const jolt_constraint* c) {
	if (!c->constraint) return new_vec3(Vec3::sZero());
	const Mat44 frame1 = c->constraint->GetBody1()->GetCenterOfMassTransform() * c->constraint->GetConstraintToBody1Matrix(), frame2 = c->constraint->GetBody2()->GetCenterOfMassTransform() * c->constraint->GetConstraintToBody2Matrix();
	return new_vec3(frame1.InversedRotationTranslation() * frame2.GetTranslation());
}
static Vec3* jolt_six_axis_get_angles(const jolt_constraint* c) { // The same angles that the limits apply to.
	if (!c->constraint) return new_vec3(Vec3::sZero());
	Quat swing, twist;
	c->get<SixDOFConstraint>()->GetRotationInConstraintSpace().GetSwingTwist(swing, twist);
	swing = swing.EnsureWPositive();
	twist = twist.EnsureWPositive();
	return new_vec3(2.0f * atan2(twist.GetX(), twist.GetW()), 2.0f * atan2(swing.GetY(), swing.GetW()), 2.0f * atan2(swing.GetZ(), swing.GetW()));
}
template <Vec3 (SixDOFConstraint::*getter)() const> static Vec3* jolt_six_axis_get_target(const jolt_constraint* c) { return new_vec3(c->constraint ? (c->get<SixDOFConstraint>()->*getter)() : Vec3::sZero()); }
template <void (SixDOFConstraint::*setter)(Vec3Arg)> static void jolt_six_axis_set_target(jolt_constraint* c, const Vec3& target) {
	if (!jolt_is_finite(target)) {
		jolt_exception("the target of a motor is not valid");
		return;
	}
	if (!c->constraint) return;
	(c->get<SixDOFConstraint>()->*setter)(target);
	jolt_constraint_activate(c);
}
static Quat* jolt_six_axis_get_target_rotation(const jolt_constraint* c) { return new_quat(c->constraint ? c->get<SixDOFConstraint>()->GetTargetOrientationCS() : Quat::sIdentity()); }
static void jolt_six_axis_set_target_rotation(jolt_constraint* c, const Quat& target) {
	if (!isfinite(target.LengthSq()) || target.LengthSq() < 1.0e-6f) {
		jolt_exception("the target of a motor is not valid");
		return;
	}
	if (!c->constraint) return;
	c->get<SixDOFConstraint>()->SetTargetOrientationCS(target.Normalized());
	jolt_constraint_activate(c);
}

// Casts
template <EConstraintSubType type> static jolt_constraint* jolt_constraint_downcast(jolt_constraint* c) {
	if (!c || c->type != type) return nullptr;
	c->AddRef(); return c;
}

// -- Vehicles --
// The settings of a wheel, which a script fills in before it creates a vehicle.
struct jolt_wheel_settings {
	atomic<int> refcount = 1;
	Vec3 position = Vec3::sZero();
	float radius = 0.3f, width = 0.1f, mass = 20.0f;
	float suspension_min_length = 0.3f, suspension_max_length = 0.5f, suspension_frequency = 1.5f, suspension_damping = 0.5f;
	float max_steer_angle = 0.0f, max_brake_torque = 1500.0f, max_hand_brake_torque = 0.0f, friction = 1.0f;
	bool driven = false;
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
};
static jolt_wheel_settings* jolt_wheel_settings_factory() { return new jolt_wheel_settings(); }
static jolt_wheel_settings* jolt_wheel_settings_factory_position(const Vec3& position) {
	jolt_wheel_settings* s = new jolt_wheel_settings();
	s->position = position;
	return s;
}

// The handle a script has for a JPH::VehicleConstraint, which has a pointer to its body. As with jolt_constraint, it does nothing anymore once the body has left the world.
struct jolt_vehicle : public BodyFilter {
	struct wheel_state { // Of the last update. What a wheel stands on may be destroyed before the script asks for it.
		RefConst<PhysicsMaterial> material;
		float slip = 0.0f;
		bool on_ground = false;
	};
	atomic<int> refcount = 1;
	jolt_physics_world* world = nullptr; // Null once the vehicle was removed, not a reference.
	Ref<VehicleConstraint> constraint;
	vector<wheel_state> wheels;
	vector<float> frictions; // Read by the threads of the update, which the script only changes between updates.
	float throttle = 0.0f, steering = 0.0f, brake = 0.0f, hand_brake = 0.0f;
	float direction = 0.0f; // Which way the automatic gearbox last drove.
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
	Body* body() const { return constraint->GetVehicleBody(); }
	WheeledVehicleController* controller() const { return static_cast<WheeledVehicleController*>(constraint->GetController()); }
	VehicleEngine& engine() const { return controller()->GetEngine(); }
	VehicleTransmission& transmission() const { return controller()->GetTransmission(); }
	const WheelWV* wheel(uint32_t index) const { return static_cast<const WheelWV*>(constraint->GetWheel(index)); }
	float speed() const { return body()->GetLinearVelocity().Dot(body()->GetRotation() * constraint->GetLocalForward()); }
	// What the wheels can stand on: not the vehicle itself, nor what is attached to it.
	bool ShouldCollide(const BodyID& id) const override {
		const BodyID own = body()->GetID();
		const auto& pairs = world->contact_listener.connected_pairs;
		return id != own && (pairs.empty() || !pairs.count(body_pair_key(id.GetIndexAndSequenceNumber(), own.GetIndexAndSequenceNumber())));
	}
	bool ShouldCollideLocked(const Body& ground) const override { return !ground.IsSoftBody(); } // Jolt applies the forces of wheels to the whole body they stand on, which a soft one ignores.
	void apply_input() { // Runs before each step, in one of the threads of the update.
		float forward = throttle, brakes = brake;
		if (transmission().mMode != ETransmissionMode::Auto) forward = max(forward, 0.0f);
		else if (forward != 0.0f) { // As in most games, the throttle brakes first if the vehicle still rolls the other way.
			const float wanted = forward > 0.0f ? 1.0f : -1.0f;
			if (wanted != direction && speed() * wanted < -0.1f) {
				brakes = max(brakes, fabs(forward));
				forward = 0.0f;
			} else direction = wanted;
		}
		controller()->SetDriverInput(forward, steering, brakes, hand_brake);
	}
};
static void jolt_vehicle_activate(jolt_vehicle* v) { if (v->constraint) jolt_world_activate_body(v->world, v->body()->GetID()); }
static void jolt_vehicle_detach(jolt_vehicle* v) {
	v->world->system.RemoveStepListener(v->constraint);
	v->world->system.RemoveConstraint(v->constraint);
	v->constraint = nullptr;
	v->world = nullptr;
	v->wheels.clear();
	v->Release();
}
static void jolt_vehicle_remove(jolt_vehicle* v) {
	if (!v->world) return;
	jolt_vehicle_activate(v); // It has nothing to stand on anymore.
	auto& vehicles = v->world->vehicles;
	vehicles.erase(find(vehicles.begin(), vehicles.end(), v));
	jolt_vehicle_detach(v);
}
void jolt_physics_world::detach_vehicles() {
	for (jolt_vehicle* v : vehicles) jolt_vehicle_detach(v);
	vehicles.clear();
}
static jolt_vehicle* jolt_vehicle_find(jolt_physics_world* w, const BodyID& id) {
	for (jolt_vehicle* v : w->vehicles) {
		if (v->body()->GetID() == id) return v;
	}
	return nullptr;
}
static void jolt_vehicles_remove_body(jolt_physics_world* w, const BodyID& id) {
	if (jolt_vehicle* v = jolt_vehicle_find(w, id)) jolt_vehicle_remove(v);
}
static void jolt_vehicles_pre_simulation(jolt_physics_world* w) {
	for (jolt_vehicle* v : w->vehicles) v->constraint->SetEnabled(v->body()->IsDynamic()); // Jolt would try to wake up a static body.
}
static void jolt_vehicles_post_simulation(jolt_physics_world* w) {
	for (jolt_vehicle* v : w->vehicles) {
		for (uint32_t i = 0; i < v->wheels.size(); i++) {
			const WheelWV* wheel = v->wheel(i);
			jolt_vehicle::wheel_state& state = v->wheels[i];
			state.material = nullptr;
			state.slip = 0.0f;
			if (state.on_ground && !wheel->HasContact()) jolt_vehicle_activate(v); // Otherwise a sleeping vehicle would float when its ground is destroyed.
			state.on_ground = wheel->HasContact();
			if (!state.on_ground) continue;
			if (const Body* ground = w->system.GetBodyLockInterfaceNoLock().TryGetBody(wheel->GetContactBodyID())) state.material = ground->GetShape()->GetMaterial(wheel->GetContactSubShapeID());
			const Vec3 velocity = v->body()->GetPointVelocity(wheel->GetContactPosition()) - wheel->GetContactPointVelocity();
			const float along = wheel->GetAngularVelocity() * wheel->GetSettings()->mRadius - velocity.Dot(wheel->GetContactLongitudinal()), sideways = velocity.Dot(wheel->GetContactLateral());
			state.slip = sqrt(along * along + sideways * sideways);
		}
	}
}

static bool jolt_wheel_check(const jolt_wheel_settings& s, string& error) {
	if (!jolt_is_in_range(s.position, MAX_SHAPE_COORDINATE)) error = "position is not valid";
	else if (!(s.radius > 0.0f) || !isfinite(s.radius)) error = "radius must be positive";
	else if (!(s.width >= 0.0f) || !isfinite(s.width)) error = "width must not be negative";
	else if (!(s.mass > 0.0f) || !isfinite(s.mass)) error = "mass must be positive";
	else if (!(s.suspension_min_length >= 0.0f) || !(s.suspension_max_length >= s.suspension_min_length) || !isfinite(s.suspension_max_length)) error = "suspension_min_length must not be negative or greater than suspension_max_length";
	else if (!(s.suspension_frequency > 0.0f) || !isfinite(s.suspension_frequency)) error = "suspension_frequency must be positive";
	else if (!(s.suspension_damping >= 0.0f) || !isfinite(s.suspension_damping)) error = "suspension_damping must not be negative";
	else if (!(fabs(s.max_steer_angle) <= 0.5f * JPH_PI + 1.0e-4f)) error = "max_steer_angle must be between -pi / 2 and pi / 2";
	else if (!(s.max_brake_torque >= 0.0f) || !isfinite(s.max_brake_torque) || !(s.max_hand_brake_torque >= 0.0f) || !isfinite(s.max_hand_brake_torque)) error = "torque of the brakes must not be negative";
	else if (!(s.friction >= 0.0f) || !isfinite(s.friction)) error = "friction must not be negative";
	return error.empty();
}
static jolt_vehicle* jolt_world_create_vehicle(jolt_physics_world* w, const BodyID& id, CScriptArray* wheels, const Vec3& forward, const Vec3& up) {
	Body* body = id.IsInvalid() ? nullptr : w->system.GetBodyLockInterfaceNoLock().TryGetBody(id);
	if (!body || !body->IsInBroadPhase() || !body->IsDynamic() || body->IsSoftBody()) {
		jolt_exception("the body of a vehicle must be a dynamic body in this world");
		return nullptr;
	}
	if (jolt_character_owns_body(w, id) || jolt_vehicle_find(w, id)) {
		jolt_exception("the body already belongs to a character or another vehicle");
		return nullptr;
	}
	if (!wheels || wheels->GetSize() < 1) {
		jolt_exception("a vehicle needs at least one wheel");
		return nullptr;
	}
	if (!jolt_constraint_check_axis(forward) || !jolt_constraint_check_axis(up)) return nullptr;
	const Vec3 up_axis = up.Normalized();
	Vec3 forward_axis = forward.Normalized();
	forward_axis -= up_axis.Dot(forward_axis) * up_axis;
	if (forward_axis.LengthSq() < 1.0e-6f) {
		jolt_exception("the axes of a vehicle must point in different directions");
		return nullptr;
	}
	forward_axis = forward_axis.Normalized();
	const Vec3 right_axis = forward_axis.Cross(up_axis);
	VehicleConstraintSettings settings;
	settings.mUp = up_axis;
	settings.mForward = forward_axis;
	Ref<WheeledVehicleControllerSettings> controller = new WheeledVehicleControllerSettings();
	settings.mController = controller;
	vector<float> frictions;
	vector<bool> driven;
	uint32_t num_driven = 0;
	for (uint32_t i = 0; i < wheels->GetSize(); i++) {
		const jolt_wheel_settings* s = *static_cast<jolt_wheel_settings**>(wheels->At(i));
		string error;
		if (!s || !jolt_wheel_check(*s, error)) {
			jolt_exception("wheel " + to_string(i) + (s ? ": the " + error : " is null"));
			return nullptr;
		}
		WheelSettingsWV* wheel = new WheelSettingsWV();
		settings.mWheels.push_back(wheel);
		wheel->mPosition = s->position;
		wheel->mSuspensionDirection = -up_axis;
		wheel->mSteeringAxis = wheel->mWheelUp = up_axis;
		wheel->mWheelForward = forward_axis;
		wheel->mSuspensionMinLength = s->suspension_min_length;
		wheel->mSuspensionMaxLength = s->suspension_max_length;
		wheel->mSuspensionSpring = SpringSettings(ESpringMode::FrequencyAndDamping, s->suspension_frequency, s->suspension_damping);
		wheel->mRadius = s->radius;
		wheel->mWidth = s->width;
		wheel->mInertia = 0.5f * s->mass * s->radius * s->radius;
		wheel->mMaxSteerAngle = s->max_steer_angle;
		wheel->mMaxBrakeTorque = s->max_brake_torque;
		wheel->mMaxHandBrakeTorque = s->max_hand_brake_torque;
		frictions.push_back(s->friction);
		driven.push_back(s->driven);
		if (s->driven) num_driven++;
	}
	// Wheels equally far forward but not in the same place are an axle, which has a differential if it is driven, and an anti-roll bar.
	vector<bool> done(driven.size());
	for (uint32_t i = 0; i < driven.size(); i++) {
		if (done[i]) continue;
		done[i] = true;
		const Vec3 a = settings.mWheels[i]->mPosition;
		int left = (int)i, right = -1;
		for (uint32_t j = i + 1; j < driven.size() && right < 0; j++) {
			const Vec3 b = settings.mWheels[j]->mPosition;
			if (done[j] || driven[j] != driven[i] || fabs((a - b).Dot(forward_axis)) > 0.01f || fabs((a - b).Dot(right_axis)) < 0.01f) continue;
			done[j] = true;
			right = (int)j;
		}
		if (right >= 0) {
			if (a.Dot(right_axis) > settings.mWheels[right]->mPosition.Dot(right_axis)) swap(left, right);
			VehicleAntiRollBar bar;
			bar.mLeftWheel = left;
			bar.mRightWheel = right;
			settings.mAntiRollBars.push_back(bar);
		}
		if (!driven[i]) continue;
		VehicleDifferentialSettings differential;
		differential.mLeftWheel = left;
		differential.mRightWheel = right;
		differential.mEngineTorqueRatio = (right >= 0 ? 2.0f : 1.0f) / num_driven;
		controller->mDifferentials.push_back(differential);
	}
	jolt_vehicle* v = new jolt_vehicle();
	v->world = w;
	v->wheels.resize(driven.size());
	v->frictions = std::move(frictions);
	v->constraint = new VehicleConstraint(*body, settings);
	VehicleCollisionTester* tester = new VehicleCollisionTesterCastCylinder(body->GetObjectLayer());
	tester->SetBodyFilter(v);
	v->constraint->SetVehicleCollisionTester(tester);
	v->constraint->SetPreStepCallback([v](VehicleConstraint&, const PhysicsStepListenerContext&) { v->apply_input(); });
	v->constraint->SetCombineFriction([v](uint32_t wheel, float& longitudinal, float& lateral, const Body& ground, const SubShapeID& part) {
		const PhysicsMaterial *material = ground.GetShape()->GetMaterial(part), *first = jolt_shape_first_material(ground.GetShape());
		float ground_friction = ground.GetFriction();
		if (material && first && material != first && material != PhysicsMaterial::sDefault.GetPtr()) { // The body only has the friction of its first material, whereas this wheel may stand on another part of a mesh or compound.
			const float first_friction = first != PhysicsMaterial::sDefault.GetPtr() ? static_cast<const nvgt_physics_material*>(first)->friction : ground_friction;
			ground_friction = static_cast<const nvgt_physics_material*>(material)->friction * (first_friction > 0.0f ? ground_friction / first_friction : 1.0f);
		}
		const float friction = v->frictions[wheel] * sqrt(max(ground_friction, 0.0f));
		longitudinal *= friction;
		lateral *= friction;
	});
	w->system.AddConstraint(v->constraint);
	w->system.AddStepListener(v->constraint);
	w->vehicles.push_back(v);
	v->AddRef();
	jolt_vehicle_activate(v);
	return v;
}
static jolt_vehicle* jolt_world_get_vehicle(jolt_physics_world* w, const BodyID& id) {
	jolt_vehicle* v = jolt_vehicle_find(w, id);
	if (v) v->AddRef();
	return v;
}
static uint32_t jolt_world_get_num_vehicles(jolt_physics_world* w) { return (uint32_t)w->vehicles.size(); }

static bool jolt_vehicle_get_is_valid(const jolt_vehicle* v) { return v->world != nullptr; }
static jolt_physics_world* jolt_vehicle_get_world(const jolt_vehicle* v) {
	if (v->world) v->world->AddRef();
	return v->world;
}
static BodyID jolt_vehicle_get_body(const jolt_vehicle* v) { return v->constraint ? v->body()->GetID() : BodyID(); }

// Input of the driver
template <float jolt_vehicle::*input> static float jolt_vehicle_get_input(const jolt_vehicle* v) { return v->*input; }
template <float jolt_vehicle::*input, int minimum> static void jolt_vehicle_set_input(jolt_vehicle* v, float value) {
	if (!jolt_constraint_check_target(value, "the input of a vehicle")) return;
	value = min(max(value, (float)minimum), 1.0f);
	if (v->*input == value) return; // Setting it in every frame must not keep the vehicle from sleeping.
	v->*input = value;
	jolt_vehicle_activate(v);
}

// Engine and gearbox
static float jolt_vehicle_get_speed(const jolt_vehicle* v) { return v->constraint ? v->speed() : 0.0f; }
static float jolt_vehicle_get_rpm(const jolt_vehicle* v) { return v->constraint ? v->engine().GetCurrentRPM() : 0.0f; }
static float jolt_vehicle_get_min_rpm(const jolt_vehicle* v) { return v->constraint ? v->engine().mMinRPM : 0.0f; }
static float jolt_vehicle_get_max_rpm(const jolt_vehicle* v) { return v->constraint ? v->engine().mMaxRPM : 0.0f; }
static void jolt_vehicle_set_rpm_range(jolt_vehicle* v, float min_rpm, float max_rpm) {
	if (!(min_rpm >= 0.0f && max_rpm > min_rpm) || !isfinite(max_rpm)) {
		jolt_exception("the minimum RPM of an engine must not be negative, and the maximum must be greater");
		return;
	}
	if (!v->constraint) return;
	VehicleEngine& engine = v->engine();
	VehicleTransmission& transmission = v->transmission();
	const float scale = (max_rpm - min_rpm) / (engine.mMaxRPM - engine.mMinRPM);
	transmission.mShiftDownRPM = min_rpm + (transmission.mShiftDownRPM - engine.mMinRPM) * scale; // The gearbox could otherwise wait for a speed that the engine never reaches.
	transmission.mShiftUpRPM = min_rpm + (transmission.mShiftUpRPM - engine.mMinRPM) * scale;
	engine.mMinRPM = min_rpm;
	engine.mMaxRPM = max_rpm;
	engine.ClampRPM();
}
static float jolt_vehicle_get_max_engine_torque(const jolt_vehicle* v) { return v->constraint ? v->engine().mMaxTorque : 0.0f; }
static void jolt_vehicle_set_max_engine_torque(jolt_vehicle* v, float torque) { if (jolt_constraint_check_setting(torque, "the torque of an engine") && v->constraint) v->engine().mMaxTorque = torque; }
static bool jolt_vehicle_get_automatic(const jolt_vehicle* v) { return v->constraint && v->transmission().mMode == ETransmissionMode::Auto; }
static void jolt_vehicle_set_automatic(jolt_vehicle* v, bool automatic) {
	if (!v->constraint || automatic == jolt_vehicle_get_automatic(v)) return;
	v->transmission().mMode = automatic ? ETransmissionMode::Auto : ETransmissionMode::Manual;
	v->transmission().Set(v->transmission().GetCurrentGear(), 1.0f); // It may have been in the middle of a shift.
	v->direction = 0.0f;
	jolt_vehicle_activate(v);
}
static bool jolt_vehicle_check_manual(const jolt_vehicle* v) {
	if (!jolt_vehicle_get_automatic(v)) return true;
	jolt_exception("the gear and clutch can only be set if automatic is false");
	return false;
}
static int jolt_vehicle_get_gear(const jolt_vehicle* v) { return v->constraint ? v->transmission().GetCurrentGear() : 0; }
static void jolt_vehicle_set_gear(jolt_vehicle* v, int gear) {
	if (!v->constraint || !jolt_vehicle_check_manual(v)) return;
	if (gear < -(int64_t)v->transmission().mReverseGearRatios.size() || gear > (int64_t)v->transmission().mGearRatios.size()) {
		jolt_exception("the vehicle has no such gear");
		return;
	}
	v->transmission().Set(gear, v->transmission().GetClutchFriction());
	jolt_vehicle_activate(v);
}
static float jolt_vehicle_get_clutch(const jolt_vehicle* v) { return v->constraint ? 1.0f - v->transmission().GetClutchFriction() : 0.0f; }
static void jolt_vehicle_set_clutch(jolt_vehicle* v, float clutch) {
	if (!jolt_constraint_check_target(clutch, "the input of a vehicle") || !v->constraint || !jolt_vehicle_check_manual(v)) return;
	v->transmission().Set(v->transmission().GetCurrentGear(), 1.0f - min(max(clutch, 0.0f), 1.0f));
	jolt_vehicle_activate(v);
}
static bool jolt_vehicle_get_shifting(const jolt_vehicle* v) { return jolt_vehicle_get_automatic(v) && v->transmission().IsSwitchingGear(); }
static float jolt_vehicle_get_shift_time(const jolt_vehicle* v) { return v->constraint ? v->transmission().mSwitchTime : 0.0f; }
static void jolt_vehicle_set_shift_time(jolt_vehicle* v, float seconds) { if (jolt_constraint_check_setting(seconds, "the time to shift gears") && v->constraint) v->transmission().mSwitchTime = seconds; }
static float jolt_vehicle_get_shift_down_rpm(const jolt_vehicle* v) { return v->constraint ? v->transmission().mShiftDownRPM : 0.0f; }
static float jolt_vehicle_get_shift_up_rpm(const jolt_vehicle* v) { return v->constraint ? v->transmission().mShiftUpRPM : 0.0f; }
static void jolt_vehicle_set_shift_rpm(jolt_vehicle* v, float down, float up) {
	if (!v->constraint) return;
	if (!(down > v->engine().mMinRPM && up > down && up < v->engine().mMaxRPM)) {
		jolt_exception("the RPM to shift down at must be less than that to shift up at, and both must be within the range of the engine");
		return;
	}
	v->transmission().mShiftDownRPM = down;
	v->transmission().mShiftUpRPM = up;
}
static void jolt_vehicle_set_gear_ratios(jolt_vehicle* v, CScriptArray* forward, CScriptArray* reverse) {
	Array<float> ratios[2];
	CScriptArray* arrays[2] = {forward, reverse};
	for (int i = 0; i < 2; i++) {
		for (uint32_t j = 0; arrays[i] && j < arrays[i]->GetSize(); j++) {
			const float ratio = *static_cast<float*>(arrays[i]->At(j));
			if (!(ratio > 0.0f) || !isfinite(ratio)) {
				jolt_exception("the ratio of a gear must be positive");
				return;
			}
			ratios[i].push_back(i == 0 ? ratio : -ratio);
		}
		if (ratios[i].empty()) {
			jolt_exception("a vehicle needs at least one gear in each direction");
			return;
		}
	}
	if (!v->constraint) return;
	VehicleTransmission& transmission = v->transmission();
	transmission.mGearRatios = std::move(ratios[0]);
	transmission.mReverseGearRatios = std::move(ratios[1]);
	transmission.Set(min(max(transmission.GetCurrentGear(), -(int)transmission.mReverseGearRatios.size()), (int)transmission.mGearRatios.size()), transmission.GetClutchFriction());
}
static uint32_t jolt_vehicle_get_num_gears(const jolt_vehicle* v) { return v->constraint ? (uint32_t)v->transmission().mGearRatios.size() : 0; }
static uint32_t jolt_vehicle_get_num_reverse_gears(const jolt_vehicle* v) { return v->constraint ? (uint32_t)v->transmission().mReverseGearRatios.size() : 0; }
static float jolt_vehicle_get_differential_ratio(const jolt_vehicle* v) { return v->constraint && !v->controller()->GetDifferentials().empty() ? v->controller()->GetDifferentials()[0].mDifferentialRatio : 0.0f; }
static void jolt_vehicle_set_differential_ratio(jolt_vehicle* v, float ratio) {
	if (!(ratio > 0.0f) || !isfinite(ratio)) {
		jolt_exception("the ratio of a differential must be positive");
		return;
	}
	if (!v->constraint) return;
	for (VehicleDifferentialSettings& d : v->controller()->GetDifferentials()) d.mDifferentialRatio = ratio;
}

// Stability
static float jolt_vehicle_get_max_tilt(const jolt_vehicle* v) { return v->constraint ? v->constraint->GetMaxPitchRollAngle() : 0.0f; }
static void jolt_vehicle_set_max_tilt(jolt_vehicle* v, float angle) {
	if (!(angle >= 0.0f && angle <= JPH_PI + 1.0e-4f)) {
		jolt_exception("the tilt of a vehicle must be between 0 and pi");
		return;
	}
	if (!v->constraint) return;
	v->constraint->SetMaxPitchRollAngle(min(angle, JPH_PI));
	jolt_vehicle_activate(v);
}
static float jolt_vehicle_get_anti_roll_stiffness(const jolt_vehicle* v) { return v->constraint && !v->constraint->GetAntiRollBars().empty() ? v->constraint->GetAntiRollBars()[0].mStiffness : 0.0f; }
static void jolt_vehicle_set_anti_roll_stiffness(jolt_vehicle* v, float stiffness) {
	if (!jolt_constraint_check_setting(stiffness, "the stiffness of an anti-roll bar") || !v->constraint) return;
	for (VehicleAntiRollBar& bar : v->constraint->GetAntiRollBars()) bar.mStiffness = stiffness;
}

// Wheels
static uint32_t jolt_vehicle_get_num_wheels(const jolt_vehicle* v) { return (uint32_t)v->wheels.size(); }
static bool jolt_vehicle_check_wheel(const jolt_vehicle* v, uint32_t index) { // A handle without a vehicle has no wheels, for which the functions return 0 rather than throwing.
	if (!v->constraint || index < v->wheels.size()) return v->constraint != nullptr;
	jolt_exception("Index out of bounds");
	return false;
}
static bool jolt_vehicle_is_wheel_on_ground(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) && v->wheel(index)->HasContact(); }
static BodyID jolt_vehicle_get_wheel_ground_body(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) ? v->wheel(index)->GetContactBodyID() : BodyID(); }
static nvgt_physics_material* jolt_vehicle_get_wheel_ground_material(const jolt_vehicle* v, uint32_t index) {
	if (!jolt_vehicle_check_wheel(v, index)) return nullptr;
	const PhysicsMaterial* m = v->wheels[index].material;
	if (!m || m == PhysicsMaterial::sDefault.GetPtr()) return nullptr;
	nvgt_physics_material* mat = const_cast<nvgt_physics_material*>(static_cast<const nvgt_physics_material*>(m));
	mat->AddRef();
	return mat;
}
static Vec3* jolt_vehicle_get_wheel_ground_position(const jolt_vehicle* v, uint32_t index) { return new_vec3(jolt_vehicle_is_wheel_on_ground(v, index) ? v->wheel(index)->GetContactPosition() : Vec3::sZero()); }
static Vec3* jolt_vehicle_get_wheel_ground_normal(const jolt_vehicle* v, uint32_t index) { return new_vec3(jolt_vehicle_is_wheel_on_ground(v, index) ? v->wheel(index)->GetContactNormal() : Vec3::sZero()); }
static Vec3* jolt_vehicle_get_wheel_position(const jolt_vehicle* v, uint32_t index) {
	if (!jolt_vehicle_check_wheel(v, index)) return new_vec3(Vec3::sZero());
	const WheelWV* wheel = v->wheel(index);
	return new_vec3(v->body()->GetWorldTransform() * (wheel->GetSettings()->mPosition + wheel->GetSettings()->mSuspensionDirection * wheel->GetSuspensionLength()));
}
static float jolt_vehicle_get_wheel_suspension_length(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) ? v->wheel(index)->GetSuspensionLength() : 0.0f; }
static float jolt_vehicle_get_wheel_angular_velocity(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) ? v->wheel(index)->GetAngularVelocity() : 0.0f; }
static float jolt_vehicle_get_wheel_steer_angle(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) ? -v->wheel(index)->GetSteerAngle() : 0.0f; }
static float jolt_vehicle_get_wheel_slip(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) ? v->wheels[index].slip : 0.0f; }
static float jolt_vehicle_get_wheel_friction(const jolt_vehicle* v, uint32_t index) { return jolt_vehicle_check_wheel(v, index) ? v->frictions[index] : 0.0f; }
static void jolt_vehicle_set_wheel_friction(jolt_vehicle* v, uint32_t index, float friction) {
	if (!jolt_constraint_check_setting(friction, "the friction of a wheel") || !jolt_vehicle_check_wheel(v, index)) return;
	v->frictions[index] = friction;
	jolt_vehicle_activate(v);
}
// -- Soft bodies --
// What a soft body is made of. Jolt's own settings are built from it when the first body is created, and shared by all bodies until something changes.
static constexpr uint32_t MAX_SOFT_BODY_VERTICES = 65536, MAX_SOFT_BODY_PARTS = 262144, MAX_SOFT_BODY_ITERATIONS = 100;
struct jolt_soft_body_settings {
	atomic<int> refcount = 1;
	vector<SoftBodySharedSettings::Vertex> vertices;
	vector<SoftBodySharedSettings::Face> faces;
	vector<SoftBodySharedSettings::Edge> edges;
	vector<SoftBodySharedSettings::Volume> volumes;
	vector<uint8_t> pinned;
	set<array<uint32_t, 3>> known_faces;
	Ref<nvgt_physics_material> material;
	float edge_compliance = 0.0f, shear_compliance = 0.0f, bend_compliance = -1.0f;
	float pressure = 0.0f, damping = 0.1f, friction = 0.2f, restitution = 0.0f, gravity_factor = 1.0f, vertex_radius = 0.0f;
	uint32_t iterations = 5;
	bool double_sided = true;
	Ref<SoftBodySharedSettings> built;
	float built_compliances[3] = {};
	bool closed = false; // Whether the faces enclose a volume.
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
	Vec3 position(uint32_t index) const { return Vec3(vertices[index].mPosition); }
	void build();
};
void jolt_soft_body_settings::build() {
	const float compliances[3] = {edge_compliance, shear_compliance, bend_compliance};
	if (built && equal(compliances, compliances + 3, built_compliances)) return;
	copy(compliances, compliances + 3, built_compliances);
	built = new SoftBodySharedSettings();
	built->mVertices.assign(vertices.begin(), vertices.end()); // Those that are pinned get no special treatment here. Jolt would leave out the constraints between them, which are missing if they are released later.
	built->mFaces.assign(faces.begin(), faces.end());
	map<pair<uint32_t, uint32_t>, uint32_t> uses;
	for (const auto& f : faces) {
		for (int i = 0; i < 3; i++) uses[minmax({f.mVertex[i], f.mVertex[(i + 1) % 3]})]++;
	}
	closed = !faces.empty() && all_of(uses.begin(), uses.end(), [](const auto& use) { return use.second == 2; });
	if (closed) {
		float volume = 0.0f;
		const Vec3 origin = position(faces[0].mVertex[0]);
		for (const auto& f : faces) volume += (position(f.mVertex[0]) - origin).Cross(position(f.mVertex[1]) - origin).Dot(position(f.mVertex[2]) - origin);
		if (volume < 0.0f) { // Inside out, so that pressure would do nothing.
			for (auto& f : built->mFaces) swap(f.mVertex[1], f.mVertex[2]);
		}
	}
	if (material) built->mMaterials = {material.GetPtr()};
	const auto compliance = [](float value) { return value < 0.0f ? FLT_MAX : value; };
	const SoftBodySharedSettings::VertexAttributes attributes(compliance(edge_compliance), compliance(shear_compliance), compliance(bend_compliance));
	built->CreateConstraints(&attributes, 1, bend_compliance < 0.0f ? SoftBodySharedSettings::EBendType::None : SoftBodySharedSettings::EBendType::Dihedral);
	built->mEdgeConstraints.insert(built->mEdgeConstraints.end(), edges.begin(), edges.end());
	built->mVolumeConstraints.assign(volumes.begin(), volumes.end());
	built->CalculateEdgeLengths();
	built->CalculateVolumeConstraintVolumes();
	built->Optimize();
}

static bool jolt_soft_body_check_index(uint32_t index, size_t count) {
	if (index < count) return true;
	jolt_exception("vertex " + to_string(index) + " doesn't exist, the soft body has " + to_string(count) + " vertices");
	return false;
}
static bool jolt_soft_body_check_vertices(const jolt_soft_body_settings* s, initializer_list<uint32_t> indices) {
	for (const uint32_t* i = indices.begin(); i != indices.end(); i++) {
		if (!jolt_soft_body_check_index(*i, s->vertices.size())) return false;
		if (find(indices.begin(), i, *i) == i) continue;
		jolt_exception("vertex " + to_string(*i) + " is given twice");
		return false;
	}
	return true;
}
static bool jolt_soft_body_check_room(size_t count) {
	if (count < MAX_SOFT_BODY_PARTS) return true;
	jolt_exception("a soft body can have at most " + to_string(MAX_SOFT_BODY_PARTS) + " faces, edges or volumes");
	return false;
}
static jolt_soft_body_settings* jolt_soft_body_settings_factory() { return new jolt_soft_body_settings(); }
static uint32_t jolt_soft_body_settings_add_vertex(jolt_soft_body_settings* s, const Vec3& position, float mass, bool pinned) {
	if (!jolt_is_in_range(position, MAX_SHAPE_COORDINATE)) jolt_exception("the position of a vertex is not a number or too far from the origin");
	else if (!(mass >= 1.0e-6f && mass <= 1.0e6f)) jolt_exception("the mass of a vertex must be between 0.000001 and 1000000 kilograms");
	else if (s->vertices.size() >= MAX_SOFT_BODY_VERTICES) jolt_exception("a soft body can have at most " + to_string(MAX_SOFT_BODY_VERTICES) + " vertices");
	else {
		s->vertices.emplace_back(Float3(position.GetX(), position.GetY(), position.GetZ()), Float3(0.0f, 0.0f, 0.0f), 1.0f / mass);
		s->pinned.push_back(pinned);
		s->built = nullptr;
		return (uint32_t)s->vertices.size() - 1;
	}
	return 0;
}
static void jolt_soft_body_settings_add_face(jolt_soft_body_settings* s, uint32_t a, uint32_t b, uint32_t c) {
	if (!jolt_soft_body_check_vertices(s, {a, b, c}) || !jolt_soft_body_check_room(s->faces.size())) return;
	const Vec3 side1 = s->position(b) - s->position(a), side2 = s->position(c) - s->position(a);
	if (!(side1.Cross(side2).Length() > 1.0e-6f * max(side1.LengthSq(), side2.LengthSq()))) {
		jolt_exception("the vertices of a face must not be in the same place or in a line");
		return;
	}
	array<uint32_t, 3> key = {a, b, c};
	sort(key.begin(), key.end());
	if (!s->known_faces.insert(key).second) {
		jolt_exception("the soft body already has a face with these vertices");
		return;
	}
	s->faces.emplace_back(a, b, c);
	s->built = nullptr;
}
static void jolt_soft_body_settings_add_edge(jolt_soft_body_settings* s, uint32_t a, uint32_t b, float compliance) {
	if (!jolt_constraint_check_setting(compliance, "the compliance of an edge") || !jolt_soft_body_check_vertices(s, {a, b}) || !jolt_soft_body_check_room(s->edges.size())) return;
	if (!((s->position(a) - s->position(b)).LengthSq() > 1.0e-10f)) {
		jolt_exception("the vertices of an edge must not be in the same place");
		return;
	}
	s->edges.emplace_back(a, b, compliance);
	s->built = nullptr;
}
static void jolt_soft_body_settings_add_volume(jolt_soft_body_settings* s, uint32_t a, uint32_t b, uint32_t c, uint32_t d, float compliance) {
	if (!jolt_constraint_check_setting(compliance, "the compliance of a volume") || !jolt_soft_body_check_vertices(s, {a, b, c, d}) || !jolt_soft_body_check_room(s->volumes.size())) return;
	const Vec3 side1 = s->position(b) - s->position(a), side2 = s->position(c) - s->position(a), side3 = s->position(d) - s->position(a);
	const float longest = max(side1.Length(), max(side2.Length(), side3.Length()));
	if (!(fabs(side1.Cross(side2).Dot(side3)) > 1.0e-6f * longest * longest * longest)) {
		jolt_exception("the vertices of a volume must not all lie in a plane");
		return;
	}
	s->volumes.emplace_back(a, b, c, d, compliance);
	s->built = nullptr;
}
static uint32_t jolt_soft_body_settings_get_num_vertices(const jolt_soft_body_settings* s) { return (uint32_t)s->vertices.size(); }
static uint32_t jolt_soft_body_settings_get_num_faces(const jolt_soft_body_settings* s) { return (uint32_t)s->faces.size(); }
static uint32_t jolt_soft_body_settings_get_num_edges(const jolt_soft_body_settings* s) { return (uint32_t)s->edges.size(); }
static uint32_t jolt_soft_body_settings_get_num_volumes(const jolt_soft_body_settings* s) { return (uint32_t)s->volumes.size(); }
static Vec3* jolt_soft_body_settings_get_vertex_position(const jolt_soft_body_settings* s, uint32_t index) { return jolt_soft_body_check_index(index, s->vertices.size()) ? new_vec3(s->position(index)) : nullptr; }
static float jolt_soft_body_settings_get_vertex_mass(const jolt_soft_body_settings* s, uint32_t index) { return jolt_soft_body_check_index(index, s->vertices.size()) ? 1.0f / s->vertices[index].mInvMass : 0.0f; }
static bool jolt_soft_body_settings_is_vertex_pinned(const jolt_soft_body_settings* s, uint32_t index) { return jolt_soft_body_check_index(index, s->vertices.size()) && s->pinned[index]; }
static void jolt_soft_body_settings_pin_vertex(jolt_soft_body_settings* s, uint32_t index, bool pinned) { if (jolt_soft_body_check_index(index, s->vertices.size())) s->pinned[index] = pinned; }
static nvgt_physics_material* jolt_soft_body_settings_get_material(const jolt_soft_body_settings* s) {
	if (s->material) s->material->AddRef();
	return s->material;
}
static void jolt_soft_body_settings_set_material(jolt_soft_body_settings* s, nvgt_physics_material* material) {
	s->material = material;
	s->built = nullptr;
	if (!material) return;
	s->friction = material->friction;
	s->restitution = material->restitution;
}

// Ready-made shapes
static bool jolt_soft_body_check_total_mass(float mass, uint32_t num_vertices) {
	if (mass / num_vertices >= 1.0e-6f && mass / num_vertices <= 1.0e6f) return true;
	jolt_exception("the mass of a soft body must be a positive number that is not too small or large for its vertices");
	return false;
}
static jolt_soft_body_settings* jolt_soft_body_cloth_create(uint32_t columns, uint32_t rows, float spacing, float mass) {
	if (columns < 2 || rows < 2 || (uint64_t)columns * rows > MAX_SOFT_BODY_VERTICES) {
		jolt_exception("a cloth needs at least 2 columns and rows, and can have at most " + to_string(MAX_SOFT_BODY_VERTICES) + " vertices");
		return nullptr;
	}
	if (!(spacing >= 0.001f && spacing * max(columns, rows) <= MAX_SHAPE_COORDINATE)) {
		jolt_exception("the spacing of a cloth is not valid");
		return nullptr;
	}
	if (!jolt_soft_body_check_total_mass(mass, columns * rows)) return nullptr;
	jolt_soft_body_settings* s = new jolt_soft_body_settings();
	s->iterations = 20; // With Jolt's 5, most things that are heavier than the cloth push its vertices apart and fall through.
	for (uint32_t y = 0; y < rows; y++) {
		for (uint32_t x = 0; x < columns; x++) jolt_soft_body_settings_add_vertex(s, Vec3((x - (columns - 1) * 0.5f) * spacing, (y - (rows - 1) * 0.5f) * spacing, 0.0f), mass / (columns * rows), false);
	}
	for (uint32_t y = 0; y < rows - 1; y++) {
		for (uint32_t x = 0; x < columns - 1; x++) {
			const uint32_t corner = y * columns + x;
			jolt_soft_body_settings_add_face(s, corner, corner + 1, corner + columns + 1);
			jolt_soft_body_settings_add_face(s, corner, corner + columns + 1, corner + columns);
		}
	}
	return s;
}
static jolt_soft_body_settings* jolt_soft_body_ball_create(float radius, uint32_t detail, float mass) { // An icosahedron whose faces are divided into four as often as detail says.
	if (!(radius >= 0.001f && radius <= MAX_SHAPE_COORDINATE)) {
		jolt_exception("the radius of a ball is not valid");
		return nullptr;
	}
	if (detail > 5) {
		jolt_exception("the detail of a ball must be between 0 and 5");
		return nullptr;
	}
	const uint32_t num_vertices = 10 * (1 << 2 * detail) + 2;
	if (!jolt_soft_body_check_total_mass(mass, num_vertices)) return nullptr;
	const float g = 1.618034f;
	vector<Float3> points = {{-1, g, 0}, {1, g, 0}, {-1, -g, 0}, {1, -g, 0}, {0, -1, g}, {0, 1, g}, {0, -1, -g}, {0, 1, -g}, {g, 0, -1}, {g, 0, 1}, {-g, 0, -1}, {-g, 0, 1}};
	vector<array<uint32_t, 3>> faces = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8}, {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
	for (uint32_t i = 0; i < detail; i++) {
		map<pair<uint32_t, uint32_t>, uint32_t> middles;
		const auto middle = [&](uint32_t a, uint32_t b) {
			const auto [it, added] = middles.try_emplace(minmax({a, b}), (uint32_t)points.size());
			if (added) {
				Float3 p;
				(Vec3(points[a]).Normalized() + Vec3(points[b]).Normalized()).StoreFloat3(&p);
				points.push_back(p);
			}
			return it->second;
		};
		vector<array<uint32_t, 3>> divided;
		for (const auto& f : faces) {
			const uint32_t a = middle(f[0], f[1]), b = middle(f[1], f[2]), c = middle(f[2], f[0]);
			divided.insert(divided.end(), {{f[0], a, c}, {f[1], b, a}, {f[2], c, b}, {a, b, c}});
		}
		faces = std::move(divided);
	}
	jolt_soft_body_settings* s = new jolt_soft_body_settings();
	const Quat turn = Quat::sEulerAngles(Vec3(0.1f, 0.2f, 0.3f)); // Jolt casts a ray along the y axis to find out whether a point is inside, which must not run along an edge for points in the middle.
	for (const Float3& p : points) jolt_soft_body_settings_add_vertex(s, turn * Vec3(p).Normalized() * radius, mass / num_vertices, false);
	for (const auto& f : faces) jolt_soft_body_settings_add_face(s, f[0], f[1], f[2]);
	s->pressure = 100.0f * mass * radius; // Divided by the volume this is about 24 * mass / radius^2, so that the ball rests on an eighth of its cross section, whatever its size.
	s->edge_compliance = s->shear_compliance = 0.002f * radius / mass; // Lets the pressure stretch it by a few percent. If it can't be stretched at all, it keeps its form without any pressure.
	s->iterations = detail < 4 ? 10 : detail == 4 ? 20 : 40; // Otherwise the pressure stretches small faces too far.
	return s;
}
static jolt_soft_body_settings* jolt_soft_body_rope_create(float length, uint32_t num_vertices, float mass) {
	if (num_vertices < 2 || num_vertices > 1000) {
		jolt_exception("a rope must have between 2 and 1000 vertices");
		return nullptr;
	}
	if (!(length / num_vertices >= 0.001f && length <= MAX_SHAPE_COORDINATE)) {
		jolt_exception("the length of a rope is not valid");
		return nullptr;
	}
	if (!jolt_soft_body_check_total_mass(mass, num_vertices)) return nullptr;
	jolt_soft_body_settings* s = new jolt_soft_body_settings();
	for (uint32_t i = 0; i < num_vertices; i++) {
		jolt_soft_body_settings_add_vertex(s, Vec3(0.0f, 0.0f, -length * i / (num_vertices - 1)), mass / num_vertices, false);
		if (i) jolt_soft_body_settings_add_edge(s, i - 1, i, 0.0f);
	}
	s->iterations = min(max(num_vertices, 10u), 50u); // The weight reaches the next vertex in each, so with few of them a rope would stretch.
	return s;
}

// The handle a script has for a soft body. As with jolt_vehicle, it does nothing anymore once the body was destroyed.
struct jolt_soft_body {
	struct contact { // Of a vertex, or of all those that touch the same body.
		BodyID body;
		Float3 normal {0.0f, 0.0f, 0.0f}; // Points from the other body to the soft one.
		float depth = 0.0f;
	};
	atomic<int> refcount = 1;
	jolt_physics_world* world = nullptr; // Null once the body was destroyed, not a reference.
	Body* body = nullptr;
	bool closed = false, was_active = false, called = false;
	vector<Float3> rest; // The undeformed shape, in the same space as the vertices of Jolt.
	vector<contact> contacts; // For each vertex.
	map<uint32_t, contact> found, touching; // By body, the first of the update that is running, the second of the last one.
	vector<uint32_t> moving; // Pinned vertices that must stop after the next update.
	physics_transform last_transform;
	void AddRef() { refcount++; }
	void Release() { if (--refcount <= 0) delete this; }
	BodyID id() const { return body->GetID(); }
	SoftBodyMotionProperties* motion() const { return static_cast<SoftBodyMotionProperties*>(body->GetMotionProperties()); }
	Array<SoftBodyVertex>& vertices() const { return motion()->GetVertices(); }
	bool check(uint32_t index) const { return body && jolt_soft_body_check_index(index, rest.size()); } // Without a body the functions return 0 rather than throwing.
	void activate() { jolt_world_activate_body(world, id()); }
	Vec3 rest_offset() const { // How far the shape moved, which is what its pinned vertices did if it has any.
		Vec3 pinned = Vec3::sZero(), all = Vec3::sZero();
		uint32_t num_pinned = 0;
		for (uint32_t i = 0; i < rest.size(); i++) {
			const SoftBodyVertex& v = vertices()[i];
			const Vec3 offset = v.mPosition - Vec3(rest[i]);
			all += offset;
			if (v.mInvMass > 0.0f) continue;
			pinned += offset;
			num_pinned++;
		}
		return num_pinned ? pinned / (float)num_pinned : all / (float)rest.size();
	}
	void update_bounds() { // Jolt only does this in an update, before which queries would not find a vertex that was moved.
		{
			BodyLockWrite lock(world->system.GetBodyLockInterface(), id());
			AABox bounds;
			for (const SoftBodyVertex& v : vertices()) bounds.Encapsulate(v.mPosition);
			const_cast<AABox&>(motion()->GetLocalBounds()) = bounds;
		}
		BodyInterface& bi = world->system.GetBodyInterface();
		bi.SetPosition(id(), bi.GetPosition(id()), EActivation::DontActivate);
	}
	bool recover() { // Extreme settings can make the vertices fly apart until their positions are not numbers anymore, which must not reach the rest of the world or the script.
		bool valid = jolt_is_finite(body->GetPosition());
		for (const SoftBodyVertex& v : vertices()) valid = valid && jolt_is_finite(v.mPosition) && jolt_is_finite(v.mVelocity);
		if (valid) {
			last_transform = physics_transform(body->GetPosition(), body->GetRotation());
			return false;
		}
		{
			BodyLockWrite lock(world->system.GetBodyLockInterface(), id());
			for (uint32_t i = 0; i < rest.size(); i++) {
				SoftBodyVertex& v = vertices()[i];
				v.mPosition = v.mPreviousPosition = Vec3(rest[i]);
				v.mVelocity = Vec3::sZero();
			}
		}
		BodyInterface& bi = world->system.GetBodyInterface();
		bi.SetLinearAndAngularVelocity(id(), Vec3::sZero(), Vec3::sZero());
		bi.SetPositionAndRotation(id(), last_transform.GetPosition(), last_transform.GetRotation(), EActivation::DontActivate);
		update_bounds();
		return true;
	}
};
static jolt_soft_body* jolt_soft_body_find(jolt_physics_world* w, const BodyID& id) {
	const auto it = w->soft_bodies.find(id.GetIndexAndSequenceNumber());
	return it != w->soft_bodies.end() ? it->second : nullptr;
}
static bool jolt_soft_body_is_open(jolt_physics_world* w, const BodyID& id) {
	const jolt_soft_body* s = jolt_soft_body_find(w, id);
	return s && !s->closed;
}
// Jolt calls this from the threads of the update, but never twice at once for the same soft body, once per step if something touches it.
void jolt_soft_contact_listener::OnSoftBodyContactAdded(const Body& body, const SoftBodyManifold& manifold) {
	jolt_soft_body* s = jolt_soft_body_find(world, body.GetID());
	if (!s) return;
	s->called = true;
	const Array<SoftBodyVertex>& vertices = manifold.GetVertices();
	for (uint32_t i = 0; i < vertices.size(); i++) {
		jolt_soft_body::contact& c = s->contacts[i];
		c = {};
		if (!manifold.HasContact(vertices[i])) continue;
		c.body = manifold.GetContactBodyID(vertices[i]);
		(body.GetRotation() * -manifold.GetContactNormal(vertices[i])).StoreFloat3(&c.normal);
		c.depth = max(vertices[i].mLargestPenetration, 0.0f);
		const auto [it, added] = s->found.try_emplace(c.body.GetIndexAndSequenceNumber(), c);
		if (!added && c.depth > it->second.depth) it->second = c;
	}
	for (uint32_t i = 0; i < manifold.GetNumSensorContacts(); i++) {
		jolt_soft_body::contact c;
		c.body = manifold.GetSensorContactBodyID(i);
		s->found.try_emplace(c.body.GetIndexAndSequenceNumber(), c);
	}
}
static void jolt_soft_body_queue_event(jolt_soft_body* s, jolt_contact_event::Type type, const jolt_soft_body::contact& c) {
	lock_guard<mutex> lk(s->world->contact_listener.events_mutex);
	s->world->contact_listener.pending.push_back({type, s->id(), c.body, 0.0f - c.normal.x, 0.0f - c.normal.y, 0.0f - c.normal.z, c.depth});
}
static void jolt_soft_bodies_pre_simulation(jolt_physics_world* w) {
	for (auto& [id, s] : w->soft_bodies) {
		s->was_active = s->body->IsActive();
		s->called = false;
		s->found.clear();
	}
}
static void jolt_soft_bodies_post_simulation(jolt_physics_world* w) {
	for (auto& [id, s] : w->soft_bodies) {
		if (!s->was_active && !s->called && !s->body->IsActive()) continue; // It slept, so what it touched it still does.
		for (const uint32_t i : s->moving) {
			SoftBodyVertex& v = s->vertices()[i];
			if (!(v.mInvMass > 0.0f)) v.mVelocity = Vec3::sZero();
		}
		s->moving.clear();
		if (s->recover()) s->found.clear();
		if (s->found.empty()) fill(s->contacts.begin(), s->contacts.end(), jolt_soft_body::contact());
		for (const auto& [other, c] : s->found) jolt_soft_body_queue_event(s, s->touching.count(other) ? jolt_contact_event::Persisted : jolt_contact_event::Added, c);
		for (const auto& [other, c] : s->touching) {
			if (!s->found.count(other)) jolt_soft_body_queue_event(s, jolt_contact_event::Removed, c);
		}
		s->touching.swap(s->found);
	}
}
static void jolt_soft_body_detach(jolt_soft_body* s) {
	s->world = nullptr;
	s->body = nullptr;
	s->rest.clear();
	s->contacts.clear();
	s->touching.clear();
	s->moving.clear();
	s->Release();
}
void jolt_physics_world::detach_soft_bodies() {
	for (auto& [id, s] : soft_bodies) jolt_soft_body_detach(s);
	soft_bodies.clear();
}
static void jolt_soft_bodies_remove_body(jolt_physics_world* w, const BodyID& id, bool destroyed) {
	for (auto& [other, s] : w->soft_bodies) {
		if (s->touching.count(id.GetIndexAndSequenceNumber())) s->activate(); // It may have to fall now, and the end of the contact is reported by the next update.
	}
	jolt_soft_body* s = jolt_soft_body_find(w, id);
	if (!s) return;
	for (const auto& [other, c] : s->touching) jolt_soft_body_queue_event(s, jolt_contact_event::Removed, c);
	s->touching.clear();
	fill(s->contacts.begin(), s->contacts.end(), jolt_soft_body::contact());
	if (!destroyed) return;
	w->soft_bodies.erase(id.GetIndexAndSequenceNumber());
	jolt_soft_body_detach(s);
}
static bool jolt_soft_body_were_in_contact(jolt_physics_world* w, const BodyID& a, const BodyID& b) {
	const jolt_soft_body *first = jolt_soft_body_find(w, a), *second = jolt_soft_body_find(w, b);
	return first && first->touching.count(b.GetIndexAndSequenceNumber()) || second && second->touching.count(a.GetIndexAndSequenceNumber());
}
// The velocity of a soft body is only the average of those of its vertices, and changing it has no effect in Jolt. Returns false for other bodies.
static bool jolt_soft_body_change_velocity(jolt_physics_world* w, const BodyID& id, Vec3Arg value, bool add, bool impulse, const Vec3* point) {
	jolt_soft_body* s = jolt_soft_body_find(w, id);
	if (!s) return false;
	if (!jolt_is_finite(value) || point && !jolt_is_finite(*point)) {
		jolt_exception("the velocity or impulse is not valid");
		return true;
	}
	{
		BodyLockWrite lock(w->system.GetBodyLockInterface(), id);
		const Mat44 transform = s->body->GetCenterOfMassTransform();
		const Vec3 local = transform.Multiply3x3Transposed(value), local_point = point ? transform.InversedRotationTranslation() * *point : Vec3::sZero();
		float mass = 0.0f, nearest_distance = FLT_MAX;
		SoftBodyVertex* nearest = nullptr;
		for (SoftBodyVertex& v : s->vertices()) {
			if (!(v.mInvMass > 0.0f)) continue;
			mass += 1.0f / v.mInvMass;
			const float distance = (v.mPosition - local_point).LengthSq();
			if (distance >= nearest_distance) continue;
			nearest_distance = distance;
			nearest = &v;
		}
		if (!nearest) return true;
		const float limit = s->motion()->GetMaxLinearVelocity();
		Vec3 sum = Vec3::sZero();
		for (SoftBodyVertex& v : s->vertices()) {
			if (v.mInvMass > 0.0f && (!point || &v == nearest)) {
				v.mVelocity = (add ? v.mVelocity : Vec3::sZero()) + local * (!impulse ? 1.0f : point ? v.mInvMass : 1.0f / mass);
				const float speed = v.mVelocity.Length();
				if (speed > limit) v.mVelocity *= limit / speed;
			}
			sum += v.mVelocity;
		}
		s->motion()->SetLinearVelocityClamped(transform.Multiply3x3(sum / (float)s->rest.size()));
	}
	s->activate();
	return true;
}
// For the functions that can't work on a soft body. Returns true after setting an exception.
static bool jolt_soft_body_refuse(jolt_physics_world* w, const BodyID& id, const char* what) {
	if (!jolt_soft_body_find(w, id)) return false;
	jolt_exception(string("a soft body can't ") + what);
	return true;
}
// The nearest point of a soft body without faces, such as a rope.
static Vec3 jolt_soft_body_closest_point(const jolt_soft_body* s, Vec3Arg point) {
	Vec3 closest = s->vertices()[0].mPosition;
	const auto consider = [&](Vec3Arg candidate) { if ((candidate - point).LengthSq() < (closest - point).LengthSq()) closest = candidate; };
	for (const SoftBodyVertex& v : s->vertices()) consider(v.mPosition);
	for (const SoftBodySharedSettings::Edge& e : s->motion()->GetSettings()->mEdgeConstraints) {
		const Vec3 a = s->vertices()[e.mVertex[0]].mPosition, side = s->vertices()[e.mVertex[1]].mPosition - a;
		const float length = side.LengthSq();
		if (length > 0.0f) consider(a + side * min(max((point - a).Dot(side) / length, 0.0f), 1.0f));
	}
	return closest;
}

static bool jolt_soft_body_check_pressure(float pressure, bool closed) {
	if (!jolt_constraint_check_setting(pressure, "the pressure of a soft body")) return false;
	if (pressure == 0.0f || closed) return true;
	jolt_exception("only a soft body whose faces enclose a volume without holes can have pressure");
	return false;
}
static bool jolt_soft_body_check_iterations(uint32_t iterations) {
	if (iterations >= 1 && iterations <= MAX_SOFT_BODY_ITERATIONS) return true;
	jolt_exception("the iterations of a soft body must be between 1 and " + to_string(MAX_SOFT_BODY_ITERATIONS));
	return false;
}
static jolt_soft_body* jolt_world_create_soft_body(jolt_physics_world* w, jolt_soft_body_settings* settings, const Vec3& position, const Quat& rotation, uint16_t layer, int activation) {
	if (!settings || settings->vertices.empty()) {
		jolt_exception("a soft body needs settings with vertices");
		return nullptr;
	}
	if (!jolt_is_finite(position) || !isfinite(rotation.LengthSq()) || rotation.LengthSq() < 1.0e-6f) {
		jolt_exception("the position or rotation of the soft body is not valid");
		return nullptr;
	}
	if (!isfinite(settings->edge_compliance) || !isfinite(settings->shear_compliance) || !isfinite(settings->bend_compliance)) {
		jolt_exception("a compliance of the soft body is not a valid number");
		return nullptr;
	}
	if (!isfinite(settings->gravity_factor)) {
		jolt_exception("the gravity_factor of the soft body is not a valid number");
		return nullptr;
	}
	if (!jolt_constraint_check_setting(settings->damping, "the damping of a soft body") || !jolt_constraint_check_setting(settings->friction, "the friction of a soft body") || !jolt_constraint_check_setting(settings->restitution, "the restitution of a soft body") || !jolt_constraint_check_setting(settings->vertex_radius, "the vertex_radius of a soft body") || !jolt_soft_body_check_iterations(settings->iterations)) return nullptr;
	settings->build();
	if (!jolt_soft_body_check_pressure(settings->pressure, settings->closed)) return nullptr;
	const Quat unit_rotation = rotation.Normalized();
	SoftBodyCreationSettings creation(settings->built, position, unit_rotation, (ObjectLayer)layer);
	creation.mNumIterations = settings->iterations;
	creation.mLinearDamping = settings->damping;
	creation.mFriction = settings->friction;
	creation.mRestitution = settings->restitution;
	creation.mPressure = settings->pressure;
	creation.mGravityFactor = settings->gravity_factor;
	creation.mVertexRadius = settings->vertex_radius;
	creation.mFacesDoubleSided = settings->double_sided;
	Body* body = w->system.GetBodyInterface().CreateSoftBody(creation);
	if (!body) {
		set_last_error(LAST_ERROR_INVALID_STATE, "the soft body can't be created: the world already holds as many bodies as it can");
		return nullptr;
	}
	jolt_soft_body* s = new jolt_soft_body();
	s->world = w;
	s->body = body;
	s->closed = settings->closed;
	s->last_transform = physics_transform(body->GetPosition(), body->GetRotation());
	s->contacts.resize(settings->vertices.size());
	s->rest.resize(settings->vertices.size());
	for (uint32_t i = 0; i < s->rest.size(); i++) {
		SoftBodyVertex& v = s->vertices()[i];
		v.mPosition.StoreFloat3(&s->rest[i]);
		if (settings->pinned[i]) v.mInvMass = 0.0f;
	}
	s->motion()->CalculateMassAndInertia();
	w->soft_bodies[body->GetID().GetIndexAndSequenceNumber()] = s;
	w->system.GetBodyInterface().AddBody(body->GetID(), (EActivation)activation);
	s->AddRef();
	return s;
}
static jolt_soft_body* jolt_world_get_soft_body(jolt_physics_world* w, const BodyID& id) {
	jolt_soft_body* s = jolt_soft_body_find(w, id);
	if (s) s->AddRef();
	return s;
}
static uint32_t jolt_world_get_num_soft_bodies(jolt_physics_world* w) { return (uint32_t)w->soft_bodies.size(); }

static bool jolt_soft_body_get_is_valid(const jolt_soft_body* s) { return s->body != nullptr; }
static jolt_physics_world* jolt_soft_body_get_world(const jolt_soft_body* s) {
	if (s->world) s->world->AddRef();
	return s->world;
}
static BodyID jolt_soft_body_get_body(const jolt_soft_body* s) { return s->body ? s->id() : BodyID(); }
static uint32_t jolt_soft_body_get_num_vertices(const jolt_soft_body* s) { return (uint32_t)s->rest.size(); }
static float jolt_soft_body_get_volume(const jolt_soft_body* s) { return s->body && s->closed ? max(s->motion()->GetVolume(), 0.0f) : 0.0f; }
static float jolt_soft_body_get_pressure(const jolt_soft_body* s) { return s->body ? s->motion()->GetPressure() : 0.0f; }
static void jolt_soft_body_set_pressure(jolt_soft_body* s, float pressure) {
	if (!s->body || !jolt_soft_body_check_pressure(pressure, s->closed) || pressure == s->motion()->GetPressure()) return;
	s->motion()->SetPressure(pressure);
	s->activate();
}
static float jolt_soft_body_get_damping(const jolt_soft_body* s) { return s->body ? s->motion()->GetLinearDamping() : 0.0f; }
static void jolt_soft_body_set_damping(jolt_soft_body* s, float damping) { if (jolt_constraint_check_setting(damping, "the damping of a soft body") && s->body) s->motion()->SetLinearDamping(damping); }
static float jolt_soft_body_get_vertex_radius(const jolt_soft_body* s) { return s->body ? s->motion()->GetVertexRadius() : 0.0f; }
static void jolt_soft_body_set_vertex_radius(jolt_soft_body* s, float radius) {
	if (!jolt_constraint_check_setting(radius, "the vertex_radius of a soft body") || !s->body || radius == s->motion()->GetVertexRadius()) return;
	s->motion()->SetVertexRadius(radius);
	s->activate();
}
static uint32_t jolt_soft_body_get_iterations(const jolt_soft_body* s) { return s->body ? s->motion()->GetNumIterations() : 0; }
static void jolt_soft_body_set_iterations(jolt_soft_body* s, uint32_t iterations) { if (jolt_soft_body_check_iterations(iterations) && s->body) s->motion()->SetNumIterations(iterations); }

static Vec3* jolt_soft_body_get_vertex_position(const jolt_soft_body* s, uint32_t index) { return new_vec3(s->check(index) ? s->body->GetCenterOfMassTransform() * s->vertices()[index].mPosition : Vec3::sZero()); }
static void jolt_soft_body_set_vertex_position(jolt_soft_body* s, uint32_t index, const Vec3& position) {
	if (!jolt_is_in_range(position, 1.0e6f)) {
		jolt_exception("the position of a vertex is not a number or too far away");
		return;
	}
	if (!s->check(index)) return;
	{
		BodyLockWrite lock(s->world->system.GetBodyLockInterface(), s->id());
		SoftBodyVertex& v = s->vertices()[index];
		v.mPosition = v.mPreviousPosition = s->body->GetInverseCenterOfMassTransform() * position;
	}
	s->update_bounds();
	s->activate();
}
static Vec3* jolt_soft_body_get_vertex_velocity(const jolt_soft_body* s, uint32_t index) { return new_vec3(s->check(index) ? s->body->GetRotation() * s->vertices()[index].mVelocity : Vec3::sZero()); }
static void jolt_soft_body_write_velocity(jolt_soft_body* s, uint32_t index, Vec3Arg velocity) {
	const float speed = velocity.Length(), limit = s->motion()->GetMaxLinearVelocity();
	{
		BodyLockWrite lock(s->world->system.GetBodyLockInterface(), s->id());
		s->vertices()[index].mVelocity = s->body->GetRotation().Conjugated() * (speed > limit ? velocity * (limit / speed) : velocity);
	}
	s->moving.erase(remove(s->moving.begin(), s->moving.end(), index), s->moving.end());
	s->activate();
}
static void jolt_soft_body_set_vertex_velocity(jolt_soft_body* s, uint32_t index, const Vec3& velocity) {
	if (!jolt_is_in_range(velocity, 1.0e6f)) jolt_exception("the velocity of a vertex is not valid");
	else if (s->check(index)) jolt_soft_body_write_velocity(s, index, velocity);
}
static void jolt_soft_body_move_vertex(jolt_soft_body* s, uint32_t index, const Vec3& position, float delta_time) {
	if (!jolt_is_in_range(position, 1.0e6f)) jolt_exception("the position of a vertex is not a number or too far away");
	else if (!(delta_time >= 1.0e-6f) || !isfinite(delta_time)) jolt_exception("delta_time must be a positive number");
	else if (s->check(index)) {
		if (s->vertices()[index].mInvMass > 0.0f) {
			jolt_exception("only a pinned vertex can be moved, but vertex " + to_string(index) + " is free");
			return;
		}
		jolt_soft_body_write_velocity(s, index, (position - s->body->GetCenterOfMassTransform() * s->vertices()[index].mPosition) / delta_time);
		s->moving.push_back(index);
	}
}
static bool jolt_soft_body_is_vertex_pinned(const jolt_soft_body* s, uint32_t index) { return s->check(index) && !(s->vertices()[index].mInvMass > 0.0f); }
static void jolt_soft_body_change_pin(jolt_soft_body* s, uint32_t index, bool pinned) {
	if (!s->check(index) || jolt_soft_body_is_vertex_pinned(s, index) == pinned) return;
	{
		BodyLockWrite lock(s->world->system.GetBodyLockInterface(), s->id());
		SoftBodyVertex& v = s->vertices()[index];
		v.mInvMass = pinned ? 0.0f : s->motion()->GetSettings()->mVertices[index].mInvMass;
		if (pinned) v.mVelocity = Vec3::sZero();
		s->motion()->CalculateMassAndInertia();
	}
	s->activate();
}
static void jolt_soft_body_pin_vertex(jolt_soft_body* s, uint32_t index) { jolt_soft_body_change_pin(s, index, true); }
static void jolt_soft_body_release_vertex(jolt_soft_body* s, uint32_t index) { jolt_soft_body_change_pin(s, index, false); }
static int jolt_soft_body_get_closest_vertex(const jolt_soft_body* s, const Vec3& point) {
	if (!s->body) return -1;
	const Vec3 local = s->body->GetInverseCenterOfMassTransform() * point;
	int closest = -1;
	float closest_distance = INFINITY;
	for (uint32_t i = 0; i < s->rest.size(); i++) {
		const float distance = (s->vertices()[i].mPosition - local).LengthSq();
		if (!(distance < closest_distance)) continue;
		closest_distance = distance;
		closest = (int)i;
	}
	return closest;
}
static Vec3* jolt_soft_body_get_vertex_displacement(const jolt_soft_body* s, uint32_t index) { return new_vec3(s->check(index) ? s->body->GetRotation() * (s->vertices()[index].mPosition - Vec3(s->rest[index]) - s->rest_offset()) : Vec3::sZero()); }
static BodyID jolt_soft_body_get_vertex_contact_body(const jolt_soft_body* s, uint32_t index) { return s->check(index) ? s->contacts[index].body : BodyID(); }
static Vec3* jolt_soft_body_get_vertex_contact_normal(const jolt_soft_body* s, uint32_t index) { return new_vec3(s->check(index) ? Vec3(s->contacts[index].normal) : Vec3::sZero()); }
static float jolt_soft_body_get_contact_depth(const jolt_soft_body* s, const BodyID& other) {
	if (!s->body || other.IsInvalid() || !s->touching.count(other.GetIndexAndSequenceNumber())) return 0.0f;
	const Vec3 offset = s->rest_offset();
	float depth = 0.0f;
	for (uint32_t i = 0; i < s->rest.size(); i++) {
		if (s->contacts[i].body == other) depth = max(depth, (s->body->GetRotation() * (s->vertices()[i].mPosition - Vec3(s->rest[i]) - offset)).Dot(Vec3(s->contacts[i].normal)));
	}
	return depth;
}
static CScriptArray* jolt_soft_body_get_touching_bodies(const jolt_soft_body* s) {
	vector<BodyID> ids;
	for (const auto& [other, c] : s->touching) ids.push_back(c.body);
	return body_id_array(ids);
}

static jolt_constraint* jolt_constraint_upcast(jolt_constraint* c) { if (c) c->AddRef(); return c; }

// -- Registration --

static void RegisterJoltMaterial(asIScriptEngine* engine) {
	engine->RegisterObjectType("physics_material", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_material", asBEHAVE_ADDREF, "void f()", asMETHOD(nvgt_physics_material, as_addref), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_material", asBEHAVE_RELEASE, "void f()", asMETHOD(nvgt_physics_material, as_release), asCALL_THISCALL);
	engine->RegisterObjectProperty("physics_material", "float friction", asOFFSET(nvgt_physics_material, friction));
	engine->RegisterObjectProperty("physics_material", "float restitution", asOFFSET(nvgt_physics_material, restitution));
	engine->RegisterObjectMethod("physics_material", "string get_name() const property", asFUNCTION(physics_material_get_name), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_material", "void set_name(const string&in) property", asFUNCTION(physics_material_set_name), asCALL_CDECL_OBJFIRST);
	// Acoustic properties (the fields of nvgt_acoustic_material, laid out like Steam Audio's IPLMaterial) exposed as individual named properties.
	// absorption: fraction of sound absorbed at low (400Hz), mid (2.5kHz), high (15kHz) frequencies.
	// scattering: 0 = pure specular reflection, 1 = pure diffuse.
	// transmission: fraction of sound transmitted through at low, mid, high frequencies.
	int ab = asOFFSET(nvgt_physics_material, acoustic);
	engine->RegisterObjectProperty("physics_material", "float acoustic_absorption_low",   ab + 0 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "float acoustic_absorption_mid",   ab + 1 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "float acoustic_absorption_high",  ab + 2 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "float acoustic_scattering",       ab + 3 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "float acoustic_transmission_low", ab + 4 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "float acoustic_transmission_mid", ab + 5 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "float acoustic_transmission_high",ab + 6 * (int)sizeof(float));
	engine->RegisterObjectProperty("physics_material", "bool acoustically_transparent", asOFFSET(nvgt_physics_material, acoustically_transparent)); // Ignored by acoustic raycasts, so sound passes through untouched.
	engine->RegisterGlobalFunction("physics_material@ physics_material_create(float friction = 0.2f, float restitution = 0.0f, const string&in name = \"\")", asFUNCTION(physics_material_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("void physics_material_define_acoustics(const string&in name, float abs_low, float abs_mid, float abs_high, float scattering, float trans_low, float trans_mid, float trans_high)", asFUNCTION(physics_material_define_acoustics), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_material@ physics_material_get(const string&in name)", asFUNCTION(physics_material_get), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool physics_material_register(physics_material@+ material)", asFUNCTION(physics_material_register), asCALL_CDECL);
	engine->RegisterGlobalFunction("string[]@ physics_material_list()", asFUNCTION(physics_material_list), asCALL_CDECL);
}

static void RegisterJoltMathTypes(asIScriptEngine* engine) {
	// vector (JPH::Vec3 - 16-byte SIMD aligned; registered as scoped reference type to guarantee alignment)
	engine->RegisterObjectType("vector", 0, asOBJ_REF | asOBJ_SCOPED);
	engine->RegisterObjectBehaviour("vector", asBEHAVE_FACTORY, "vector@ f()", asFUNCTION(vec3_factory_default), asCALL_CDECL);
	engine->RegisterObjectBehaviour("vector", asBEHAVE_FACTORY, "vector@ f(float x, float y, float z = 0.0f)", asFUNCTION(vec3_factory_xyz), asCALL_CDECL);
	engine->RegisterObjectBehaviour("vector", asBEHAVE_FACTORY, "vector@ f(const vector&in)", asFUNCTION(vec3_factory_copy), asCALL_CDECL);
	engine->RegisterObjectBehaviour("vector", asBEHAVE_RELEASE, "void f()", asFUNCTION(vec3_release), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector& opAssign(const vector&in)", asFUNCTION(vec3_opAssign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "float get_x() const property", asMETHOD(Vec3, GetX), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "float get_y() const property", asMETHOD(Vec3, GetY), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "float get_z() const property", asMETHOD(Vec3, GetZ), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "void set_x(float) property", asMETHOD(Vec3, SetX), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "void set_y(float) property", asMETHOD(Vec3, SetY), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "void set_z(float) property", asMETHOD(Vec3, SetZ), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "void set(float x, float y, float z)", asMETHOD(Vec3, Set), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "vector@ opAdd(const vector&in) const", asFUNCTION(vec3_opAdd), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ opSub(const vector&in) const", asFUNCTION(vec3_opSub), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ opMul(const vector&in) const", asFUNCTION(vec3_opMul_v), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ opMul(float) const", asFUNCTION(vec3_opMul_f), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ opDiv(float) const", asFUNCTION(vec3_opDiv_f), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ opDiv(const vector&in) const", asFUNCTION(vec3_opDiv_v), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ opNeg() const", asFUNCTION(vec3_opNeg), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector& opAddAssign(const vector&in)", asFUNCTION(vec3_add_assign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector& opSubAssign(const vector&in)", asFUNCTION(vec3_sub_assign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector& opMulAssign(float)", asFUNCTION(vec3_mul_assign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector& opDivAssign(float)", asFUNCTION(vec3_div_assign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "bool opEquals(const vector&in) const", asFUNCTION(vec3_equals), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "float dot(const vector&in) const", asFUNCTION(vec3_dot), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ cross(const vector&in) const", asFUNCTION(vec3_cross), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "float length() const", asMETHOD(Vec3, Length), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "float length_sq() const", asMETHOD(Vec3, LengthSq), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "vector@ normalized() const", asFUNCTION((scoped_ret<Vec3, Vec3, &Vec3::Normalized>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "void normalize()", asFUNCTION(vec3_normalize), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "void set_to_zero()", asFUNCTION(vec3_set_to_zero), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "void setToZero()", asFUNCTION(vec3_set_to_zero), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "bool get_is_zero() const property", asFUNCTION(vec3_is_zero), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "bool get_is_unit() const property", asFUNCTION(vec3_is_unit), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "bool get_is_finite() const property", asFUNCTION(vec3_is_finite), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "bool is_normalized(float tolerance = 1.0e-6f) const", asMETHOD(Vec3, IsNormalized), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "bool is_near_zero(float max_dist_sq = 1.0e-12f) const", asMETHOD(Vec3, IsNearZero), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "float get_min_value() const property", asMETHOD(Vec3, ReduceMin), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "float get_max_value() const property", asMETHOD(Vec3, ReduceMax), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "vector@ abs() const", asFUNCTION((scoped_ret<Vec3, Vec3, &Vec3::Abs>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "vector@ get_absolute() const property", asFUNCTION((scoped_ret<Vec3, Vec3, &Vec3::Abs>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "int get_min_axis() const property", asMETHOD(Vec3, GetLowestComponentIndex), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "int get_max_axis() const property", asMETHOD(Vec3, GetHighestComponentIndex), asCALL_THISCALL);
	engine->RegisterObjectMethod("vector", "float get_opIndex(uint i) const property", asFUNCTION(vec3_get_index), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "void set_opIndex(uint i, float v) property", asFUNCTION(vec3_set_index), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "string opImplConv() const", asFUNCTION(vec3_to_string), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("vector", "float length_square() const", asMETHOD(Vec3, LengthSq), asCALL_THISCALL);
	engine->RegisterGlobalFunction("vector@ get_VEC3_ZERO() property", asFUNCTION(vec3_sZero), asCALL_CDECL);
	engine->RegisterGlobalFunction("vector@ get_VEC3_ONE() property", asFUNCTION(vec3_sOne), asCALL_CDECL);
	engine->RegisterGlobalFunction("vector@ get_VEC3_AXIS_X() property", asFUNCTION(vec3_sAxisX), asCALL_CDECL);
	engine->RegisterGlobalFunction("vector@ get_VEC3_AXIS_Y() property", asFUNCTION(vec3_sAxisY), asCALL_CDECL);
	engine->RegisterGlobalFunction("vector@ get_VEC3_AXIS_Z() property", asFUNCTION(vec3_sAxisZ), asCALL_CDECL);
	engine->RegisterGlobalFunction("double clamp(double value, double min, double max)", asFUNCTION(nvgt_clamp), asCALL_CDECL); // A single double version, because with int and float overloads AngelScript picks the int one for clamp(0.5, 0, 1) and truncates the value.

	// quaternion (JPH::Quat - 16-byte SIMD aligned; registered as scoped reference type to guarantee alignment)
	engine->RegisterObjectType("quaternion", 0, asOBJ_REF | asOBJ_SCOPED);
	engine->RegisterObjectBehaviour("quaternion", asBEHAVE_FACTORY, "quaternion@ f()", asFUNCTION(quat_factory_default), asCALL_CDECL);
	engine->RegisterObjectBehaviour("quaternion", asBEHAVE_FACTORY, "quaternion@ f(float x, float y, float z, float w)", asFUNCTION(quat_factory_xyzw), asCALL_CDECL);
	engine->RegisterObjectBehaviour("quaternion", asBEHAVE_FACTORY, "quaternion@ f(const quaternion&in)", asFUNCTION(quat_factory_copy), asCALL_CDECL);
	engine->RegisterObjectBehaviour("quaternion", asBEHAVE_RELEASE, "void f()", asFUNCTION(quat_release), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "quaternion& opAssign(const quaternion&in)", asFUNCTION(quat_opAssign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "float get_x() const property", asMETHOD(Quat, GetX), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "float get_y() const property", asMETHOD(Quat, GetY), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "float get_z() const property", asMETHOD(Quat, GetZ), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "float get_w() const property", asMETHOD(Quat, GetW), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "void set_x(float) property", asMETHOD(Quat, SetX), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "void set_y(float) property", asMETHOD(Quat, SetY), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "void set_z(float) property", asMETHOD(Quat, SetZ), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "void set_w(float) property", asMETHOD(Quat, SetW), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "quaternion@ opMul(const quaternion&in) const", asFUNCTION(quat_mul_quat), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "vector@ opMul(const vector&in) const", asFUNCTION(quat_mul_vec3), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "bool opEquals(const quaternion&in) const", asFUNCTION(quat_equals), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "float length() const", asMETHOD(Quat, Length), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "quaternion@ normalized() const", asFUNCTION((scoped_ret<Quat, Quat, &Quat::Normalized>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "quaternion@ conjugated() const", asFUNCTION((scoped_ret<Quat, Quat, &Quat::Conjugated>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "quaternion@ inversed() const", asFUNCTION((scoped_ret<Quat, Quat, &Quat::Inversed>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "bool is_normalized(float tolerance = 1.0e-5f) const", asMETHOD(Quat, IsNormalized), asCALL_THISCALL);
	engine->RegisterObjectMethod("quaternion", "float dot(const quaternion&in) const", asFUNCTION(quat_dot), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "float get_rotation_angle(const vector&in axis) const", asFUNCTION(quat_get_rotation_angle), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "vector@ rotate_axis_x() const", asFUNCTION((scoped_ret<Vec3, Quat, &Quat::RotateAxisX>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "vector@ rotate_axis_y() const", asFUNCTION((scoped_ret<Vec3, Quat, &Quat::RotateAxisY>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "vector@ rotate_axis_z() const", asFUNCTION((scoped_ret<Vec3, Quat, &Quat::RotateAxisZ>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "quaternion@ slerp(const quaternion&in dest, float t) const", asFUNCTION(quat_slerp), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "quaternion@ lerp(const quaternion&in dest, float t) const", asFUNCTION(quat_lerp), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("quaternion", "string opImplConv() const", asFUNCTION(quat_to_string), asCALL_CDECL_OBJFIRST);
	engine->RegisterGlobalFunction("quaternion@ get_IDENTITY_QUATERNION() property", asFUNCTION(quat_sIdentity), asCALL_CDECL);
	engine->RegisterGlobalFunction("quaternion@ quaternion_from_axis_angle(const vector&in axis, float angle)", asFUNCTION(quaternion_from_axis_angle), asCALL_CDECL);
	engine->RegisterGlobalFunction("quaternion@ quaternion_from_euler_angles(const vector&in angles)", asFUNCTION(quaternion_from_euler_angles), asCALL_CDECL);

	// aabb (AABox) - scoped reference type; Vec3 members require 16-byte SIMD alignment that AS value types don't guarantee
	engine->RegisterObjectType("aabb", 0, asOBJ_REF | asOBJ_SCOPED);
	engine->RegisterObjectBehaviour("aabb", asBEHAVE_FACTORY, "aabb@ f()", asFUNCTION(aabb_factory_default), asCALL_CDECL);
	engine->RegisterObjectBehaviour("aabb", asBEHAVE_FACTORY, "aabb@ f(const vector&in min, const vector&in max)", asFUNCTION(aabb_factory_minmax), asCALL_CDECL);
	engine->RegisterObjectBehaviour("aabb", asBEHAVE_FACTORY, "aabb@ f(const vector&in center, float radius)", asFUNCTION(aabb_factory_center_radius), asCALL_CDECL);
	engine->RegisterObjectBehaviour("aabb", asBEHAVE_FACTORY, "aabb@ f(const aabb&in)", asFUNCTION(aabb_factory_copy), asCALL_CDECL);
	engine->RegisterObjectBehaviour("aabb", asBEHAVE_RELEASE, "void f()", asFUNCTION(aabb_release), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "vector@ get_min() const property", asFUNCTION(aabb_get_min), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "vector@ get_max() const property", asFUNCTION(aabb_get_max), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "void set_min(const vector&in) property", asFUNCTION(aabb_set_min), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "void set_max(const vector&in) property", asFUNCTION(aabb_set_max), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "vector@ get_center() const property", asFUNCTION((scoped_ret<Vec3, AABox, &AABox::GetCenter>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "vector@ get_extent() const property", asFUNCTION((scoped_ret<Vec3, AABox, &AABox::GetExtent>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "vector@ get_size() const property", asFUNCTION((scoped_ret<Vec3, AABox, &AABox::GetSize>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "float get_volume() const property", asMETHOD(AABox, GetVolume), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "bool get_is_valid() const property", asMETHOD(AABox, IsValid), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "bool contains(const vector&in point) const", asFUNCTION(aabb_contains_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "bool contains(const aabb&in box) const", asMETHODPR(AABox, Contains, (const AABox&) const, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "bool overlaps(const aabb&in other) const", asMETHODPR(AABox, Overlaps, (const AABox&) const, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "void encapsulate(const vector&in point)", asFUNCTION(aabb_encapsulate_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "void encapsulate(const aabb&in box)", asMETHODPR(AABox, Encapsulate, (const AABox&), void), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "bool opEquals(const aabb&in) const", asMETHODPR(AABox, operator==, (const AABox&) const, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "void inflate(float x, float y, float z)", asFUNCTION(aabb_inflate), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "void inflate_with_point(const vector&in point)", asFUNCTION(aabb_encapsulate_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "bool test_collision(const aabb&in other) const", asMETHODPR(AABox, Overlaps, (const AABox&) const, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("aabb", "aabb@ intersect(const aabb&in other) const", asFUNCTION((scoped_ret<AABox, AABox, &AABox::Intersect, const AABox&>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("aabb", "aabb& opAssign(const aabb&in)", asFUNCTION(aabb_opAssign), asCALL_CDECL_OBJFIRST);

	// plane (JPH::Plane) - scoped reference type, as it stores its normal and constant in a SIMD Vec4
	engine->RegisterObjectType("plane", 0, asOBJ_REF | asOBJ_SCOPED);
	engine->RegisterObjectBehaviour("plane", asBEHAVE_FACTORY, "plane@ f()", asFUNCTION(plane_factory_default), asCALL_CDECL);
	engine->RegisterObjectBehaviour("plane", asBEHAVE_FACTORY, "plane@ f(const vector&in normal, float constant)", asFUNCTION(plane_factory_normal_constant), asCALL_CDECL);
	engine->RegisterObjectBehaviour("plane", asBEHAVE_FACTORY, "plane@ f(const vector&in point, const vector&in normal)", asFUNCTION(plane_factory_point_normal), asCALL_CDECL);
	engine->RegisterObjectBehaviour("plane", asBEHAVE_FACTORY, "plane@ f(const vector&in point1, const vector&in point2, const vector&in point3)", asFUNCTION(plane_factory_points), asCALL_CDECL);
	engine->RegisterObjectBehaviour("plane", asBEHAVE_FACTORY, "plane@ f(const plane&in)", asFUNCTION(plane_factory_copy), asCALL_CDECL);
	engine->RegisterObjectBehaviour("plane", asBEHAVE_RELEASE, "void f()", asFUNCTION(plane_release), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "plane& opAssign(const plane&in)", asFUNCTION(plane_opAssign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "bool opEquals(const plane&in) const", asFUNCTION(plane_equals), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "vector@ get_normal() const property", asFUNCTION(plane_get_normal), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "void set_normal(const vector&in) property", asFUNCTION(plane_set_normal), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "float get_constant() const property", asMETHOD(Plane, GetConstant), asCALL_THISCALL);
	engine->RegisterObjectMethod("plane", "void set_constant(float) property", asMETHOD(Plane, SetConstant), asCALL_THISCALL);
	engine->RegisterObjectMethod("plane", "float signed_distance(const vector&in point) const", asFUNCTION(plane_signed_distance), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "vector@ project_point(const vector&in point) const", asFUNCTION(plane_project_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "plane@ offset(float distance) const", asFUNCTION(plane_offset), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "plane@ scaled(const vector&in scale) const", asFUNCTION(plane_scaled), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "plane@ transformed(const vector&in position, const quaternion&in rotation) const", asFUNCTION(plane_transformed), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("plane", "string opImplConv() const", asFUNCTION(plane_to_string), asCALL_CDECL_OBJFIRST);

	// physics_transform
	engine->RegisterObjectType("physics_transform", sizeof(physics_transform), asOBJ_VALUE | asGetTypeTraits<physics_transform>());
	engine->RegisterObjectBehaviour("physics_transform", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(physics_transform_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("physics_transform", asBEHAVE_CONSTRUCT, "void f(const vector&in position, const quaternion&in rotation)", asFUNCTION(physics_transform_construct_pq), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("physics_transform", asBEHAVE_CONSTRUCT, "void f(const physics_transform&in)", asFUNCTION(jolt_copy_construct<physics_transform>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("physics_transform", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(physics_transform_destruct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_transform", "physics_transform& opAssign(const physics_transform&in)", asFUNCTION(physics_transform_assign), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_transform", "vector@ get_position() const property", asFUNCTION(physics_transform_get_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_transform", "void set_position(const vector&in) property", asFUNCTION(physics_transform_set_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_transform", "quaternion@ get_rotation() const property", asFUNCTION(physics_transform_get_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_transform", "void set_rotation(const quaternion&in) property", asFUNCTION(physics_transform_set_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_transform", "bool opEquals(const physics_transform&in) const", asMETHODPR(physics_transform, operator==, (const physics_transform&) const, bool), asCALL_THISCALL);
	engine->RegisterObjectProperty("physics_transform", "float px", asOFFSET(physics_transform, px));
	engine->RegisterObjectProperty("physics_transform", "float py", asOFFSET(physics_transform, py));
	engine->RegisterObjectProperty("physics_transform", "float pz", asOFFSET(physics_transform, pz));
	engine->RegisterObjectProperty("physics_transform", "float qx", asOFFSET(physics_transform, qx));
	engine->RegisterObjectProperty("physics_transform", "float qy", asOFFSET(physics_transform, qy));
	engine->RegisterObjectProperty("physics_transform", "float qz", asOFFSET(physics_transform, qz));
	engine->RegisterObjectProperty("physics_transform", "float qw", asOFFSET(physics_transform, qw));
	engine->RegisterGlobalFunction("physics_transform get_IDENTITY_TRANSFORM() property", asFUNCTION(jolt_identity_transform), asCALL_CDECL);
}

static void RegisterJoltEnums(asIScriptEngine* engine) {
	engine->RegisterEnum("physics_body_type");
	engine->RegisterEnumValue("physics_body_type", "PHYSICS_BODY_STATIC", (int)EMotionType::Static);
	engine->RegisterEnumValue("physics_body_type", "PHYSICS_BODY_KINEMATIC", (int)EMotionType::Kinematic);
	engine->RegisterEnumValue("physics_body_type", "PHYSICS_BODY_DYNAMIC", (int)EMotionType::Dynamic);

	engine->RegisterEnum("physics_object_layer");
	engine->RegisterEnumValue("physics_object_layer", "PHYSICS_LAYER_NON_MOVING", (int)JoltLayers::NON_MOVING);
	engine->RegisterEnumValue("physics_object_layer", "PHYSICS_LAYER_MOVING", (int)JoltLayers::MOVING);

	engine->RegisterEnum("physics_activation");
	engine->RegisterEnumValue("physics_activation", "PHYSICS_ACTIVATE", (int)EActivation::Activate);
	engine->RegisterEnumValue("physics_activation", "PHYSICS_DONT_ACTIVATE", (int)EActivation::DontActivate);

	engine->RegisterEnum("physics_motion_quality");
	engine->RegisterEnumValue("physics_motion_quality", "PHYSICS_MOTION_QUALITY_DISCRETE", (int)EMotionQuality::Discrete);
	engine->RegisterEnumValue("physics_motion_quality", "PHYSICS_MOTION_QUALITY_LINEAR_CAST", (int)EMotionQuality::LinearCast);

	engine->RegisterEnum("physics_shape_type");
	engine->RegisterEnumValue("physics_shape_type", "PHYSICS_SHAPE_CONVEX", (int)EShapeType::Convex);
	engine->RegisterEnumValue("physics_shape_type", "PHYSICS_SHAPE_COMPOUND", (int)EShapeType::Compound);
	engine->RegisterEnumValue("physics_shape_type", "PHYSICS_SHAPE_MESH", (int)EShapeType::Mesh);
	engine->RegisterEnumValue("physics_shape_type", "PHYSICS_SHAPE_HEIGHT_FIELD", (int)EShapeType::HeightField);
	engine->RegisterEnumValue("physics_shape_type", "PHYSICS_SHAPE_DECORATED", (int)EShapeType::Decorated);
	engine->RegisterEnumValue("physics_shape_type", "PHYSICS_SHAPE_PLANE", (int)EShapeType::Plane);

	engine->RegisterEnum("physics_shape_sub_type");
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_SPHERE", (int)EShapeSubType::Sphere);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_BOX", (int)EShapeSubType::Box);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_TRIANGLE", (int)EShapeSubType::Triangle);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_CAPSULE", (int)EShapeSubType::Capsule);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_CYLINDER", (int)EShapeSubType::Cylinder);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_TAPERED_CAPSULE", (int)EShapeSubType::TaperedCapsule);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_TAPERED_CYLINDER", (int)EShapeSubType::TaperedCylinder);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_CONVEX_HULL", (int)EShapeSubType::ConvexHull);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_STATIC_COMPOUND", (int)EShapeSubType::StaticCompound);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_MUTABLE_COMPOUND", (int)EShapeSubType::MutableCompound);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_MESH_SUBTYPE", (int)EShapeSubType::Mesh);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_HEIGHT_FIELD_SUBTYPE", (int)EShapeSubType::HeightField);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_ROTATED_TRANSLATED", (int)EShapeSubType::RotatedTranslated);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_SCALED", (int)EShapeSubType::Scaled);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_OFFSET_CENTER_OF_MASS", (int)EShapeSubType::OffsetCenterOfMass);
	engine->RegisterEnumValue("physics_shape_sub_type", "PHYSICS_SHAPE_PLANE_SUBTYPE", (int)EShapeSubType::Plane);
}

static void RegisterJoltBodyID(asIScriptEngine* engine) {
	// BodyID is a single uint32; ALLINTS lets AngelScript return it by value on x64 SysV, where it otherwise refuses.
	engine->RegisterObjectType("physics_body_id", sizeof(BodyID), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS_ALLINTS | asGetTypeTraits<BodyID>());
	engine->RegisterObjectBehaviour("physics_body_id", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(body_id_default_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("physics_body_id", asBEHAVE_CONSTRUCT, "void f(uint raw_id)", asFUNCTION(body_id_uint_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("physics_body_id", asBEHAVE_CONSTRUCT, "void f(const physics_body_id&in)", asFUNCTION(body_id_copy_construct), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectBehaviour("physics_body_id", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(jolt_destruct<BodyID>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_body_id", "bool get_is_invalid() const property", asMETHOD(BodyID, IsInvalid), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_body_id", "uint get_index() const property", asMETHOD(BodyID, GetIndex), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_body_id", "uint8 get_sequence_number() const property", asMETHOD(BodyID, GetSequenceNumber), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_body_id", "uint get_raw() const property", asMETHOD(BodyID, GetIndexAndSequenceNumber), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_body_id", "bool opEquals(const physics_body_id&in) const", asMETHODPR(BodyID, operator==, (const BodyID&) const, bool), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_body_id", "string opImplConv() const", asFUNCTION(body_id_to_string), asCALL_CDECL_OBJFIRST);
}

// Every shape class is backed by jolt_shape_ref*, so the members of the classes a script shape derives from are registered on it directly rather than through inheritance, which registered application types don't have.
static void jolt_register_shape_base(asIScriptEngine* engine, const char* type) {
	engine->RegisterObjectBehaviour(type, asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_shape_ref, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(type, asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_shape_ref, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "uint8 get_type() const property", asFUNCTION(jolt_shape_get_type), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "uint8 get_sub_type() const property", asFUNCTION(jolt_shape_get_sub_type), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "aabb@ get_local_bounds() const property", asFUNCTION(jolt_shape_get_local_bounds), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_volume() const property", asFUNCTION(jolt_shape_get_volume), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_mass() const property", asFUNCTION(jolt_shape_get_mass), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_must_be_static() const property", asFUNCTION(jolt_shape_get_must_be_static), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_center_of_mass() const property", asFUNCTION(jolt_shape_get_center_of_mass), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_inner_radius() const property", asFUNCTION(jolt_shape_get_inner_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool contains_point(const vector&in point) const", asFUNCTION(jolt_shape_contains_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ closest_point(const vector&in point) const", asFUNCTION(jolt_shape_closest_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool cast_ray(const vector&in origin, const vector&in direction, float&out hit_fraction) const", asFUNCTION(jolt_shape_cast_ray), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool is_valid_scale(const vector&in scale) const", asFUNCTION(jolt_shape_is_valid_scale), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ make_scale_valid(const vector&in scale) const", asFUNCTION(jolt_shape_make_scale_valid), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_shape@ scaled(const vector&in scale) const", asFUNCTION(jolt_shape_scaled), asCALL_CDECL_OBJFIRST);
	if (string(type) != "physics_shape") engine->RegisterObjectMethod(type, "physics_shape@ opImplCast()", asFUNCTION(jolt_shape_ref_upcast), asCALL_CDECL_OBJFIRST);
}
static void jolt_register_convex_shape_base(asIScriptEngine* engine, const char* type) {
	jolt_register_shape_base(engine, type);
	engine->RegisterObjectMethod(type, "float get_density() const property", asFUNCTION(jolt_convex_shape_get_density), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_density(float) property", asFUNCTION(jolt_convex_shape_set_density), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_material@ get_material() const property", asFUNCTION(jolt_shape_get_material), asCALL_CDECL_OBJFIRST);
	if (string(type) != "physics_convex_shape") engine->RegisterObjectMethod(type, "physics_convex_shape@ opImplCast()", asFUNCTION(jolt_shape_ref_upcast), asCALL_CDECL_OBJFIRST);
}
static void RegisterJoltShape(asIScriptEngine* engine) {
	// Forward declare shape types
	engine->RegisterObjectType("physics_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_convex_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_sphere_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_box_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_capsule_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_cylinder_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_tapered_capsule_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_tapered_cylinder_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_convex_hull_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_plane_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_mesh_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_height_field_shape", 0, asOBJ_REF);
	engine->RegisterObjectType("physics_compound_shape", 0, asOBJ_REF);

	// physics_shape (base)
	jolt_register_shape_base(engine, "physics_shape");
	engine->RegisterObjectMethod("physics_shape", "physics_convex_shape@ opCast()", asFUNCTION(jolt_shape_to_convex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_shape", "physics_plane_shape@ opCast()", asFUNCTION(jolt_shape_to_plane), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_shape", "physics_mesh_shape@ opCast()", asFUNCTION(jolt_shape_to_mesh), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_shape", "physics_height_field_shape@ opCast()", asFUNCTION(jolt_shape_to_height_field), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_shape", "physics_compound_shape@ opCast()", asFUNCTION(jolt_shape_to_compound), asCALL_CDECL_OBJFIRST);

	// physics_convex_shape
	jolt_register_convex_shape_base(engine, "physics_convex_shape");
	engine->RegisterObjectMethod("physics_convex_shape", "physics_sphere_shape@ opCast()", asFUNCTION(jolt_convex_to_sphere), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_shape", "physics_box_shape@ opCast()", asFUNCTION(jolt_convex_to_box), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_shape", "physics_capsule_shape@ opCast()", asFUNCTION(jolt_convex_to_capsule), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_shape", "physics_cylinder_shape@ opCast()", asFUNCTION(jolt_convex_to_cylinder), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_shape", "physics_tapered_capsule_shape@ opCast()", asFUNCTION(jolt_convex_to_tapered_capsule), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_shape", "physics_tapered_cylinder_shape@ opCast()", asFUNCTION(jolt_convex_to_tapered_cylinder), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_shape", "physics_convex_hull_shape@ opCast()", asFUNCTION(jolt_convex_to_convex_hull), asCALL_CDECL_OBJFIRST);

	// physics_sphere_shape
	jolt_register_convex_shape_base(engine, "physics_sphere_shape");
	engine->RegisterObjectMethod("physics_sphere_shape", "float get_radius() const property", asFUNCTION(jolt_sphere_shape_get_radius), asCALL_CDECL_OBJFIRST);

	// physics_box_shape
	jolt_register_convex_shape_base(engine, "physics_box_shape");
	engine->RegisterObjectMethod("physics_box_shape", "vector@ get_half_extent() const property", asFUNCTION(jolt_box_shape_get_half_extent), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_box_shape", "float get_convex_radius() const property", asFUNCTION(jolt_box_shape_get_convex_radius), asCALL_CDECL_OBJFIRST);

	// physics_capsule_shape
	jolt_register_convex_shape_base(engine, "physics_capsule_shape");
	engine->RegisterObjectMethod("physics_capsule_shape", "float get_half_height() const property", asFUNCTION(jolt_capsule_shape_get_half_height), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_capsule_shape", "float get_radius() const property", asFUNCTION(jolt_capsule_shape_get_radius), asCALL_CDECL_OBJFIRST);

	// physics_cylinder_shape
	jolt_register_convex_shape_base(engine, "physics_cylinder_shape");
	engine->RegisterObjectMethod("physics_cylinder_shape", "float get_half_height() const property", asFUNCTION(jolt_cylinder_shape_get_half_height), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_cylinder_shape", "float get_radius() const property", asFUNCTION(jolt_cylinder_shape_get_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_cylinder_shape", "float get_convex_radius() const property", asFUNCTION(jolt_cylinder_shape_get_convex_radius), asCALL_CDECL_OBJFIRST);

	// physics_tapered_capsule_shape
	jolt_register_convex_shape_base(engine, "physics_tapered_capsule_shape");
	engine->RegisterObjectMethod("physics_tapered_capsule_shape", "float get_half_height() const property", asFUNCTION(jolt_tapered_capsule_shape_get_half_height), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_tapered_capsule_shape", "float get_top_radius() const property", asFUNCTION(jolt_tapered_capsule_shape_get_top_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_tapered_capsule_shape", "float get_bottom_radius() const property", asFUNCTION(jolt_tapered_capsule_shape_get_bottom_radius), asCALL_CDECL_OBJFIRST);

	// physics_tapered_cylinder_shape
	jolt_register_convex_shape_base(engine, "physics_tapered_cylinder_shape");
	engine->RegisterObjectMethod("physics_tapered_cylinder_shape", "float get_half_height() const property", asFUNCTION(jolt_tapered_cylinder_shape_get_half_height), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_tapered_cylinder_shape", "float get_top_radius() const property", asFUNCTION(jolt_tapered_cylinder_shape_get_top_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_tapered_cylinder_shape", "float get_bottom_radius() const property", asFUNCTION(jolt_tapered_cylinder_shape_get_bottom_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_tapered_cylinder_shape", "float get_convex_radius() const property", asFUNCTION(jolt_tapered_cylinder_shape_get_convex_radius), asCALL_CDECL_OBJFIRST);

	// physics_convex_hull_shape
	jolt_register_convex_shape_base(engine, "physics_convex_hull_shape");
	engine->RegisterObjectMethod("physics_convex_hull_shape", "uint get_num_points() const property", asFUNCTION(jolt_convex_hull_shape_get_num_points), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_hull_shape", "uint get_num_faces() const property", asFUNCTION(jolt_convex_hull_shape_get_num_faces), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_hull_shape", "float get_convex_radius() const property", asFUNCTION(jolt_convex_hull_shape_get_convex_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_convex_hull_shape", "vector@ get_point(uint index) const", asFUNCTION(jolt_convex_hull_shape_get_point), asCALL_CDECL_OBJFIRST);

	// physics_plane_shape
	jolt_register_shape_base(engine, "physics_plane_shape");
	engine->RegisterObjectMethod("physics_plane_shape", "plane@ get_plane() const property", asFUNCTION(jolt_plane_shape_get_plane), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_plane_shape", "float get_half_extent() const property", asFUNCTION(jolt_plane_shape_get_half_extent), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_plane_shape", "physics_material@ get_material() const property", asFUNCTION(jolt_shape_get_material), asCALL_CDECL_OBJFIRST);

	// physics_mesh_shape
	jolt_register_shape_base(engine, "physics_mesh_shape");
	engine->RegisterObjectMethod("physics_mesh_shape", "uint get_num_triangles() const property", asFUNCTION(jolt_mesh_shape_get_num_triangles), asCALL_CDECL_OBJFIRST);

	// physics_height_field_shape
	jolt_register_shape_base(engine, "physics_height_field_shape");
	engine->RegisterObjectMethod("physics_height_field_shape", "uint get_columns() const property", asFUNCTION(jolt_height_field_shape_get_columns), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_height_field_shape", "uint get_rows() const property", asFUNCTION(jolt_height_field_shape_get_rows), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_height_field_shape", "bool get_height(float x, float y, float&out height) const", asFUNCTION(jolt_height_field_shape_get_height), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_height_field_shape", "physics_material@ get_material(float x, float y) const", asFUNCTION(jolt_height_field_shape_get_material), asCALL_CDECL_OBJFIRST);

	// physics_compound_shape
	jolt_register_shape_base(engine, "physics_compound_shape");
	engine->RegisterObjectMethod("physics_compound_shape", "uint get_num_shapes() const property", asFUNCTION(jolt_compound_shape_get_num_shapes), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_compound_shape", "physics_shape@ get_shape(uint index) const", asFUNCTION(jolt_compound_shape_get_shape), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_compound_shape", "physics_transform get_transform(uint index) const", asFUNCTION(jolt_compound_shape_get_transform), asCALL_CDECL_OBJFIRST);

	// Factory functions return specific typed shapes
	engine->RegisterGlobalFunction("physics_sphere_shape@ physics_sphere_shape_create(float radius, physics_material@+ mat = null)", asFUNCTION(jolt_sphere_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_box_shape@ physics_box_shape_create(const vector&in half_extents, float convex_radius = 0.05f, physics_material@+ mat = null)", asFUNCTION(jolt_box_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_capsule_shape@ physics_capsule_shape_create(float half_height, float radius, physics_material@+ mat = null)", asFUNCTION(jolt_capsule_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_cylinder_shape@ physics_cylinder_shape_create(float half_height, float radius, float convex_radius = 0.05f, physics_material@+ mat = null)", asFUNCTION(jolt_cylinder_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_tapered_capsule_shape@ physics_tapered_capsule_shape_create(float half_height, float top_radius, float bottom_radius, physics_material@+ mat = null)", asFUNCTION(jolt_tapered_capsule_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_tapered_cylinder_shape@ physics_tapered_cylinder_shape_create(float half_height, float top_radius, float bottom_radius, float convex_radius = 0.05f, physics_material@+ mat = null)", asFUNCTION(jolt_tapered_cylinder_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_convex_hull_shape@ physics_convex_hull_shape_create(const vector[]@+ points, float convex_radius = 0.05f, physics_material@+ mat = null)", asFUNCTION(jolt_convex_hull_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_plane_shape@ physics_plane_shape_create(const plane&in plane, float half_extent = 1000.0f, physics_material@+ mat = null)", asFUNCTION(jolt_plane_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_mesh_shape@ physics_mesh_shape_create(const vector[]@+ vertices, const uint[]@+ indices, physics_material@[]@+ materials = null, const uint[]@+ material_indices = null)", asFUNCTION(jolt_mesh_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_height_field_shape@ physics_height_field_shape_create(const float[]@+ heights, uint columns, uint rows, float spacing = 1.0f, const vector&in offset = vector(), physics_material@[]@+ materials = null, const uint[]@+ material_indices = null)", asFUNCTION(jolt_height_field_shape_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_compound_shape@ physics_compound_shape_create(physics_shape@[]@+ shapes, const vector[]@+ positions)", asFUNCTION(jolt_compound_shape_create_positions), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_compound_shape@ physics_compound_shape_create(physics_shape@[]@+ shapes, const physics_transform[]@+ transforms)", asFUNCTION(jolt_compound_shape_create_transforms), asCALL_CDECL);
}

// A physics_shape given to mixer::set_shape, which the mixer then fills, being heard from the point of the shape closest to the listener. The shape is placed at the mixer's position, unrotated, with points relative to its origin as in physics_shape::contains_point.
class jolt_sound_shape : public sound_shape {
	RefConst<Shape> shape;
public:
	explicit jolt_sound_shape(const Shape* shape) : shape(shape) {}
	bool contains(const vector3& listener_position, vector3& sound_position) override {
		Vec3 center_of_mass = sound_position + shape->GetCenterOfMass(), listener = listener_position - center_of_mass, closest = jolt_closest_point(shape, listener);
		if (closest == listener) return true;
		sound_position = center_of_mass + closest;
		return false;
	}
};
static sound_shape* jolt_sound_shape_setup(mixer* connected_sound, CScriptHandle* shape_reference) {
	jolt_shape_ref* s = static_cast<jolt_shape_ref*>(shape_reference->GetRef());
	return s && s->shape ? new jolt_sound_shape(s->shape.GetPtr()) : nullptr;
}

static void RegisterJoltCharacter(asIScriptEngine* engine) {
	engine->RegisterEnum("physics_ground_state");
	engine->RegisterEnumValue("physics_ground_state", "PHYSICS_GROUND_STATE_ON_GROUND", (int)CharacterBase::EGroundState::OnGround);
	engine->RegisterEnumValue("physics_ground_state", "PHYSICS_GROUND_STATE_ON_STEEP_GROUND", (int)CharacterBase::EGroundState::OnSteepGround);
	engine->RegisterEnumValue("physics_ground_state", "PHYSICS_GROUND_STATE_NOT_SUPPORTED", (int)CharacterBase::EGroundState::NotSupported);
	engine->RegisterEnumValue("physics_ground_state", "PHYSICS_GROUND_STATE_IN_AIR", (int)CharacterBase::EGroundState::InAir);
	engine->RegisterObjectType("physics_character", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_character", asBEHAVE_FACTORY, "physics_character@ f(physics_world@+ world, physics_shape@+ shape, const vector&in position, const quaternion&in rotation = IDENTITY_QUATERNION, float mass = 80.0f, float friction = 0.2f, uint16 layer = PHYSICS_LAYER_MOVING)", asFUNCTION(jolt_character_create), asCALL_CDECL);
	engine->RegisterObjectBehaviour("physics_character", asBEHAVE_FACTORY, "physics_character@ f(physics_world@+ world, float height, float radius, const vector&in position, float mass = 80.0f, float friction = 0.2f, uint16 layer = PHYSICS_LAYER_MOVING)", asFUNCTION(jolt_character_create_capsule), asCALL_CDECL);
	engine->RegisterObjectBehaviour("physics_character", asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_character, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_character", asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_character, Release), asCALL_THISCALL);
	jolt_register_character_base<jolt_character>(engine, "physics_character");
	engine->RegisterObjectMethod("physics_character", "physics_world@ get_world() const property", asFUNCTION(jolt_character_get_world), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "physics_body_id get_body() const property", asFUNCTION(jolt_character_get_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "vector@ get_position() const property", asFUNCTION(jolt_character_get_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void set_position(const vector&in position) property", asFUNCTION(jolt_character_set_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "quaternion@ get_rotation() const property", asFUNCTION(jolt_character_get_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void set_rotation(const quaternion&in rotation) property", asFUNCTION(jolt_character_set_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "vector@ get_center_of_mass_position() const property", asFUNCTION(jolt_character_get_center_of_mass_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "vector@ get_linear_velocity() const property", asFUNCTION(jolt_character_get_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void set_linear_velocity(const vector&in velocity) property", asFUNCTION(jolt_character_set_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void add_linear_velocity(const vector&in velocity)", asFUNCTION(jolt_character_add_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void add_impulse(const vector&in impulse)", asFUNCTION(jolt_character_add_impulse), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void activate()", asFUNCTION(jolt_character_activate), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "bool get_acoustically_transparent() const property", asFUNCTION(jolt_character_get_acoustically_transparent), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void set_acoustically_transparent(bool transparent) property", asFUNCTION(jolt_character_set_acoustically_transparent), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "uint16 get_layer() const property", asFUNCTION(jolt_character_get_layer), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "void set_layer(uint16 layer) property", asFUNCTION(jolt_character_set_layer), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_character", "bool set_shape(physics_shape@+ shape, float max_penetration_depth = FLOAT_MAX)", asFUNCTION(jolt_character_set_shape), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectProperty("physics_character", "float max_separation_distance", asOFFSET(jolt_character, max_separation_distance));
}

static void RegisterJoltWorld(asIScriptEngine* engine) {
	engine->RegisterFuncdef("void physics_contact_added_callback(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in world_normal, float penetration_depth)");
	engine->RegisterFuncdef("void physics_contact_persisted_callback(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in world_normal, float penetration_depth)");
	engine->RegisterFuncdef("void physics_contact_removed_callback(const physics_body_id&in body1, const physics_body_id&in body2)");

	engine->RegisterObjectType("physics_world", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_world", asBEHAVE_FACTORY, "physics_world@ f(uint max_bodies = 1024, uint max_body_pairs = 1024, uint max_contact_constraints = 1024)", asFUNCTION(jolt_world_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("physics_world", asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_physics_world, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_world", asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_physics_world, Release), asCALL_THISCALL);

	// Simulation
	engine->RegisterObjectMethod("physics_world", "void update(float delta_time, int collision_steps = 1)", asFUNCTION(jolt_world_update), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void optimize_broadphase()", asFUNCTION(jolt_world_optimize_broadphase), asCALL_CDECL_OBJFIRST);

	// Gravity
	engine->RegisterObjectMethod("physics_world", "vector@ get_gravity() const property", asFUNCTION(jolt_world_get_gravity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_gravity(const vector&in) property", asFUNCTION(jolt_world_set_gravity), asCALL_CDECL_OBJFIRST);

	// Body counts
	engine->RegisterObjectMethod("physics_world", "uint get_num_bodies() const property", asFUNCTION(jolt_world_get_num_bodies), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "uint get_num_active_bodies() const property", asFUNCTION(jolt_world_get_num_active_bodies), asCALL_CDECL_OBJFIRST);

	// Body lifecycle
	engine->RegisterObjectMethod("physics_world", "physics_body_id create_and_add_body(physics_shape@+ shape, const vector&in position, const quaternion&in rotation, physics_body_type motion_type, uint16 layer = PHYSICS_LAYER_MOVING, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_create_and_add_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void remove_body(const physics_body_id&in id)", asFUNCTION(jolt_world_remove_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void destroy_body(const physics_body_id&in id)", asFUNCTION(jolt_world_destroy_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void remove_and_destroy_body(const physics_body_id&in id)", asFUNCTION(jolt_world_remove_and_destroy_body), asCALL_CDECL_OBJFIRST);

	// Transform
	engine->RegisterObjectMethod("physics_world", "vector@ get_position(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_position(const physics_body_id&in id, const vector&in pos, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_set_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "quaternion@ get_rotation(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_rotation(const physics_body_id&in id, const quaternion&in rot, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_set_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_position_and_rotation(const physics_body_id&in id, const vector&in pos, const quaternion&in rot, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_set_position_and_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "vector@ get_center_of_mass_position(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_center_of_mass_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_transform get_transform(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_transform), asCALL_CDECL_OBJFIRST);

	// Velocity
	engine->RegisterObjectMethod("physics_world", "vector@ get_linear_velocity(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_linear_velocity(const physics_body_id&in id, const vector&in v)", asFUNCTION(jolt_world_set_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "vector@ get_angular_velocity(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_angular_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_angular_velocity(const physics_body_id&in id, const vector&in v)", asFUNCTION(jolt_world_set_angular_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void add_linear_velocity(const physics_body_id&in id, const vector&in v)", asFUNCTION(jolt_world_add_linear_velocity), asCALL_CDECL_OBJFIRST);

	// Forces / impulses
	engine->RegisterObjectMethod("physics_world", "void add_force(const physics_body_id&in id, const vector&in force)", asFUNCTION(jolt_world_add_force), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void add_force(const physics_body_id&in id, const vector&in force, const vector&in point)", asFUNCTION(jolt_world_add_force_at), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void add_torque(const physics_body_id&in id, const vector&in torque)", asFUNCTION(jolt_world_add_torque), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void add_impulse(const physics_body_id&in id, const vector&in impulse)", asFUNCTION(jolt_world_add_impulse), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void add_impulse(const physics_body_id&in id, const vector&in impulse, const vector&in point)", asFUNCTION(jolt_world_add_impulse_at), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void add_angular_impulse(const physics_body_id&in id, const vector&in impulse)", asFUNCTION(jolt_world_add_angular_impulse), asCALL_CDECL_OBJFIRST);

	// Activation
	engine->RegisterObjectMethod("physics_world", "void activate_body(const physics_body_id&in id)", asFUNCTION(jolt_world_activate_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void deactivate_body(const physics_body_id&in id)", asFUNCTION(jolt_world_deactivate_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "bool is_active(const physics_body_id&in id) const", asFUNCTION(jolt_world_is_active), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "bool is_added(const physics_body_id&in id) const", asFUNCTION(jolt_world_is_added), asCALL_CDECL_OBJFIRST);

	// Motion type
	engine->RegisterObjectMethod("physics_world", "void set_motion_type(const physics_body_id&in id, physics_body_type type, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_set_motion_type), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_body_type get_motion_type(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_motion_type), asCALL_CDECL_OBJFIRST);

	// Shape
	engine->RegisterObjectMethod("physics_world", "void set_shape(const physics_body_id&in id, physics_shape@+ shape, bool update_mass = true, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_set_shape), asCALL_CDECL_OBJFIRST);

	// Material properties
	engine->RegisterObjectMethod("physics_world", "float get_friction(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_friction), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_friction(const physics_body_id&in id, float v)", asFUNCTION(jolt_world_set_friction), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "float get_restitution(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_restitution), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_restitution(const physics_body_id&in id, float v)", asFUNCTION(jolt_world_set_restitution), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "float get_gravity_factor(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_gravity_factor), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_gravity_factor(const physics_body_id&in id, float v)", asFUNCTION(jolt_world_set_gravity_factor), asCALL_CDECL_OBJFIRST);

	// Spatial queries
	engine->RegisterObjectMethod("physics_world", "vector@ get_closest_point(const physics_body_id&in id, const vector&in point) const", asFUNCTION(jolt_world_get_closest_point), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "aabb@ get_world_space_bounds(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_world_space_bounds), asCALL_CDECL_OBJFIRST);

	// Velocity limits
	engine->RegisterObjectMethod("physics_world", "float get_max_linear_velocity(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_max_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_max_linear_velocity(const physics_body_id&in id, float v)", asFUNCTION(jolt_world_set_max_linear_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "float get_max_angular_velocity(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_max_angular_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_max_angular_velocity(const physics_body_id&in id, float v)", asFUNCTION(jolt_world_set_max_angular_velocity), asCALL_CDECL_OBJFIRST);

	// Buoyancy
	engine->RegisterObjectMethod("physics_world", "bool apply_buoyancy_impulse(const physics_body_id&in id, const vector&in surface_pos, const vector&in surface_normal, float buoyancy, float linear_drag, float angular_drag, const vector&in fluid_velocity, const vector&in gravity, float delta_time)", asFUNCTION(jolt_world_apply_buoyancy_impulse), asCALL_CDECL_OBJFIRST);

	// Kinematic
	engine->RegisterObjectMethod("physics_world", "void move_kinematic(const physics_body_id&in id, const vector&in target_pos, const quaternion&in target_rot, float delta_time)", asFUNCTION(jolt_world_move_kinematic), asCALL_CDECL_OBJFIRST);

	// Sensors
	engine->RegisterObjectMethod("physics_world", "bool is_sensor(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_sensor), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_sensor(const physics_body_id&in id, bool sensor)", asFUNCTION(jolt_world_set_sensor), asCALL_CDECL_OBJFIRST);

	// Contact query
	engine->RegisterObjectMethod("physics_world", "bool were_bodies_in_contact(const physics_body_id&in a, const physics_body_id&in b) const", asFUNCTION(jolt_world_were_bodies_in_contact), asCALL_CDECL_OBJFIRST);

	// Raycast
	engine->RegisterObjectMethod("physics_world", "bool cast_ray(const vector&in origin, const vector&in direction, physics_body_id&out hit_body, float&out hit_fraction, const physics_body_id&in ignore = physics_body_id()) const", asFUNCTION(jolt_world_cast_ray), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "bool cast_shape(physics_shape@+ shape, const vector&in origin, const quaternion&in rotation, const vector&in direction, physics_body_id&out hit_body, float&out hit_fraction, const physics_body_id&in ignore = physics_body_id()) const", asFUNCTION(jolt_world_cast_shape_simple), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "bool cast_shape(physics_shape@+ shape, const vector&in origin, const quaternion&in rotation, const vector&in direction, physics_body_id&out hit_body, float&out hit_fraction, vector&out hit_point, vector&out hit_normal, const physics_body_id&in ignore = physics_body_id()) const", asFUNCTION(jolt_world_cast_shape), asCALL_CDECL_OBJFIRST);

	// Overlap queries
	engine->RegisterObjectMethod("physics_world", "physics_body_id[]@ get_overlapping_bodies(physics_shape@+ shape, const vector&in position, const quaternion&in rotation = IDENTITY_QUATERNION, const physics_body_id&in ignore = physics_body_id()) const", asFUNCTION(jolt_world_get_overlapping_bodies), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_body_id[]@ get_bodies_at(const vector&in point, const physics_body_id&in ignore = physics_body_id()) const", asFUNCTION(jolt_world_get_bodies_at), asCALL_CDECL_OBJFIRST);

	// User data
	engine->RegisterObjectMethod("physics_world", "void set_user_data(const physics_body_id&in id, any@+ data)", asFUNCTION(jolt_world_set_user_data), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "any@ get_user_data(const physics_body_id&in id) const", asFUNCTION(jolt_world_get_user_data), asCALL_CDECL_OBJFIRST);

	// Contact listener
	engine->RegisterObjectMethod("physics_world", "void set_contact_listener(physics_contact_added_callback@ on_added, physics_contact_persisted_callback@ on_persisted, physics_contact_removed_callback@ on_removed)", asFUNCTION(jolt_world_set_contact_listener), asCALL_CDECL_OBJFIRST);
}

// As with the shapes, the members of physics_constraint are registered on each class derived from it.
static void jolt_register_constraint_base(asIScriptEngine* engine, const char* type) {
	engine->RegisterObjectBehaviour(type, asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_constraint, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour(type, asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_constraint, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod(type, "physics_constraint_type get_type() const property", asFUNCTION(jolt_constraint_get_type), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_world@ get_world() const property", asFUNCTION(jolt_constraint_get_world), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_body_id get_body1() const property", asFUNCTION(jolt_constraint_get_body1), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "physics_body_id get_body2() const property", asFUNCTION(jolt_constraint_get_body2), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_point1() const property", asFUNCTION(jolt_constraint_get_point1), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "vector@ get_point2() const property", asFUNCTION(jolt_constraint_get_point2), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_is_valid() const property", asFUNCTION(jolt_constraint_get_is_valid), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_broken() const property", asFUNCTION(jolt_constraint_get_broken), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_enabled() const property", asFUNCTION(jolt_constraint_get_enabled), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_enabled(bool enabled) property", asFUNCTION(jolt_constraint_set_enabled), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_collide_connected() const property", asFUNCTION(jolt_constraint_get_collide_connected), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_collide_connected(bool collide) property", asFUNCTION(jolt_constraint_set_collide_connected), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_force() const property", asFUNCTION(jolt_constraint_get_force), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_torque() const property", asFUNCTION(jolt_constraint_get_torque), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_break_force() const property", asFUNCTION(jolt_constraint_get_break_force), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_break_force(float force) property", asFUNCTION(jolt_constraint_set_break_force), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_break_torque() const property", asFUNCTION(jolt_constraint_get_break_torque), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_break_torque(float torque) property", asFUNCTION(jolt_constraint_set_break_torque), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void remove()", asFUNCTION(jolt_constraint_remove), asCALL_CDECL_OBJFIRST);
	if (string(type) != "physics_constraint") engine->RegisterObjectMethod(type, "physics_constraint@ opImplCast()", asFUNCTION(jolt_constraint_upcast), asCALL_CDECL_OBJFIRST);
}
template <class T, SpringSettings& (*spring)(T*)> static void jolt_register_constraint_spring(asIScriptEngine* engine, const char* type, const string& prefix) {
	engine->RegisterObjectMethod(type, ("float get_" + prefix + "frequency() const property").c_str(), asFUNCTION((jolt_spring_get_frequency<T, spring>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, ("void set_" + prefix + "frequency(float hertz) property").c_str(), asFUNCTION((jolt_spring_set_frequency<T, spring>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, ("float get_" + prefix + "damping() const property").c_str(), asFUNCTION((jolt_spring_get_damping<T, spring>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, ("void set_" + prefix + "damping(float ratio) property").c_str(), asFUNCTION((jolt_spring_set_damping<T, spring>)), asCALL_CDECL_OBJFIRST);
}
template <class T, float (*getter)(const T*), void (*setter)(T*, float), bool may_be_negative = false> static void jolt_register_joint_setting(asIScriptEngine* engine, const char* type, const string& name) {
	engine->RegisterObjectMethod(type, ("float get_" + name + "() const property").c_str(), asFUNCTION((jolt_joint_get<T, getter>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, ("void set_" + name + "(float value) property").c_str(), asFUNCTION((jolt_joint_set<T, getter, setter, may_be_negative>)), asCALL_CDECL_OBJFIRST);
}
template <class T> static void jolt_register_joint(asIScriptEngine* engine, const char* type, const string& current, const string& velocity, const string& effort) { // A hinge or a slider.
	jolt_register_constraint_base(engine, type);
	engine->RegisterObjectMethod(type, ("float get_" + current + "() const property").c_str(), asFUNCTION((jolt_joint_get<T, jolt_joint_get_current>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_min_limit() const property", asFUNCTION(jolt_joint_get_min_limit<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "float get_max_limit() const property", asFUNCTION(jolt_joint_get_max_limit<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "bool get_has_limits() const property", asFUNCTION(jolt_joint_get_has_limits<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_limits(float min_limit, float max_limit)", asFUNCTION(jolt_joint_set_limits<T>), asCALL_CDECL_OBJFIRST);
	jolt_register_constraint_spring<T, jolt_limits_spring<T>>(engine, type, "limits_");
	jolt_register_joint_setting<T, jolt_joint_get_friction, jolt_joint_set_friction>(engine, type, "max_friction_" + effort);
	engine->RegisterObjectMethod(type, "physics_motor_state get_motor_state() const property", asFUNCTION(jolt_joint_get_motor_state<T>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod(type, "void set_motor_state(physics_motor_state state) property", asFUNCTION(jolt_joint_set_motor_state<T>), asCALL_CDECL_OBJFIRST);
	jolt_register_joint_setting<T, jolt_joint_get_target, jolt_joint_set_target, true>(engine, type, "target_" + current);
	jolt_register_joint_setting<T, jolt_joint_get_target_velocity, jolt_joint_set_target_velocity, true>(engine, type, "target_" + velocity);
	jolt_register_joint_setting<T, jolt_joint_get_motor_limit, jolt_joint_set_motor_limit>(engine, type, "max_motor_" + effort);
	jolt_register_constraint_spring<T, jolt_motor_spring<T>>(engine, type, "motor_");
}
static void RegisterJoltConstraints(asIScriptEngine* engine) {
	engine->RegisterEnum("physics_constraint_type");
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_FIXED", (int)EConstraintSubType::Fixed);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_POINT", (int)EConstraintSubType::Point);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_HINGE", (int)EConstraintSubType::Hinge);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_SLIDER", (int)EConstraintSubType::Slider);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_DISTANCE", (int)EConstraintSubType::Distance);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_CONE", (int)EConstraintSubType::Cone);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_PULLEY", (int)EConstraintSubType::Pulley);
	engine->RegisterEnumValue("physics_constraint_type", "PHYSICS_CONSTRAINT_SIX_AXIS", (int)EConstraintSubType::SixDOF);
	engine->RegisterEnum("physics_constraint_axis");
	engine->RegisterEnumValue("physics_constraint_axis", "PHYSICS_AXIS_TRANSLATION_X", (int)six_axis::TranslationX);
	engine->RegisterEnumValue("physics_constraint_axis", "PHYSICS_AXIS_TRANSLATION_Y", (int)six_axis::TranslationY);
	engine->RegisterEnumValue("physics_constraint_axis", "PHYSICS_AXIS_TRANSLATION_Z", (int)six_axis::TranslationZ);
	engine->RegisterEnumValue("physics_constraint_axis", "PHYSICS_AXIS_ROTATION_X", (int)six_axis::RotationX);
	engine->RegisterEnumValue("physics_constraint_axis", "PHYSICS_AXIS_ROTATION_Y", (int)six_axis::RotationY);
	engine->RegisterEnumValue("physics_constraint_axis", "PHYSICS_AXIS_ROTATION_Z", (int)six_axis::RotationZ);
	engine->RegisterEnum("physics_motor_state");
	engine->RegisterEnumValue("physics_motor_state", "PHYSICS_MOTOR_OFF", (int)EMotorState::Off);
	engine->RegisterEnumValue("physics_motor_state", "PHYSICS_MOTOR_VELOCITY", (int)EMotorState::Velocity);
	engine->RegisterEnumValue("physics_motor_state", "PHYSICS_MOTOR_POSITION", (int)EMotorState::Position);
	engine->RegisterEnumValue("physics_motor_state", "PHYSICS_MOTOR_POSITION_AND_VELOCITY", (int)EMotorState::PositionAndVelocity);

	for (const char* type : {"physics_constraint", "physics_fixed_constraint", "physics_point_constraint", "physics_hinge_constraint", "physics_slider_constraint", "physics_distance_constraint", "physics_cone_constraint", "physics_pulley_constraint", "physics_six_axis_constraint"}) engine->RegisterObjectType(type, 0, asOBJ_REF);
	jolt_register_constraint_base(engine, "physics_constraint");
	engine->RegisterObjectMethod("physics_constraint", "physics_fixed_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Fixed>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_point_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Point>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_hinge_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Hinge>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_slider_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Slider>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_distance_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Distance>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_cone_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Cone>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_pulley_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::Pulley>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_constraint", "physics_six_axis_constraint@ opCast()", asFUNCTION(jolt_constraint_downcast<EConstraintSubType::SixDOF>), asCALL_CDECL_OBJFIRST);
	jolt_register_constraint_base(engine, "physics_fixed_constraint");
	jolt_register_constraint_base(engine, "physics_point_constraint");
	jolt_register_joint<HingeConstraint>(engine, "physics_hinge_constraint", "angle", "angular_velocity", "torque");
	jolt_register_joint<SliderConstraint>(engine, "physics_slider_constraint", "position", "velocity", "force");
	jolt_register_constraint_base(engine, "physics_distance_constraint");
	engine->RegisterObjectMethod("physics_distance_constraint", "float get_distance() const property", asFUNCTION(jolt_distance_constraint_get_distance), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_distance_constraint", "float get_min_distance() const property", asFUNCTION(jolt_distance_constraint_get_min_distance), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_distance_constraint", "float get_max_distance() const property", asFUNCTION(jolt_distance_constraint_get_max_distance), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_distance_constraint", "void set_limits(float min_distance, float max_distance)", asFUNCTION(jolt_distance_constraint_set_limits), asCALL_CDECL_OBJFIRST);
	jolt_register_constraint_spring<DistanceConstraint, jolt_limits_spring<DistanceConstraint>>(engine, "physics_distance_constraint", "");
	jolt_register_constraint_base(engine, "physics_cone_constraint");
	engine->RegisterObjectMethod("physics_cone_constraint", "float get_angle() const property", asFUNCTION(jolt_cone_constraint_get_angle), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_cone_constraint", "float get_max_angle() const property", asFUNCTION(jolt_cone_constraint_get_max_angle), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_cone_constraint", "void set_max_angle(float radians) property", asFUNCTION(jolt_cone_constraint_set_max_angle), asCALL_CDECL_OBJFIRST);
	jolt_register_constraint_base(engine, "physics_pulley_constraint");
	engine->RegisterObjectMethod("physics_pulley_constraint", "float get_length() const property", asFUNCTION(jolt_pulley_constraint_get_length), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_pulley_constraint", "float get_ratio() const property", asFUNCTION(jolt_pulley_constraint_get_ratio), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_pulley_constraint", "float get_min_length() const property", asFUNCTION(jolt_pulley_constraint_get_min_length), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_pulley_constraint", "float get_max_length() const property", asFUNCTION(jolt_pulley_constraint_get_max_length), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_pulley_constraint", "vector@ get_fixed_point1() const property", asFUNCTION(jolt_pulley_constraint_get_fixed_point1), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_pulley_constraint", "vector@ get_fixed_point2() const property", asFUNCTION(jolt_pulley_constraint_get_fixed_point2), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_pulley_constraint", "void set_limits(float min_length, float max_length)", asFUNCTION(jolt_pulley_constraint_set_limits), asCALL_CDECL_OBJFIRST);
	jolt_register_constraint_base(engine, "physics_six_axis_constraint");
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_limits(physics_constraint_axis axis, float min_limit, float max_limit)", asFUNCTION(jolt_six_axis_set_limits), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_free(physics_constraint_axis axis)", asFUNCTION(jolt_six_axis_set_free), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_fixed(physics_constraint_axis axis)", asFUNCTION(jolt_six_axis_set_fixed), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "bool is_free(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_is_free), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "bool is_fixed(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_is_fixed), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "float get_min_limit(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_get_min_limit), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "float get_max_limit(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_get_max_limit), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_limits_spring(physics_constraint_axis axis, float frequency, float damping = 1.0f)", asFUNCTION(jolt_six_axis_set_limits_spring), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "float get_max_friction(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_get_max_friction), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_max_friction(physics_constraint_axis axis, float friction)", asFUNCTION(jolt_six_axis_set_max_friction), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "physics_motor_state get_motor_state(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_get_motor_state), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_motor_state(physics_constraint_axis axis, physics_motor_state state)", asFUNCTION(jolt_six_axis_set_motor_state), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_motor_spring(physics_constraint_axis axis, float frequency, float damping = 1.0f)", asFUNCTION(jolt_six_axis_set_motor_spring), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "float get_max_motor_force(physics_constraint_axis axis) const", asFUNCTION(jolt_six_axis_get_max_motor_force), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_max_motor_force(physics_constraint_axis axis, float force)", asFUNCTION(jolt_six_axis_set_max_motor_force), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "vector@ get_position() const property", asFUNCTION(jolt_six_axis_get_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "vector@ get_angles() const property", asFUNCTION(jolt_six_axis_get_angles), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "vector@ get_target_position() const property", asFUNCTION(jolt_six_axis_get_target<&SixDOFConstraint::GetTargetPositionCS>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_target_position(const vector&in target) property", asFUNCTION(jolt_six_axis_set_target<&SixDOFConstraint::SetTargetPositionCS>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "vector@ get_target_velocity() const property", asFUNCTION(jolt_six_axis_get_target<&SixDOFConstraint::GetTargetVelocityCS>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_target_velocity(const vector&in target) property", asFUNCTION(jolt_six_axis_set_target<&SixDOFConstraint::SetTargetVelocityCS>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "vector@ get_target_angular_velocity() const property", asFUNCTION(jolt_six_axis_get_target<&SixDOFConstraint::GetTargetAngularVelocityCS>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_target_angular_velocity(const vector&in target) property", asFUNCTION(jolt_six_axis_set_target<&SixDOFConstraint::SetTargetAngularVelocityCS>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "quaternion@ get_target_rotation() const property", asFUNCTION(jolt_six_axis_get_target_rotation), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_six_axis_constraint", "void set_target_rotation(const quaternion&in target) property", asFUNCTION(jolt_six_axis_set_target_rotation), asCALL_CDECL_OBJFIRST);

	engine->RegisterFuncdef("void physics_constraint_broken_callback(physics_constraint@ constraint)");
	engine->RegisterObjectMethod("physics_world", "physics_fixed_constraint@ create_fixed_constraint(const physics_body_id&in body1, const physics_body_id&in body2)", asFUNCTION(jolt_world_create_fixed_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_point_constraint@ create_point_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in point)", asFUNCTION(jolt_world_create_point_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_hinge_constraint@ create_hinge_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in point, const vector&in axis, float min_limit = -3.14159265f, float max_limit = 3.14159265f)", asFUNCTION(jolt_world_create_hinge_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_slider_constraint@ create_slider_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in axis, float min_limit = -FLOAT_MAX, float max_limit = FLOAT_MAX)", asFUNCTION(jolt_world_create_slider_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_distance_constraint@ create_distance_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in point1, const vector&in point2, float min_distance = -1.0f, float max_distance = -1.0f)", asFUNCTION(jolt_world_create_distance_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_cone_constraint@ create_cone_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in point, const vector&in axis, float max_angle)", asFUNCTION(jolt_world_create_cone_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_pulley_constraint@ create_pulley_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in point1, const vector&in point2, const vector&in fixed_point1, const vector&in fixed_point2, float ratio = 1.0f, float min_length = 0.0f, float max_length = -1.0f)", asFUNCTION(jolt_world_create_pulley_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_six_axis_constraint@ create_six_axis_constraint(const physics_body_id&in body1, const physics_body_id&in body2, const vector&in point, const vector&in axis_x = vector(1, 0, 0), const vector&in axis_y = vector(0, 1, 0))", asFUNCTION(jolt_world_create_six_axis_constraint), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "uint get_num_constraints() const property", asFUNCTION(jolt_world_get_num_constraints), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_constraint@[]@ get_constraints(const physics_body_id&in body = physics_body_id()) const", asFUNCTION(jolt_world_get_constraints), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "void set_constraint_listener(physics_constraint_broken_callback@ on_broken)", asFUNCTION(jolt_world_set_constraint_listener), asCALL_CDECL_OBJFIRST);
}

static void RegisterJoltVehicle(asIScriptEngine* engine) {
	engine->RegisterObjectType("physics_wheel_settings", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_wheel_settings", asBEHAVE_FACTORY, "physics_wheel_settings@ f()", asFUNCTION(jolt_wheel_settings_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("physics_wheel_settings", asBEHAVE_FACTORY, "physics_wheel_settings@ f(const vector&in position)", asFUNCTION(jolt_wheel_settings_factory_position), asCALL_CDECL);
	engine->RegisterObjectBehaviour("physics_wheel_settings", asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_wheel_settings, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_wheel_settings", asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_wheel_settings, Release), asCALL_THISCALL);
	engine->RegisterObjectProperty("physics_wheel_settings", "vector position", asOFFSET(jolt_wheel_settings, position));
	engine->RegisterObjectProperty("physics_wheel_settings", "bool driven", asOFFSET(jolt_wheel_settings, driven));
	engine->RegisterObjectProperty("physics_wheel_settings", "float radius", asOFFSET(jolt_wheel_settings, radius));
	engine->RegisterObjectProperty("physics_wheel_settings", "float width", asOFFSET(jolt_wheel_settings, width));
	engine->RegisterObjectProperty("physics_wheel_settings", "float mass", asOFFSET(jolt_wheel_settings, mass));
	engine->RegisterObjectProperty("physics_wheel_settings", "float suspension_min_length", asOFFSET(jolt_wheel_settings, suspension_min_length));
	engine->RegisterObjectProperty("physics_wheel_settings", "float suspension_max_length", asOFFSET(jolt_wheel_settings, suspension_max_length));
	engine->RegisterObjectProperty("physics_wheel_settings", "float suspension_frequency", asOFFSET(jolt_wheel_settings, suspension_frequency));
	engine->RegisterObjectProperty("physics_wheel_settings", "float suspension_damping", asOFFSET(jolt_wheel_settings, suspension_damping));
	engine->RegisterObjectProperty("physics_wheel_settings", "float max_steer_angle", asOFFSET(jolt_wheel_settings, max_steer_angle));
	engine->RegisterObjectProperty("physics_wheel_settings", "float max_brake_torque", asOFFSET(jolt_wheel_settings, max_brake_torque));
	engine->RegisterObjectProperty("physics_wheel_settings", "float max_hand_brake_torque", asOFFSET(jolt_wheel_settings, max_hand_brake_torque));
	engine->RegisterObjectProperty("physics_wheel_settings", "float friction", asOFFSET(jolt_wheel_settings, friction));

	engine->RegisterObjectType("physics_vehicle", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_vehicle", asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_vehicle, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_vehicle", asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_vehicle, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_vehicle", "bool get_is_valid() const property", asFUNCTION(jolt_vehicle_get_is_valid), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "physics_world@ get_world() const property", asFUNCTION(jolt_vehicle_get_world), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "physics_body_id get_body() const property", asFUNCTION(jolt_vehicle_get_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void remove()", asFUNCTION(jolt_vehicle_remove), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_throttle() const property", asFUNCTION(jolt_vehicle_get_input<&jolt_vehicle::throttle>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_throttle(float value) property", asFUNCTION((jolt_vehicle_set_input<&jolt_vehicle::throttle, -1>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_steering() const property", asFUNCTION(jolt_vehicle_get_input<&jolt_vehicle::steering>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_steering(float value) property", asFUNCTION((jolt_vehicle_set_input<&jolt_vehicle::steering, -1>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_brake() const property", asFUNCTION(jolt_vehicle_get_input<&jolt_vehicle::brake>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_brake(float value) property", asFUNCTION((jolt_vehicle_set_input<&jolt_vehicle::brake, 0>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_hand_brake() const property", asFUNCTION(jolt_vehicle_get_input<&jolt_vehicle::hand_brake>), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_hand_brake(float value) property", asFUNCTION((jolt_vehicle_set_input<&jolt_vehicle::hand_brake, 0>)), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_speed() const property", asFUNCTION(jolt_vehicle_get_speed), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_rpm() const property", asFUNCTION(jolt_vehicle_get_rpm), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_min_rpm() const property", asFUNCTION(jolt_vehicle_get_min_rpm), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_max_rpm() const property", asFUNCTION(jolt_vehicle_get_max_rpm), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_shift_down_rpm() const property", asFUNCTION(jolt_vehicle_get_shift_down_rpm), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_shift_up_rpm() const property", asFUNCTION(jolt_vehicle_get_shift_up_rpm), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_rpm_range(float min_rpm, float max_rpm)", asFUNCTION(jolt_vehicle_set_rpm_range), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_shift_rpm(float down, float up)", asFUNCTION(jolt_vehicle_set_shift_rpm), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_max_engine_torque() const property", asFUNCTION(jolt_vehicle_get_max_engine_torque), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_max_engine_torque(float value) property", asFUNCTION(jolt_vehicle_set_max_engine_torque), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_clutch() const property", asFUNCTION(jolt_vehicle_get_clutch), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_clutch(float value) property", asFUNCTION(jolt_vehicle_set_clutch), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_shift_time() const property", asFUNCTION(jolt_vehicle_get_shift_time), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_shift_time(float value) property", asFUNCTION(jolt_vehicle_set_shift_time), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_differential_ratio() const property", asFUNCTION(jolt_vehicle_get_differential_ratio), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_differential_ratio(float value) property", asFUNCTION(jolt_vehicle_set_differential_ratio), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_max_tilt() const property", asFUNCTION(jolt_vehicle_get_max_tilt), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_max_tilt(float value) property", asFUNCTION(jolt_vehicle_set_max_tilt), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_anti_roll_stiffness() const property", asFUNCTION(jolt_vehicle_get_anti_roll_stiffness), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_anti_roll_stiffness(float value) property", asFUNCTION(jolt_vehicle_set_anti_roll_stiffness), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "bool get_automatic() const property", asFUNCTION(jolt_vehicle_get_automatic), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_automatic(bool value) property", asFUNCTION(jolt_vehicle_set_automatic), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "int get_gear() const property", asFUNCTION(jolt_vehicle_get_gear), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_gear(int value) property", asFUNCTION(jolt_vehicle_set_gear), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "bool get_shifting() const property", asFUNCTION(jolt_vehicle_get_shifting), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "uint get_num_gears() const property", asFUNCTION(jolt_vehicle_get_num_gears), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "uint get_num_reverse_gears() const property", asFUNCTION(jolt_vehicle_get_num_reverse_gears), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_gear_ratios(const float[]@+ forward, const float[]@+ reverse)", asFUNCTION(jolt_vehicle_set_gear_ratios), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "uint get_num_wheels() const property", asFUNCTION(jolt_vehicle_get_num_wheels), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "bool is_wheel_on_ground(uint wheel) const", asFUNCTION(jolt_vehicle_is_wheel_on_ground), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "physics_body_id get_wheel_ground_body(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_ground_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "physics_material@ get_wheel_ground_material(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_ground_material), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "vector@ get_wheel_ground_position(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_ground_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "vector@ get_wheel_ground_normal(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_ground_normal), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "vector@ get_wheel_position(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_wheel_suspension_length(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_suspension_length), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_wheel_angular_velocity(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_angular_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_wheel_steer_angle(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_steer_angle), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_wheel_slip(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_slip), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "float get_wheel_friction(uint wheel) const", asFUNCTION(jolt_vehicle_get_wheel_friction), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_vehicle", "void set_wheel_friction(uint wheel, float friction)", asFUNCTION(jolt_vehicle_set_wheel_friction), asCALL_CDECL_OBJFIRST);

	engine->RegisterObjectMethod("physics_world", "physics_vehicle@ create_vehicle(const physics_body_id&in body, physics_wheel_settings@[]@+ wheels, const vector&in forward = vector(0, 1, 0), const vector&in up = vector(0, 0, 1))", asFUNCTION(jolt_world_create_vehicle), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_vehicle@ get_vehicle(const physics_body_id&in body) const", asFUNCTION(jolt_world_get_vehicle), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "uint get_num_vehicles() const property", asFUNCTION(jolt_world_get_num_vehicles), asCALL_CDECL_OBJFIRST);
}

static void RegisterJoltSoftBody(asIScriptEngine* engine) {
	engine->RegisterObjectType("physics_soft_body_settings", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_soft_body_settings", asBEHAVE_FACTORY, "physics_soft_body_settings@ f()", asFUNCTION(jolt_soft_body_settings_factory), asCALL_CDECL);
	engine->RegisterObjectBehaviour("physics_soft_body_settings", asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_soft_body_settings, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_soft_body_settings", asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_soft_body_settings, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_soft_body_settings", "uint add_vertex(const vector&in position, float mass = 0.1f, bool pinned = false)", asFUNCTION(jolt_soft_body_settings_add_vertex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "void add_face(uint vertex1, uint vertex2, uint vertex3)", asFUNCTION(jolt_soft_body_settings_add_face), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "void add_edge(uint vertex1, uint vertex2, float compliance = 0.0f)", asFUNCTION(jolt_soft_body_settings_add_edge), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "void add_volume(uint vertex1, uint vertex2, uint vertex3, uint vertex4, float compliance = 0.0f)", asFUNCTION(jolt_soft_body_settings_add_volume), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "uint get_num_vertices() const property", asFUNCTION(jolt_soft_body_settings_get_num_vertices), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "uint get_num_faces() const property", asFUNCTION(jolt_soft_body_settings_get_num_faces), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "uint get_num_edges() const property", asFUNCTION(jolt_soft_body_settings_get_num_edges), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "uint get_num_volumes() const property", asFUNCTION(jolt_soft_body_settings_get_num_volumes), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "vector@ get_vertex_position(uint vertex) const", asFUNCTION(jolt_soft_body_settings_get_vertex_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "float get_vertex_mass(uint vertex) const", asFUNCTION(jolt_soft_body_settings_get_vertex_mass), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "bool is_vertex_pinned(uint vertex) const", asFUNCTION(jolt_soft_body_settings_is_vertex_pinned), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "void pin_vertex(uint vertex, bool pinned = true)", asFUNCTION(jolt_soft_body_settings_pin_vertex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "physics_material@ get_material() const property", asFUNCTION(jolt_soft_body_settings_get_material), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body_settings", "void set_material(physics_material@+ material) property", asFUNCTION(jolt_soft_body_settings_set_material), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectProperty("physics_soft_body_settings", "float edge_compliance", asOFFSET(jolt_soft_body_settings, edge_compliance));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float shear_compliance", asOFFSET(jolt_soft_body_settings, shear_compliance));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float bend_compliance", asOFFSET(jolt_soft_body_settings, bend_compliance));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float pressure", asOFFSET(jolt_soft_body_settings, pressure));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float damping", asOFFSET(jolt_soft_body_settings, damping));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float friction", asOFFSET(jolt_soft_body_settings, friction));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float restitution", asOFFSET(jolt_soft_body_settings, restitution));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float gravity_factor", asOFFSET(jolt_soft_body_settings, gravity_factor));
	engine->RegisterObjectProperty("physics_soft_body_settings", "float vertex_radius", asOFFSET(jolt_soft_body_settings, vertex_radius));
	engine->RegisterObjectProperty("physics_soft_body_settings", "uint iterations", asOFFSET(jolt_soft_body_settings, iterations));
	engine->RegisterObjectProperty("physics_soft_body_settings", "bool double_sided", asOFFSET(jolt_soft_body_settings, double_sided));
	engine->RegisterGlobalFunction("physics_soft_body_settings@ physics_soft_body_cloth_create(uint columns, uint rows, float spacing, float mass = 1.0f)", asFUNCTION(jolt_soft_body_cloth_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_soft_body_settings@ physics_soft_body_ball_create(float radius, uint detail = 3, float mass = 1.0f)", asFUNCTION(jolt_soft_body_ball_create), asCALL_CDECL);
	engine->RegisterGlobalFunction("physics_soft_body_settings@ physics_soft_body_rope_create(float length, uint num_vertices, float mass = 1.0f)", asFUNCTION(jolt_soft_body_rope_create), asCALL_CDECL);

	engine->RegisterObjectType("physics_soft_body", 0, asOBJ_REF);
	engine->RegisterObjectBehaviour("physics_soft_body", asBEHAVE_ADDREF, "void f()", asMETHOD(jolt_soft_body, AddRef), asCALL_THISCALL);
	engine->RegisterObjectBehaviour("physics_soft_body", asBEHAVE_RELEASE, "void f()", asMETHOD(jolt_soft_body, Release), asCALL_THISCALL);
	engine->RegisterObjectMethod("physics_soft_body", "bool get_is_valid() const property", asFUNCTION(jolt_soft_body_get_is_valid), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "physics_world@ get_world() const property", asFUNCTION(jolt_soft_body_get_world), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "physics_body_id get_body() const property", asFUNCTION(jolt_soft_body_get_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "uint get_num_vertices() const property", asFUNCTION(jolt_soft_body_get_num_vertices), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "float get_volume() const property", asFUNCTION(jolt_soft_body_get_volume), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "float get_pressure() const property", asFUNCTION(jolt_soft_body_get_pressure), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void set_pressure(float value) property", asFUNCTION(jolt_soft_body_set_pressure), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "float get_damping() const property", asFUNCTION(jolt_soft_body_get_damping), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void set_damping(float value) property", asFUNCTION(jolt_soft_body_set_damping), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "float get_vertex_radius() const property", asFUNCTION(jolt_soft_body_get_vertex_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void set_vertex_radius(float value) property", asFUNCTION(jolt_soft_body_set_vertex_radius), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "uint get_iterations() const property", asFUNCTION(jolt_soft_body_get_iterations), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void set_iterations(uint value) property", asFUNCTION(jolt_soft_body_set_iterations), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "vector@ get_vertex_position(uint vertex) const", asFUNCTION(jolt_soft_body_get_vertex_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void set_vertex_position(uint vertex, const vector&in position)", asFUNCTION(jolt_soft_body_set_vertex_position), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "vector@ get_vertex_velocity(uint vertex) const", asFUNCTION(jolt_soft_body_get_vertex_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void set_vertex_velocity(uint vertex, const vector&in velocity)", asFUNCTION(jolt_soft_body_set_vertex_velocity), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void move_vertex(uint vertex, const vector&in position, float delta_time)", asFUNCTION(jolt_soft_body_move_vertex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "bool is_vertex_pinned(uint vertex) const", asFUNCTION(jolt_soft_body_is_vertex_pinned), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void pin_vertex(uint vertex)", asFUNCTION(jolt_soft_body_pin_vertex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "void release_vertex(uint vertex)", asFUNCTION(jolt_soft_body_release_vertex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "int get_closest_vertex(const vector&in point) const", asFUNCTION(jolt_soft_body_get_closest_vertex), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "vector@ get_vertex_displacement(uint vertex) const", asFUNCTION(jolt_soft_body_get_vertex_displacement), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "physics_body_id get_vertex_contact_body(uint vertex) const", asFUNCTION(jolt_soft_body_get_vertex_contact_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "vector@ get_vertex_contact_normal(uint vertex) const", asFUNCTION(jolt_soft_body_get_vertex_contact_normal), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "float get_contact_depth(const physics_body_id&in body) const", asFUNCTION(jolt_soft_body_get_contact_depth), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_soft_body", "physics_body_id[]@ get_touching_bodies() const", asFUNCTION(jolt_soft_body_get_touching_bodies), asCALL_CDECL_OBJFIRST);

	engine->RegisterObjectMethod("physics_world", "physics_soft_body@ create_soft_body(physics_soft_body_settings@+ settings, const vector&in position, const quaternion&in rotation = IDENTITY_QUATERNION, uint16 layer = PHYSICS_LAYER_MOVING, physics_activation activation = PHYSICS_ACTIVATE)", asFUNCTION(jolt_world_create_soft_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "physics_soft_body@ get_soft_body(const physics_body_id&in body) const", asFUNCTION(jolt_world_get_soft_body), asCALL_CDECL_OBJFIRST);
	engine->RegisterObjectMethod("physics_world", "uint get_num_soft_bodies() const property", asFUNCTION(jolt_world_get_num_soft_bodies), asCALL_CDECL_OBJFIRST);
}

void RegisterJolt(asIScriptEngine* engine) {
	jolt_ensure_init();
	RegisterJoltMaterial(engine);
	RegisterJoltMathTypes(engine);
	RegisterJoltEnums(engine);
	RegisterJoltBodyID(engine);
	RegisterJoltShape(engine);
	for (const char* type : {"physics_shape", "physics_convex_shape", "physics_sphere_shape", "physics_box_shape", "physics_capsule_shape", "physics_cylinder_shape", "physics_tapered_capsule_shape", "physics_tapered_cylinder_shape", "physics_convex_hull_shape", "physics_plane_shape", "physics_mesh_shape", "physics_height_field_shape", "physics_compound_shape"}) register_sound_shape_type(engine->GetTypeIdByDecl(type), jolt_sound_shape_setup);
	RegisterJoltWorld(engine);
	RegisterJoltCharacter(engine);
	RegisterJoltConstraints(engine);
	RegisterJoltVehicle(engine);
	RegisterJoltSoftBody(engine);
	nvgt_register_raycast_provider_type(engine->GetTypeIdByDecl("physics_world"), jolt_world_get_raycast_provider);
}
