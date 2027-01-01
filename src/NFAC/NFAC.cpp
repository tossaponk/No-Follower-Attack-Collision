#include "NFAC.h"

static inline bool toggle = true;
uintptr_t funcCheckValidTargetOriginal = 0;
uintptr_t funcPCCheckValidTargetOriginal = 0;

void Loki::NoFollowerAttackCollision::InstallDealDamageHook() {
	if( aggressiveDamageHook )
	{
		void* target = (void*)REL::ID( RELOCATION_AUTO(37673, 38627) ).address();
		MH_CreateHook(
			target,
			DealDamageHook::thunk,
			(void**)&DealDamageHook::func
		);

		MH_EnableHook( target );
	}
}

void Loki::NoFollowerAttackCollision::InstallMeleeHook() {
	//REL::Relocation<std::uintptr_t> MeleeHook{ REL::ID(38603) }; //+45A
	/*
	SkyrimSE.exe+6CC32D - 45 0FB6 CD            - movzx r9d,r13b
	SkyrimSE.exe+6CC331 - 45 33 C0              - xor r8d,r8d
	SkyrimSE.exe+6CC334 - 48 8B D6              - mov rdx,rsi
	SkyrimSE.exe+6CC337 - 48 8B CF              - mov rcx,rdi
	SkyrimSE.exe+6CC33A - E8 B10F0000           - call SkyrimSE.exe+6CD2F0
	*/
	auto addr = util::FindPatternInFunction( 
		REL::Relocation<uintptr_t>( RELOCATION_AUTO(37650, 38603) ).address(), 
		"45 0F B6 ?? 45 33 C0 48 8B D6 48 8B CF E8" );

	if( !addr )
		REX::FAIL( "Cannot find target instruction for InstallMeleeHook" );

	auto& trmp = REL::GetTrampoline();
	_MeleeFunction = trmp.write_call<5>(addr + 13, MeleeFunction);

	REX::INFO("Unk Hook injected");
}

void Loki::NoFollowerAttackCollision::InstallSweepHook() {
	//REL::Relocation<std::uintptr_t> SweepHook{ REL::ID(38603) }; //+40A
	/*
	SkyrimSE.exe+6CC2DE - 45 33 C9              - xor r9d,r9d
	SkyrimSE.exe+6CC2E1 - 45 33 C0              - xor r8d,r8d
	SkyrimSE.exe+6CC2E4 - 48 8B D3              - mov rdx,rbx
	SkyrimSE.exe+6CC2E7 - 48 8B CF              - mov rcx,rdi
	SkyrimSE.exe+6CC2EA - E8 01100000           - call SkyrimSE.exe+6CD2F0
	*/
	auto addr = util::FindPatternInFunction( 
		REL::Relocation<uintptr_t>( RELOCATION_AUTO(37689, 38603) ).address(), 
		"45 33 C9 45 33 C0 48 8B D3 48 8B ?? E8" );

	if( !addr )
		REX::FAIL( "Cannot find target instruction for InstallSweepHook" );

	auto& trmp = REL::GetTrampoline();
	_SweepFunction = trmp.write_call<5>(addr + 12, SweepFunction);

	REX::INFO("Unk Hook 2 injected");
}

void Loki::NoFollowerAttackCollision::InstallArrowHook() {
	//REL::Relocation<std::uintptr_t> arrowHook{ REL::ID(44218) }; //+90
	/*
	SkyrimSE.exe+802FC4 - 45 33 C9              - xor r9d,r9d
	SkyrimSE.exe+802FC7 - 4C 8B C6              - mov r8,rsi
	SkyrimSE.exe+802FCA - 48 8B D5              - mov rdx,rbp
	SkyrimSE.exe+802FCD - 48 8B CF              - mov rcx,rdi
	SkyrimSE.exe+802FD0 - E8 1BA3ECFF           - call SkyrimSE.exe+6CD2F0
	*/
	auto addr = util::FindPatternInFunction( 
		REL::Relocation<uintptr_t>( RELOCATION_AUTO(43027, 44218) ).address(), 
		"45 33 C9 4C 8B C6 48 8B D5 48 8B CF E8" );

	if( !addr )
		REX::FAIL( "Cannot find target instruction for InstallArrowHook" );

	auto& trmp = REL::GetTrampoline();
	_ArrowFunction = trmp.write_call<5>(addr + 12, ArrowFunction);

	REX::INFO("Arrow hook injected");
}

