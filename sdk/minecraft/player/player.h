#pragma once

#include "../minecraft.h"

class c_axisalignedbb;
struct s_axisalignedbb;

class c_player {
private:
	jobject player_obj;
public:
	c_player(jobject obj);
	~c_player();

	bool is_invisible();
	bool is_sprinting();
	/// EntityLivingBase.getAIMoveSpeed() — velocidade real de movimento (sprint x1.3,
	/// poção de Speed, attribute). É o argumento exato de moveRelative no chão.
	/// Retorna -1 se o método não existir (caller usa estimativa).
	float get_ai_move_speed();
	float get_hurt_time();
	float get_moveforward();
	float get_movestrafe();
	sdk::vec3d get_motion_vector();
	void get_motion_vector(sdk::vec3d vec);
	bool is_on_ground();
	float get_health();
	sdk::vec3d get_position();
	void set_yaw(float yaw);
	void add_yaw(float delta); /// soma no yaw E no prevYaw (não briga com a interpolação da câmera)
	float get_yaw();
	void set_pitch(float pitch);
	float get_pitch();
	std::shared_ptr<c_axisalignedbb> get_bounding_box();
	void set_bounding_box(s_axisalignedbb bb); /// cria uma AABB nova e seta (p/ 1.8, BB imutável)
	double get_distance_to(std::shared_ptr<c_player>);
	void set_sprinting(bool value);
	sdk::vec3d get_last_tick_pos();
	void set_fall_distance(float v); /// Entity.fallDistance — pra NoFall
	float get_fall_distance();      /// Entity.fallDistance (leitura) — pra Clutch
	void set_hurt_time(int v);       /// Entity.hurtTime — pra NoHurtCam
	void set_on_ground(bool v);      /// Entity.onGround — pra Criticals
	void set_sneaking(bool v);       /// Entity.setSneaking(Z)V — pra SafeWalk
	void set_move_forward(float v);  /// EntityLivingBase.moveForward — pra NoSlowdown/InvWalk
	void set_move_strafe(float v);   /// EntityLivingBase.moveStrafing — pra NoSlowdown/InvWalk
	void set_position(sdk::vec3d pos);
	std::string get_name();          /// Entity.getName()/getCommandSenderName() — pros NameTags

	const jobject get_object()
	{
		return player_obj;
	}
};