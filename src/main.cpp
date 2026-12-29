#include "NFAC/NFAC.h"

SKSE_PLUGIN_QUERY(const SKSE::QueryInterface* a_skse, SKSE::PluginInfo* a_info)
{
	REX::INFO("NoFollowerAttackCollision v3.4.0");

	a_info->infoVersion = SKSE::PluginInfo::kVersion;
	a_info->name = "loki_NoFollowerAttackCollisionPlus";
	a_info->version = 1;

	if (a_skse->IsEditor()) {
		REX::CRITICAL("Loaded in editor, marking as incompatible"sv);
		return false;
	}

	const auto ver = a_skse->RuntimeVersion();
	if (ver < SKSE::RUNTIME_SSE_1_5_39) {
		REX::CRITICAL(FMT_STRING("Unsupported runtime version {}"), ver.string());
		return false;
	}

	return true;
}

static void SKSEMessageHandler(SKSE::MessagingInterface::Message* message) {

	auto ptr = Loki::NoFollowerAttackCollision::GetSingleton();

	switch (message->type) {
		case SKSE::MessagingInterface::kDataLoaded: {
			ptr->InstallInputSink();
			break;
		}
		case SKSE::MessagingInterface::kNewGame: {
			break;
		}
		case SKSE::MessagingInterface::kPostLoadGame: {
			break;
		}
		case SKSE::MessagingInterface::kPostLoad: {
			ptr->InstallDealDamageHook();
			ptr->InstallMeleeHook();
			ptr->InstallSweepHook();
			ptr->InstallArrowHook();
			ptr->InstallVaildTargetHook();
			ptr->InstallMagicHitHook();
			//ptr->InstallMagicApplyHook();
			//ptr->InstallOnHitEventSink();

			Loki::NoFollowerAttackCollision::VATSAddCommandHook::Install();
			Loki::NoFollowerAttackCollision::VATSMagicEvaluationHook::Install();
			Loki::NoFollowerAttackCollision::RayHitCollectorAddRayHook::Install();
			Loki::NoFollowerAttackCollision::PlayerUpdateCombatHook::Install();
			break;
		}
		case SKSE::MessagingInterface::kPostPostLoad: {
			Loki::NoFollowerAttackCollision::HitDataEvaluateOutcomeHook::Install();

			// Taken from ALD hook
			Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::ArrowProjectile>::Install( RE::ArrowProjectile::VTABLE[0] );
			//Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::BarrierProjectile>::Install( RE::BarrierProjectile::VTABLE[0] );
			Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::BeamProjectile>::Install( RE::BeamProjectile::VTABLE[0] );
			Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::ConeProjectile>::Install( RE::ConeProjectile::VTABLE[0] );
			Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::FlameProjectile>::Install( RE::FlameProjectile::VTABLE[0] );
			//Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::GrenadeProjectile>::Install( RE::GrenadeProjectile::VTABLE[0] );
			Loki::NoFollowerAttackCollision::ProjectileHandleHitHook<RE::MissileProjectile>::Install( RE::MissileProjectile::VTABLE[0] );

			Loki::NoFollowerAttackCollision::ProjectileRunTargetPickHook<RE::BeamProjectile>::Install( RE::BeamProjectile::VTABLE[0] );
			Loki::NoFollowerAttackCollision::ProjectileRunTargetPickHook<RE::FlameProjectile>::Install( RE::FlameProjectile::VTABLE[0] );
			break;
		}
		default:
			break;
	}

}

#ifdef SKYRIM_SUPPORT_AE
extern "C" DLLEXPORT constinit auto SKSEPlugin_Version = []() 
{
	SKSE::PluginVersionData v;

	v.PluginVersion(1);
	v.PluginName("loki_NoFollowerAttackCollisionPlus"sv);

	v.UsesAddressLibrary();
	v.UsesUpdatedStructs();
	v.CompatibleVersions({SKSE::RUNTIME_SSE_LATEST});

	return v;
}();
#endif
SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, { .log = true,
		.logName = Version::PROJECT.data(),
		.trampoline = true,
		.trampolineSize = 450 });

	MH_Initialize();

	Runtime::version = a_skse->RuntimeVersion();

	REX::INFO("Game version : {}", Runtime::version);

#ifdef SKYRIM_SUPPORT_AE
	if constexpr (SKSE::RUNTIME_SSE_LATEST < Runtime::MIN_ADDRESS_LIBRARY_V5) {
		if (Runtime::version >= Runtime::MIN_ADDRESS_LIBRARY_V5) {
			REX::FAIL(
				"You are using a newer version of Skyrim than this version of {0} supports.\n"
				"Install the correct version of {0} for your game version.\n"
				"Runtime: {1}\n"
				"Supported: 1.6.1170 (Steam) / 1.6.1179 (GOG)",
				Version::PROJECT, Runtime::version);
		}
	}
#endif

	if( !SKSE::GetMessagingInterface()->RegisterListener( SKSEMessageHandler ) )
		return false;

#ifdef _DEBUG
	//while( !IsDebuggerPresent() ) Sleep(100);
#endif

	return true;
}

// 0x627930 + 0x2DD     37650	627930
// 0x627930 + 0x374     37650	627930
// 0x62B870 + 0xDD      37689	62b870