// This hook is used as a fallback if the magic hook somehow failed.
// It prevents hostile effects from applying but not the pain so the target might retaliate despite taking no harm.
void Loki::NoFollowerAttackCollision::InstallVaildTargetHook()
{
	// REL::ID(261397) SE
	// REL::ID(207886) AE
	REL::Relocation<uintptr_t> vtbl{ RELOCATION_AUTO(261397, 207886) };
	funcCheckValidTargetOriginal = vtbl.write_vfunc( 0xD6, &Loki::NoFollowerAttackCollision::IsTargetVaildHook );

	// REL::ID(261916) SE
	// REL::ID(208040) AE
	REL::Relocation<uintptr_t> vtblPC{ RELOCATION_AUTO(261916, 208040) };
	funcPCCheckValidTargetOriginal = vtblPC.write_vfunc( 0xD6, &Loki::NoFollowerAttackCollision::IsTargetVaildHook );
}

void Loki::NoFollowerAttackCollision::InstallInputSink() {
	auto deviceMan = RE::BSInputDeviceManager::GetSingleton();
	deviceMan->AddEventSink(OnInput::GetSingleton());
}

void Loki::NoFollowerAttackCollision::MeleeFunction(RE::Character* a_aggressor, RE::Actor* a_victim, std::int64_t a3, char a4, float a5) {

	if (!a_victim || !a_aggressor || !toggle) { return _MeleeFunction(a_aggressor, a_victim, a3, a4, a5); }

	if( !IsTargetVaild( a_aggressor, *a_victim, nullptr ) ) return;

	return _MeleeFunction(a_aggressor, a_victim, a3, a4, a5);

}

void Loki::NoFollowerAttackCollision::SweepFunction(RE::Character* a_aggressor, RE::Actor* a_victim, std::int64_t a3, char a4, float a5) {

	if (!a_victim || !a_aggressor || !toggle) { return _SweepFunction(a_aggressor, a_victim, a3, a4, a5); }

	if( !IsTargetVaild( a_aggressor, *a_victim, nullptr ) ) return;

	return _SweepFunction(a_aggressor, a_victim, a3, a4, a5);

}

void Loki::NoFollowerAttackCollision::ArrowFunction(RE::Character* a_aggressor, RE::Actor* a_victim, std::int64_t a3, char a4, float a5) {

	if (!a_victim || !a_aggressor || !toggle) { return _ArrowFunction(a_aggressor, a_victim, a3, a4, a5); }

	if( !IsTargetVaild( a_aggressor, *a_victim, nullptr ) ) return;

	return _ArrowFunction(a_aggressor, a_victim, a3, a4, a5);

}

bool Loki::NoFollowerAttackCollision::IsTargetVaildHook( RE::Actor* a_this, RE::TESObjectREFR& a_target )
{
	return IsTargetVaild( a_this, a_target, nullptr );
}

RE::Actor* GetRootController( RE::Actor* a_actor )
{
	size_t maxControllerDepth = 16;
	for( size_t depth = 0; depth < maxControllerDepth; depth++ )
	{
		RE::ActorPtr followTarget{nullptr};
		if( a_actor->currentProcess && a_actor->currentProcess->followTarget )
			RE::LookupReferenceByHandle( a_actor->currentProcess->followTarget, followTarget );

		auto commander = a_actor->GetCommandingActor();
		auto controller = commander ? commander.get() : (followTarget ? followTarget.get() : nullptr);

		if( !controller || controller == a_actor )
			break;

		if( controller->IsPlayerTeammate() )
			return RE::PlayerCharacter::GetSingleton();

		a_actor = controller;
	}

	return a_actor;
}

bool IsControllerHostileToActor( RE::Actor* a_this, RE::Actor* a_actor )
{
	bool isHostile = a_actor->IsHostileToActor( a_this );
	size_t maxControllerDepth = 16;
	for( size_t depth = 0; depth < maxControllerDepth; depth++ )
	{
		if( isHostile || a_actor == nullptr )
			break;

		RE::ActorPtr followTarget{nullptr};
		if( a_actor->currentProcess && a_actor->currentProcess->followTarget )
			RE::LookupReferenceByHandle( a_actor->currentProcess->followTarget, followTarget );

		auto commander = a_actor->GetCommandingActor();
		auto controller = commander ? commander.get() : (followTarget ? followTarget.get() : nullptr);

		a_actor = controller;

		if( controller )
			isHostile = controller->IsHostileToActor( a_this );
	}

	return isHostile;
}

bool IsInsidePlayerCombatGroup( RE::Actor* a_actor )
{
	auto player = RE::PlayerCharacter::GetSingleton();
	auto combatGroup = a_actor->GetCombatGroup();

	return combatGroup && combatGroup == player->GetCombatGroup();
}

