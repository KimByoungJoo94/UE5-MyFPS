#include "MyGameplayTags.h"

namespace MyGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Type_Unarmed, "Weapon.Type.Unarmed");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Type_Pistol, "Weapon.Type.Pistol");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Type_Rifle, "Weapon.Type.Rifle");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Type_Shotgun, "Weapon.Type.Shotgun");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Type_GrenadeLauncher, "Weapon.Type.GrenadeLauncher");

	UE_DEFINE_GAMEPLAY_TAG(Event_Equipment_Equip, "Event.Equipment.Equip");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Interaction, "Ability.Interaction");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Weapon_Fire, "Ability.Weapon.Fire");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Weapon_Reload, "Ability.Weapon.Reload");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Weapon_HoldBreath, "Ability.Weapon.HoldBreath");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Weapon_ThrowGrenade, "Ability.Weapon.ThrowGrenade");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_Equipping, "State.Weapon.Equipping");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_Firing, "State.Weapon.Firing");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_Reloading, "State.Weapon.Reloading");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_ThrowingGrenade, "State.Weapon.ThrowingGrenade");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_Aiming, "State.Weapon.Aiming");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_HoldingBreath, "State.Weapon.HoldingBreath");
	UE_DEFINE_GAMEPLAY_TAG(State_Weapon_BreathExhausted, "State.Weapon.BreathExhausted");
	UE_DEFINE_GAMEPLAY_TAG(State_Movement_Sprinting, "State.Movement.Sprinting");
	UE_DEFINE_GAMEPLAY_TAG(State_Movement_Crouching, "State.Movement.Crouching");
	UE_DEFINE_GAMEPLAY_TAG(State_Movement_Sliding, "State.Movement.Sliding");
	UE_DEFINE_GAMEPLAY_TAG(State_Character_Dead, "State.Character.Dead");
	UE_DEFINE_GAMEPLAY_TAG(Data_Damage, "Data.Damage");
}
