#include "axisalignedbb.h"

#include "../../../main/welllovely.h"

jfieldID c_axisalignedbb::s_minX = nullptr;
jfieldID c_axisalignedbb::s_minY = nullptr;
jfieldID c_axisalignedbb::s_minZ = nullptr;
jfieldID c_axisalignedbb::s_maxX = nullptr;
jfieldID c_axisalignedbb::s_maxY = nullptr;
jfieldID c_axisalignedbb::s_maxZ = nullptr;
bool c_axisalignedbb::s_resolved = false;

void c_axisalignedbb::resolve_fields(JNIEnv* env, jobject obj)
{
	if (s_resolved) return;

	auto cls = env->GetObjectClass(obj);

	s_minX = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("minX") : BADLION_CLIENT ? xorstr_("a") : xorstr_("field_72340_a"), xorstr_("D"));
	s_minY = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("minY") : BADLION_CLIENT ? xorstr_("b") : xorstr_("field_72338_b"), xorstr_("D"));
	s_minZ = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("minZ") : BADLION_CLIENT ? xorstr_("c") : xorstr_("field_72339_c"), xorstr_("D"));

	s_maxX = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("maxX") : BADLION_CLIENT ? xorstr_("d") : xorstr_("field_72336_d"), xorstr_("D"));
	s_maxY = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("maxY") : BADLION_CLIENT ? xorstr_("e") : xorstr_("field_72337_e"), xorstr_("D"));
	s_maxZ = env->GetFieldID(cls, CUSTOM_CLIENT ? xorstr_("maxZ") : BADLION_CLIENT ? xorstr_("f") : xorstr_("field_72334_f"), xorstr_("D"));

	env->DeleteLocalRef(cls);

	s_resolved = (s_minX && s_minY && s_minZ && s_maxX && s_maxY && s_maxZ);
}

c_axisalignedbb::c_axisalignedbb(jobject obj)
{
	axis_aligned_obj = obj;
}

c_axisalignedbb::~c_axisalignedbb()
{
	welllovely::instance->get_env()->DeleteLocalRef(axis_aligned_obj);
}

s_axisalignedbb c_axisalignedbb::get_native_boundingbox()
{
	auto env = welllovely::instance->get_env();
	resolve_fields(env, axis_aligned_obj);

	s_axisalignedbb bb{};
	if (!s_resolved) return bb;

	bb.minX = env->GetDoubleField(axis_aligned_obj, s_minX);
	bb.minY = env->GetDoubleField(axis_aligned_obj, s_minY);
	bb.minZ = env->GetDoubleField(axis_aligned_obj, s_minZ);

	bb.maxX = env->GetDoubleField(axis_aligned_obj, s_maxX);
	bb.maxY = env->GetDoubleField(axis_aligned_obj, s_maxY);
	bb.maxZ = env->GetDoubleField(axis_aligned_obj, s_maxZ);

	return bb;
}

void c_axisalignedbb::set_native_boundingbox(s_axisalignedbb target)
{
	set(target.minX, target.minY, target.minZ, target.maxX, target.maxY, target.maxZ);
}

void c_axisalignedbb::set(double minX, double minY, double minZ, double maxX, double maxY, double maxZ)
{
	auto env = welllovely::instance->get_env();
	resolve_fields(env, axis_aligned_obj);
	if (!s_resolved) return;

	env->SetDoubleField(axis_aligned_obj, s_minX, minX);
	env->SetDoubleField(axis_aligned_obj, s_minY, minY);
	env->SetDoubleField(axis_aligned_obj, s_minZ, minZ);

	env->SetDoubleField(axis_aligned_obj, s_maxX, maxX);
	env->SetDoubleField(axis_aligned_obj, s_maxY, maxY);
	env->SetDoubleField(axis_aligned_obj, s_maxZ, maxZ);
}
