#include "class_dump.h"

#include "welllovely.h"
#include "../sdk/minecraft/jvmti_util.h"
#include "../sdk/minecraft/mappings.h"
#include "../sdk/utils/paths.h"

#include <algorithm>
#include <fstream>
#include <initializer_list>

namespace {
	constexpr const char* separator = "=====================================\n";
	constexpr const char* lunar_box = "com.moonsworth.lunar.IHCCRCCOHRCCIORHHCROORROCICRHI.OICRICHRROHOCOOHIOIRIIHIICIOCC.IOHOHIHHHHORRCCRHCRCHCRIOIHRHH";

	struct target {
		const char* name;
		const char* label;
	};

	enum class modifiers { static_only, all };

	struct dump_file {
		std::filesystem::path path;
		std::ofstream out;
	};

	dump_file open(const char* file_name, const char* title)
	{
		const auto dir = paths::data_dir();
		if (dir.empty())
			return {};

		std::filesystem::create_directories(dir);
		dump_file file{ dir / file_name };
		file.out.open(file.path);
		file.out << separator
			<< " " << title << " - WellLovely\n"
			<< " Versao: " << sdk::version_string() << "\n"
			<< separator << "\n";
		return file;
	}

	void write_heading(std::ostream& out, const char* text)
	{
		out << "\n" << separator << " SCAN: " << text << "\n" << separator;
	}

	void write_fields(std::ostream& out, const std::vector<jvmti::member>& fields, const std::string& indent, modifiers shown)
	{
		out << indent << "FIELDS (" << fields.size() << "):\n";
		for (const auto& field : fields)
		{
			out << indent << "  " << field.name << " " << field.signature;
			if (field.is_static())
				out << " [static]";
			if (field.is_final() && shown == modifiers::all)
				out << " [final]";
			out << "\n";
		}
	}

	void write_methods(std::ostream& out, const std::vector<jvmti::member>& methods, const std::string& indent)
	{
		out << indent << "METHODS (" << methods.size() << "):\n";
		for (const auto& method : methods)
			out << indent << "  " << method.name << " " << method.signature << "\n";
	}

	void write_targets(std::ostream& out, JNIEnv* env, std::initializer_list<target> targets, modifiers shown)
	{
		for (const auto& [name, label] : targets)
		{
			out << "=== " << name << " (" << label << ") ===";

			const auto cls = sdk::find_class(env, name);
			if (!cls)
			{
				out << " NOT FOUND\n\n";
				continue;
			}

			out << "\n";
			write_fields(out, jvmti::fields_of(cls), "  ", shown);
			write_methods(out, jvmti::methods_of(cls), "  ");
			out << "\n";
		}
	}

	void write_render_candidates(std::ostream& out, JNIEnv* env)
	{
		for (const auto cls : jvmti::loaded_classes(env))
		{
			const auto signature = jvmti::signature_of(cls);
			if (signature.size() < 2 || signature[0] != 'L' || signature.find('/') != std::string::npos)
				continue;

			const auto fields = jvmti::fields_of(cls);
			const auto count_static = [&](const char* type) {
				return std::count_if(fields.begin(), fields.end(),
					[&](const jvmti::member& f) { return f.is_static() && f.signature == type; });
			};

			const bool is_render_info = count_static("Ljava/nio/FloatBuffer;") >= 2 && count_static("Ljava/nio/IntBuffer;") >= 1;
			const bool is_render_manager = count_static("D") >= 3 && fields.size() >= 5 && fields.size() <= 30;
			if (!is_render_info && !is_render_manager)
				continue;

			out << "=== " << signature.substr(1, signature.size() - 2)
				<< (is_render_info ? " (ActiveRenderInfo?)" : "")
				<< (is_render_manager ? " (RenderManager?)" : "")
				<< " ===\n";
			write_fields(out, fields, "  ", modifiers::static_only);
			out << "\n";
		}
	}

	void write_box_candidates(std::ostream& out, JNIEnv* env)
	{
		for (const auto cls : jvmti::loaded_classes(env))
		{
			const auto signature = jvmti::signature_of(cls);
			for (const auto word : { "AABB", "Aligned", "BoundingBox", "boundingBox" })
			{
				if (signature.find(word) == std::string::npos)
					continue;
				out << "  MATCH: " << signature << "\n";
				break;
			}
		}
	}

	void write_box_implementors(std::ostream& out, JNIEnv* env)
	{
		const auto box = sdk::find_class(env, lunar_box);
		if (!box)
		{
			out << "  BB interface NOT FOUND\n";
			return;
		}

		for (const auto cls : jvmti::loaded_classes(env))
		{
			jboolean is_interface = JNI_FALSE;
			jvmti_env->IsInterface(cls, &is_interface);
			if (is_interface || !env->IsAssignableFrom(cls, box) || env->IsSameObject(cls, box))
				continue;

			out << "  IMPLEMENTOR: " << jvmti::signature_of(cls) << "\n";
			write_fields(out, jvmti::fields_of(cls), "    ", modifiers::all);
			write_methods(out, jvmti::methods_of(cls), "    ");
			out << "\n";
		}
	}
}

void class_dump::write_vanilla()
{
	auto [path, out] = open("vanilla_dump.txt", "VANILLA DUMP");
	if (!out.is_open())
		return;

	const auto env = welllovely::instance->get_env();
	write_targets(out, env, {
		{ "ave",  "Minecraft" },
		{ "pk",   "Entity" },
		{ "bew",  "EntityPlayerSP" },
		{ "bdb",  "WorldClient" },
		{ "aug",  "AxisAlignedBB" },
		{ "auh",  "MovingObjectPosition" },
		{ "axu",  "GuiScreen" },
		{ "avl",  "Timer" },
		{ "avh",  "GameSettings" },
	}, modifiers::static_only);

	write_heading(out, "ActiveRenderInfo + RenderManager");
	out << "Procurando classes com static FloatBuffer (ARI) e static double renderPos (RM)...\n\n";
	write_render_candidates(out, env);

	out << "Dump completo. Use os nomes acima para preencher os '?' no codigo.\n";
	wrapper::dbg_log("Vanilla dump: " + path.string());
}

void class_dump::write_custom()
{
	auto [path, out] = open("custom_dump.txt", "CUSTOM CLIENT DUMP");
	if (!out.is_open())
		return;

	const auto env = welllovely::instance->get_env();
	write_targets(out, env, {
		{ "net.minecraft.client.Minecraft",                         "Minecraft" },
		{ "net.minecraft.entity.Entity",                            "Entity" },
		{ "net.minecraft.entity.EntityLivingBase",                  "EntityLivingBase" },
		{ "net.minecraft.client.entity.EntityPlayerSP",             "EntityPlayerSP" },
		{ "net.minecraft.util.AxisAlignedBB",                       "AxisAlignedBB" },
		{ "net.minecraft.util.Vec3",                                "Vec3" },
		{ "net.minecraft.world.World",                              "World" },
		{ "net.minecraft.client.multiplayer.WorldClient",           "WorldClient" },
		{ "net.minecraft.client.multiplayer.PlayerControllerMP",    "PlayerControllerMP" },
		{ lunar_box,                                                "Lunar BB Wrapper" },
	}, modifiers::all);

	write_heading(out, "classes com 'AABB' ou 'Aligned' no nome");
	out << "\n";
	write_box_candidates(out, env);

	write_heading(out, "implementors da interface Lunar BB Wrapper");
	out << "\n";
	write_box_implementors(out, env);

	out << "\nDump completo.\n";
	wrapper::dbg_log("Custom client dump: " + path.string());
}