bool Loki::NoFollowerAttackCollision::IsTargetVaild( RE::Actor* a_this, RE::TESObjectREFR& a_target, RE::MagicItem* a_sourceSpell )
{
	bool isValid = true;
	if( a_target.Is( RE::FormType::ActorCharacter ) && toggle )
	{
		auto target = static_cast<RE::Actor*>( &a_target );
		if( !target->IsDead() && !target->IsHostileToActor( a_this ) )
		{
			auto targetController		= GetRootController( target );
			auto thisController			= GetRootController( a_this );

			// Allow non-hostile spells to hit regardless of friend status
			bool isAttackHostile		= a_sourceSpell ? a_sourceSpell->hostileCount > 0 : true;
			if( !isAttackHostile )
				return true;

			bool isThisPlayer			= a_this->IsPlayerRef();
			bool isThisTeammate			= a_this->IsPlayerTeammate();
			bool isThisControlledByPC	= thisController->IsPlayerRef();
			bool isThisInPlayerGroup	= IsInsidePlayerCombatGroup( a_this );
			bool isTargetPlayer			= target->IsPlayerRef();
			bool isTargetTeammate		= target->IsPlayerTeammate();
			bool isTargetControlledByPC	= targetController->IsPlayerRef();
			bool isTargetInPlayerGroup	= IsInsidePlayerCombatGroup( target );
			bool isTargetAGuard			= target->IsGuard();
			bool isTargetAMount			= target->IsAMount();

			// Prevent player's team from hitting each other, a guard or a mount.
			if( (isThisPlayer || isThisTeammate || isThisControlledByPC || isThisInPlayerGroup) &&
				(isTargetPlayer || isTargetTeammate || isTargetControlledByPC || isTargetInPlayerGroup || isTargetAGuard || isTargetAMount) )
				isValid = false;

			// Protect neutral actor if desired
			if( protectNeutralActor )
			{
				// If a neutral is controlled by any hostile in the chain of command, do not protect it.
				// This allow a summoned creature owned by hostile actor to be attacked.
				isValid =
					IsControllerHostileToActor( a_this, target ) ||
					IsControllerHostileToActor( thisController, target );
			}

			// Override valid status if set to disable outside combat
			if( !isValid && !ShouldProtectAlly() )
				isValid = true;
		}
	}

	//return isValid;
	// 41241
	if( a_this->IsPlayerRef() )
	{
		using func_t = bool( RE::Actor*, RE::TESObjectREFR& );// decltype(&IsTargetVaild);
		REL::Relocation<func_t> func( funcPCCheckValidTargetOriginal );
		return isValid && func( a_this, a_target );
	}
	else
	{
		using func_t = bool( RE::Actor*, RE::TESObjectREFR& );
		REL::Relocation<func_t> func( funcCheckValidTargetOriginal );
		return isValid && func( a_this, a_target );
	}
}

bool Loki::NoFollowerAttackCollision::ShouldProtectAlly()
{
	auto player = RE::PlayerCharacter::GetSingleton();
	if( disableOutsideCombat && player && !player->IsInCombat() )
	{
		if( GetCurrentGameRuntimeMS() > playerLastInCombatMS + combatGraceTime )
			return false;
	}

	return true;
}

RE::BSEventNotifyControl Loki::OnInput::ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>* a_eventSource) {
	using EventType = RE::INPUT_EVENT_TYPE;
	using DeviceType = RE::INPUT_DEVICE;

	for (auto event = *a_event; event; event = event->next) {
		if (event->eventType != EventType::kButton) {
			continue;
		}

		auto button = skyrim_cast<RE::ButtonEvent*>(event);
		if (button->IsDown()) {
			auto key = button->idCode;
			switch (button->device.get()) {

				case DeviceType::kMouse: {
					key += NoFollowerAttackCollision::kMouseOffset;
					break;
				}

				case DeviceType::kKeyboard: {
					key += NoFollowerAttackCollision::kKeyboardOffset;
					break;
				}

				case DeviceType::kGamepad: {
					key = NoFollowerAttackCollision::GetGamepadIndex((RE::BSWin32GamepadDevice::Key)key);
					break;
				}

				default: continue;

			}

			auto ui = RE::UI::GetSingleton();
			auto controlmap = RE::ControlMap::GetSingleton();
			if (ui->GameIsPaused() || !controlmap->IsMovementControlsEnabled()) {
				continue;
			}

			//RE::ConsoleLog::GetSingleton()->Print("mod key -> %i", NoFollowerAttackCollision::toggleKey);
			//RE::ConsoleLog::GetSingleton()->Print("event key -> %i", key);
			if (key == NoFollowerAttackCollision::toggleKey) {
				if (!toggle) {
					toggle = true;
					RE::SendHUDMessage::ShowHUDMessage("NFAC: On");
				} else {
					toggle = false;
					RE::SendHUDMessage::ShowHUDMessage("NFAC: Off");
				}
			}
		}
	}

	return RE::BSEventNotifyControl::kContinue;
}
