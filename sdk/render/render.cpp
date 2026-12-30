#include "render.h"

#include "../minecraft/mappings.h"
#include "../minecraft/minecraft.h"

#include <algorithm>
#include <cstring>

namespace {
	using sdk::mapped_name;

	template<class T, size_t N>
	bool copy_buffer(JNIEnv* env, jclass cls, const char* name, const char* signature, T(&out)[N])
	{
		const auto id = jni::find_static_field(env, cls, name, signature);
		if (!id)
			return false;

		const jni::local_ref<> buffer(env, env->GetStaticObjectField(cls, id));
		const auto data = buffer ? env->GetDirectBufferAddress(buffer) : nullptr;
		if (!data)
			return false;

		std::memcpy(out, data, sizeof(out));
		return true;
	}

	bool read_matrices(JNIEnv* env, sdk::s_view& view)
	{
		const auto cls = sdk::find_class(env, sdk::mapped_class{ "net.minecraft.client.renderer.ActiveRenderInfo", "auz" });
		if (!cls)
			return false;

		const mapped_name modelview{ "MODELVIEW", "b", sdk::pick("field_74594_j", "field_178812_b") };
		const mapped_name projection{ "PROJECTION", "c", sdk::pick("field_74595_k", "field_178813_c") };
		const mapped_name viewport{ "VIEWPORT", "a", sdk::pick("field_74597_i", "field_178814_a") };

		return copy_buffer(env, cls, modelview, "Ljava/nio/FloatBuffer;", view.modelview)
			&& copy_buffer(env, cls, projection, "Ljava/nio/FloatBuffer;", view.projection)
			&& copy_buffer(env, cls, viewport, "Ljava/nio/IntBuffer;", view.viewport);
	}

	bool read_render_pos(JNIEnv* env, sdk::vec3d& out)
	{
		const bool per_instance = sdk::version == sdk::e_version::v1_8_9 && !BADLION_CLIENT;

		jni::local_ref<> manager;
		if (per_instance)
		{
			const jni::local_ref<> mc(env, sdk::instance->get_minecraft());
			manager = jni::get_object(env, mc, mapped_name{ "renderManager", "", "field_175616_W" },
				"Lnet/minecraft/client/renderer/entity/RenderManager;");
			if (!manager)
				return false;
		}

		const auto cls = per_instance ? jni::class_of(env, manager)
			: sdk::find_class(env, sdk::mapped_class{ "net.minecraft.client.renderer.entity.RenderManager", "bhc" });
		if (!cls)
			return false;

		const auto find = per_instance ? jni::find_field : jni::find_static_field;
		const auto x = find(env, cls, mapped_name{ "renderPosX", "b", "field_78725_b" }, "D");
		const auto y = find(env, cls, mapped_name{ "renderPosY", "c", "field_78726_c" }, "D");
		const auto z = find(env, cls, mapped_name{ "renderPosZ", "d", "field_78723_d" }, "D");
		if (!x || !y || !z)
			return false;

		const auto read = [&](jfieldID id) {
			return per_instance ? env->GetDoubleField(manager, id) : env->GetStaticDoubleField(cls, id);
		};
		out = { read(x), read(y), read(z) };
		return true;
	}
}

sdk::s_box2d sdk::project_box(const s_view& view, const sdk::vec3d& feet, double width, double height)
{
	const auto project = [&](double x, double y, double z, float& out_x, float& out_y) {
		const sdk::vec3d relative{ x - view.render_pos.x, y - view.render_pos.y, z - view.render_pos.z };
		return sdk::util::world_to_screen(relative, view.modelview, view.projection, view.viewport, out_x, out_y);
	};

	s_box2d box{};
	box.feet_valid = project(feet.x, feet.y, feet.z, box.feet_x, box.feet_y);
	box.head_valid = project(feet.x, feet.y + height, feet.z, box.head_x, box.head_y);

	float min_x = 1e9f, min_y = 1e9f, max_x = -1e9f, max_y = -1e9f;
	const double half = width * 0.5;

	for (int corner = 0; corner < 8; ++corner)
	{
		float x, y;
		if (!project(feet.x + (corner & 1 ? half : -half), feet.y + (corner & 2 ? height : 0.0),
			feet.z + (corner & 4 ? half : -half), x, y))
			return box;

		min_x = (std::min)(min_x, x);
		min_y = (std::min)(min_y, y);
		max_x = (std::max)(max_x, x);
		max_y = (std::max)(max_y, y);
	}

	box.box_valid = true;
	box.min_x = min_x;
	box.min_y = min_y;
	box.max_x = max_x;
	box.max_y = max_y;
	return box;
}

sdk::s_view sdk::c_render::capture()
{
	const auto env = welllovely::instance->get_env();
	s_view view{};
	view.valid = read_matrices(env, view) && read_render_pos(env, view.render_pos);
	return view;
}
