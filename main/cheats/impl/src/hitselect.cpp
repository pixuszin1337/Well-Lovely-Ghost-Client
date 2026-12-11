#include "../headers/hitselect.h"

void c_hitselect::on_tick(std::shared_ptr<c_context> ctx)
{
	(void)ctx;
}

void c_hitselect::on_render()
{
	ui::slider_int(xorstr_("Hurt threshold"), &m_threshold, 1, 10);
}

bool c_hitselect::should_attack(JNIEnv* env, jobject target)
{
	if (!s_instance || !s_instance->enabled)
		return true;

	auto cls = env->GetObjectClass(target);
	auto fid = env->GetFieldID(cls,
		CUSTOM_CLIENT ? xorstr_("hurtTime") : BADLION_CLIENT ? xorstr_("au") : xorstr_("field_70737_aq"),
		xorstr_("I"));
	if (env->ExceptionCheck()) env->ExceptionClear();
	env->DeleteLocalRef(cls);

	if (!fid)
		return true;

	int hurt_time = env->GetIntField(target, fid);
	return hurt_time <= s_instance->m_threshold;
}
