#pragma once

#include <jni.h>

namespace packet {

	void init(JNIEnv* env);

	void send(JNIEnv* env, jobject player, jobject pkt);

	jobject build_c03_player(JNIEnv* env, bool on_ground);

	jobject build_c04_position(JNIEnv* env, double x, double y, double z, bool on_ground);

	jobject build_c0a_animation(JNIEnv* env);

	jobject build_c02_use_entity(JNIEnv* env, int entity_id, int action);
}
