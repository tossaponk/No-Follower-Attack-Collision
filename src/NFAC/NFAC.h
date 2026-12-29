#pragma once
#include <SimpleIni.h>

namespace
{
	thread_local RE::MagicItem* projectileSpell = nullptr;
	thread_local RE::Projectile* rayProjectile = nullptr;

	class MagicHitScope
	{
	public:
		MagicHitScope( RE::MagicItem* a_spell )
		{
			projectileSpell = a_spell;
		}

		~MagicHitScope()
		{
			projectileSpell = nullptr;
		}

		MagicHitScope( const MagicHitScope& ) = delete;
		MagicHitScope& operator=( const MagicHitScope& ) = delete;
	};

	class RayHitScope
	{
	public:
		RayHitScope( RE::Projectile* a_projectile )
		{
			rayProjectile = a_projectile;
		}

		~RayHitScope()
		{
			rayProjectile = nullptr;
		}

		RayHitScope( const RayHitScope& ) = delete;
		RayHitScope& operator=( const RayHitScope& ) = delete;
	};
}

namespace Loki {

	static inline uint32_t GetCurrentGameRuntimeMS()
	{
		return  RE::BSTimer::GetSingleton()->unk20;
	}

	class OnInput :
		public RE::BSTEventSink<RE::InputEvent*> {

	public:
		static OnInput* GetSingleton() {
			static OnInput singleton;
			return &singleton;
		}
		virtual RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>* a_eventSource) override;

	protected:
		OnInput() = default;
		OnInput(const OnInput&) = delete;
		OnInput(OnInput&&) = delete;
		virtual ~OnInput() = default;

		auto operator=(const OnInput&)->OnInput & = delete;
		auto operator=(OnInput&&)->OnInput & = delete;

	};

	class NoFollowerAttackCollision {

	public:
		enum Offset : std::uint32_t {
			kInvalid = static_cast<std::uint32_t>(-1),
			kKeyboardOffset = 0,
			kMouseOffset = 256,
			kGamepadOffset = 266
		};
		static std::uint32_t GetGamepadIndex(RE::BSWin32GamepadDevice::Key a_key)
		{
			using Key = RE::BSWin32GamepadDevice::Key;

			std::uint32_t index;
			switch (a_key)
			{
				case Key::kUp:
					index = 0;
					break;
				case Key::kDown:
					index = 1;
					break;
				case Key::kLeft:
					index = 2;
					break;
				case Key::kRight:
					index = 3;
					break;
				case Key::kStart:
					index = 4;
					break;
				case Key::kBack:
					index = 5;
					break;
				case Key::kLeftThumb:
					index = 6;
					break;
				case Key::kRightThumb:
					index = 7;
					break;
				case Key::kLeftShoulder:
					index = 8;
					break;
				case Key::kRightShoulder:
					index = 9;
					break;
				case Key::kA:
					index = 10;
					break;
				case Key::kB:
					index = 11;
					break;
				case Key::kX:
					index = 12;
					break;
				case Key::kY:
					index = 13;
					break;
				case Key::kLeftTrigger:
					index = 14;
					break;
				case Key::kRightTrigger:
					index = 15;
					break;
				default:
					index = kInvalid;
					break;
			}

			return index != kInvalid ? index + kGamepadOffset : kInvalid;
		}

		NoFollowerAttackCollision() {
			CSimpleIniA ini;
			ini.SetUnicode();
			auto filename = L"Data/SKSE/Plugins/NoFollowerAttackCollisionPlus.ini";
			SI_Error rc = ini.LoadFile(filename);

			toggleKey = ini.GetLongValue("SETTINGS", "key", -1);
			protectNeutralActor = ini.GetBoolValue("SETTINGS", "bProtectNeutralActor", false);
			disableOutsideCombat = ini.GetBoolValue("SETTINGS", "bDisableOutsideCombat", false);
			aggressiveDamageHook = ini.GetBoolValue("SETTINGS", "bAggressiveDamageHook", false);
			projectilePassthrough = ini.GetBoolValue("SETTINGS", "bProjectilePassthrough", true);
			combatGraceTime = (uint32_t)(ini.GetDoubleValue("SETTINGS", "fCombatGraceTime", 5.0f) * 1000);
		}
		~NoFollowerAttackCollision() {

		}
		static NoFollowerAttackCollision* GetSingleton() {
			static NoFollowerAttackCollision* singleton = new NoFollowerAttackCollision();
			return singleton;
		}

		static void InstallDealDamageHook();
		static void InstallMeleeHook();
		static void InstallSweepHook();
		static void InstallArrowHook();
		static void InstallVaildTargetHook();

		// Final fallback hook if the hit goes through other checks
		struct DealDamageHook
		{
			static void* thunk(RE::Actor* a_this, RE::Actor* a_target, RE::Projectile* a_sourceProjectile, bool a_bLeftHand)
			{
				if( a_this && a_target &&
					!IsTargetVaild( a_this, *a_target, nullptr ) )
					return nullptr;

				return func( a_this, a_target, a_sourceProjectile, a_bLeftHand );
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		// This hook includes magic projectile from spells and enchanted arrows
		struct MagicProjectileHitHook
		{
			static void thunk( RE::MagicCaster* a_magicCaster, void* a_unk1, RE::Projectile* a_projectile, RE::TESObjectREFR* a_target, float a_unk2, float a_unk3 )
			{
				auto attacker = a_magicCaster->GetCasterAsActor();

				// This function is only called when there is at least one hostile effect so we don't need additional check
				if( attacker && a_target &&
					attacker->Is( RE::FormType::ActorCharacter ) &&
					a_target->Is( RE::FormType::ActorCharacter ) &&
					!IsTargetVaild( attacker, *a_target, a_projectile ? a_projectile->spell : nullptr ) )
					return;
				
				func( a_magicCaster, a_unk1, a_projectile, a_target, a_unk2, a_unk3 );
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		// Magic projectile fire its hit event separately from applying magic effects. This hook is needed to cancel hit event from firing
		struct MagicProjectileHitEventHook
		{
			static void thunk( RE::Projectile* a_projectile, RE::TESObjectREFR* a_target, RE::NiPoint3* a_unk1, RE::NiPoint3* a_unk2, void* a_unk3 )
			{
				auto actorCause = a_projectile->GetActorCause();
				if( actorCause && actorCause->actor )
				{
					auto attacker = actorCause->actor.get();
					if( attacker && a_target &&
						attacker->Is( RE::FormType::ActorCharacter ) &&
						a_target->Is( RE::FormType::ActorCharacter ) &&
						!IsTargetVaild( attacker.get(), *a_target, a_projectile ? a_projectile->spell : nullptr ) )
						return;
				}

				func( a_projectile, a_target, a_unk1, a_unk2, a_unk3 );
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		struct MagicExplosionHitHook
		{
			// SE version patch
			struct Patch : public Xbyak::CodeGenerator
			{
				Patch( size_t a_retAddr )
				{
					Xbyak::Label callLbl;
					Xbyak::Label retLbl;
					Xbyak::Label retNullLbl;
					Xbyak::Label retNoFFLbl;

					test( r15, r15 );
					je( "NULL" );

					// HitData is at register r12
					mov( rcx, r12 );
					mov( rdx, r15 );
					call( ptr[rip + callLbl] );

					test( al, al );
					je( "NoFF" );

					jmp( ptr[rip + retLbl] );

					L( "NoFF" );
					jmp( ptr[rip + retNoFFLbl] );

					L( "NULL" );
					jmp( ptr[rip + retNullLbl] );

					L( callLbl );
					dq( (size_t)&thunk );

					L( retLbl );
					dq( a_retAddr );

					L( retNullLbl );
					dq( a_retAddr + 0x9 );

					L( retNoFFLbl );
					dq( a_retAddr + 0x287 );

					ready();
				}
			};
			// This struct is not available in CommonLibSSE
			struct ExplosionHitData
			{
				RE::MagicCaster*	caster;				// 00
				uint64_t			unk08;				// 08
				RE::Effect*			applyEffect;		// 10
				RE::Effect*			mainEffect;			// 18
				RE::MagicItem*		spell;				// 20
				uint64_t			unk28;				// 28
				RE::TESObjectREFR*	aggressor;			// 30
				float				magnitudeOverride;	// 38
				uint32_t			unk3C;				// 3C
				RE::NiPoint3*		location;			// 40
				float				area;				// 48
				uint32_t			unk4C;				// 4C
				uint64_t			unk50;				// 50
				uint32_t			unk58;				// 58
				bool				unk5C;				// 5C
				bool				unk5D;				// 5D
				bool				unk5E;				// 5E
				bool				unk5F;				// 5F
			};
			static_assert(sizeof(ExplosionHitData) == 0x60);

#ifdef SKYRIM_SUPPORT_AE
			static uint32_t thunk( ExplosionHitData* a_hitData, RE::TESObjectREFR* a_target )
			{
				// Cancel all effects if at least one of effect is hostile and target is friendly
				if( a_hitData->spell->hostileCount > 0 )
				{
					auto attacker = a_hitData->caster->GetCasterAsActor();
					if( attacker && a_target &&
						attacker->Is( RE::FormType::ActorCharacter ) &&
						a_target->Is( RE::FormType::ActorCharacter ) &&
						!IsTargetVaild( attacker, *a_target, a_hitData->spell ) )
						return 1;
				}

				return func( a_hitData, a_target );
			}
#else
			static bool thunk( ExplosionHitData* a_hitData, RE::TESObjectREFR* a_target )
			{
				// Cancel all effects if at least one of effect is hostile and target is friendly
				if( a_hitData->spell->hostileCount > 0 )
				{
					auto attacker = a_hitData->caster->GetCasterAsActor();
					if( attacker && a_target &&
						attacker->Is( RE::FormType::ActorCharacter ) &&
						a_target->Is( RE::FormType::ActorCharacter ) &&
						!IsTargetVaild( attacker, *a_target, a_hitData->spell ) )
						return false;
				}

				return true;
			}
#endif
			static inline REL::Relocation<decltype(thunk)> func;
		};

		struct ProjectileExplosionHitHook
		{
			static uint64_t thunk( RE::Explosion* a_explosion, RE::TESObjectREFR* a_target, uint32_t a_unk1, uint32_t a_unk2 )
			{
				// Cancel explosion hit handler if friendly fire is off
				auto actorCause = a_explosion->GetActorCause();
				if( actorCause && actorCause->actor )
				{
					auto attacker = actorCause->actor.get();
					auto spell = ( a_explosion && a_explosion->magicCaster ) ? a_explosion->magicCaster->currentSpell : nullptr;
					if( attacker && a_target &&
						attacker->Is( RE::FormType::ActorCharacter ) &&
						a_target->Is( RE::FormType::ActorCharacter ) &&
						!IsTargetVaild( attacker.get(), *a_target, spell ) )
						return 0;
				}

				return func( a_explosion, a_target, a_unk1, a_unk2 );
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		// Magic hits include both from projectile and explosion
		static void InstallMagicHitHook()
		{
			/*
			SkyrimSE.exe+8012CC - 4D 8B CE              - mov r9,r14
			SkyrimSE.exe+8012CF - 4C 8B C6              - mov r8,rsi
			SkyrimSE.exe+8012D2 - 49 8B D4              - mov rdx,r12
			SkyrimSE.exe+8012D5 - 49 8B CF              - mov rcx,r15
			SkyrimSE.exe+8012D8 - E8 B3AADCFF           - call SkyrimSE.exe+5CBD90 <<<<<<
			*/
			//stl::write_thunk_call<MagicProjectileHitHook>( REL::ID( 44206 ).address() + 0x218 );
			auto addr = util::FindPatternInFunction( 
				REL::Relocation<uintptr_t>( RELOCATION_AUTO(43015, 44206) ).address(), 
				"4D 8B CE 4C 8B C6 49 8B D4 49 8B CF E8" );

			if( !addr )
				REX::FAIL( "Cannot find target instruction for MagicProjectileHitHook" );

			stl::write_thunk_call<MagicProjectileHitHook>( addr + 12 );
			REX::INFO( "MagicProjectileHitHook installed" );

			/*
			SkyrimSE.exe+800F79 - 4C 8B 8C 24 C8000000  - mov r9,[rsp+000000C8]
			SkyrimSE.exe+800F81 - 4C 8B C5              - mov r8,rbp
			SkyrimSE.exe+800F84 - 49 8B D6              - mov rdx,r14
			SkyrimSE.exe+800F87 - 48 8B CF              - mov rcx,rdi
			SkyrimSE.exe+800F8A - E8 C10A0000           - call SkyrimSE.exe+801A50 <<<<<<
			*/
			//stl::write_thunk_call<MagicProjectileHitEventHook>( REL::ID( 44205 ).address() + 0x18A );
			addr = util::FindPatternInFunction( 
				REL::Relocation<uintptr_t>( RELOCATION_AUTO(43014, 44205) ).address(), 
				"4C 8B 8C 24 C8 00 00 00 4C 8B C5 49 8B D6 48 8B CF E8" );

			if( !addr )
				REX::FAIL( "Cannot find target instruction for MagicProjectileHitEventHook" );

			stl::write_thunk_call<MagicProjectileHitEventHook>( addr + 17 );
			REX::INFO( "MagicProjectileHitEventHook installed" );

			// Pattern scan does not works with SE as this function call does not exists
			if( Runtime::version <= SKSE::RUNTIME_SSE_1_5_97 )
			{
				auto& trampoline = REL::GetTrampoline();
				REL::Relocation<uintptr_t> hook( REL::ID( 33686 ), 0x73 );
				MagicExplosionHitHook::Patch patch( hook.address() + 5 );
				uintptr_t code = (uintptr_t)trampoline.allocate( patch );
				trampoline.write_jmp<5>( hook.address(), code );
			}
			else
			{
				/*
				SkyrimSE.exe+5CB840 - 48 8B 13              - mov rdx,[rbx]
				SkyrimSE.exe+5CB843 - 48 8D 8D 90010000     - lea rcx,[rbp+00000190]
				SkyrimSE.exe+5CB84A - E8 01410000           - call SkyrimSE.exe+5CF950 <<<<<<
				SkyrimSE.exe+5CB84F - 83 F8 01              - cmp eax,01 < return int32?
				SkyrimSE.exe+5CB852 - 75 09                 - jne SkyrimSE.exe+5CB85D
				*/
				//stl::write_thunk_call<MagicExplosionHitHook>( REL::ID( 34410 ).address() + 0xB9A ); // BAA in 1.7.104
				addr = util::FindPatternInFunction( 
					REL::Relocation<uintptr_t>( REL::ID(34410) ).address(), 
					"48 8B 13 48 8D 8D 90 01 00 00 E8 ?? ?? ?? ?? 83 F8 01" );

				if( !addr )
					REX::FAIL( "Cannot find target instruction for MagicExplosionHitHook" );

				stl::write_thunk_call<MagicExplosionHitHook>( addr + 10 );
			}

			REX::INFO( "MagicExplosionHitHook installed" );

			/*
			SkyrimSE.exe+7E5BEE - 44 0FB6 C8            - movzx r9d,al
			SkyrimSE.exe+7E5BF2 - 45 33 C0              - xor r8d,r8d
			SkyrimSE.exe+7E5BF5 - 48 8B D7              - mov rdx,rdi
			SkyrimSE.exe+7E5BF8 - 48 8B CE              - mov rcx,rsi
			SkyrimSE.exe+7E5BFB - E8 00010000           - call SkyrimSE.exe+7E5D00 <<<<<<
			*/
			//stl::write_thunk_call<ProjectileExplosionHitHook>( REL::ID( 43847 ).address() + 0x18B );
			addr = util::FindPatternInFunction( 
				REL::Relocation<uintptr_t>( RELOCATION_AUTO(42675, 43847) ).address(), 
				"44 0F B6 C8 45 33 C0 48 8B D7 48 8B CE E8" );

			if( !addr )
				REX::FAIL( "Cannot find target instruction for ProjectileExplosionHitHook" );

			stl::write_thunk_call<ProjectileExplosionHitHook>( addr + 13 );
			REX::INFO( "ProjectileExplosionHitHook installed" );
		}

		struct MagicApplyHook // For debug only
		{
			static uint32_t thunk( RE::MagicTarget* a_this, RE::MagicTarget::AddTargetData* a_creationData )
			{
				REL::Relocation<decltype(thunk)> reloc( REL::ID( 38786 ) );
				return reloc( a_this, a_creationData );
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static inline size_t size = 1;
		};

		static void InstallMagicApplyHook()
		{
			// 38786+0x0
			// SkyrimSE.exe+0x659D30+0x0
			stl::write_vfunc<RE::Character, 4, MagicApplyHook>();
			stl::write_vfunc<RE::PlayerCharacter, 4, MagicApplyHook>();
		}

		struct HitDataEvaluateOutcomeHook
		{
			static void thunk( RE::HitData* a_this )
			{
				func( a_this );

				if( a_this->aggressor && a_this->target )
				{
					if( a_this->VATSCommand && a_this->flags.any(RE::HitData::Flag::kPredictDamage) )
					{
						auto aggressor	= a_this->aggressor.get();
						auto target		= a_this->target.get();

						// Spoof the VATS damage when this is a simulated friendly hit to cancel it
						if( !IsTargetVaild( aggressor.get(), *target.get(), nullptr ) )
							a_this->totalDamage = 0;
					}
				}
			}
			static inline REL::Relocation<decltype(thunk)> func;

			static void Install()
			{
				auto addr = (void*)REL::Relocation<uintptr_t>( RELOCATION_ID(42845,44017) ).address();
				MH_CreateHook( addr, thunk,	(void**)&func );
				MH_EnableHook( addr );
			}
		};

		template<class T>
		struct ProjectileHandleHitHook
		{
			// This drops the havok hits when the target is friendly. Allowing the projectile to pass through allies.
			static bool thunk( T* a_this, RE::hkpAllCdPointCollector* a_collector )
			{
				if( projectilePassthrough )
				{
					auto& hits = a_collector->hits;
					int32_t writeIdx = 0;
					for( auto i = 0; i < hits.size(); i++ )
					{
						auto& point			= hits[ i ];
						auto hitRef			= point.rootCollidableB ? RE::TESHavokUtilities::FindCollidableRef( *point.rootCollidableB ) : nullptr;
						auto shooterPtr		= a_this->shooter ? a_this->shooter.get() : nullptr;
						auto shooterActor	= shooterPtr ? shooterPtr->As<RE::Actor>() : nullptr;
						if( shooterActor && hitRef )
						{
							// Check if this is a friendly hit
							if( a_this->shooter && !IsTargetVaild( shooterActor, *hitRef, a_this->spell ) )
								continue; // Drop contact point 
						}

						// Copy the current point to last written index if contact points are deleted
						if( writeIdx != i )
						{
							hits[ writeIdx ] = point;
						}

						writeIdx++;
					}

					// Resize the array to the number of remaining elements
					a_collector->hits._size = writeIdx;
				}

				auto result = func( a_this, a_collector );

				return result;
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static void Install( REL::ID a_vtable, uint64_t a_vfIndex = 0xBE )
			{
				REL::Relocation<uintptr_t> vtbl{ a_vtable };
				func = vtbl.write_vfunc( a_vfIndex, thunk );
			}
		};

		template<class T>
		struct ProjectileRunTargetPickHook
		{
			static bool thunk( T* a_this )
			{
				RayHitScope scope( a_this );

				auto result = func( a_this );

				return result;
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static void Install( REL::ID a_vtable, uint64_t a_vfIndex = 0xB7 )
			{
				REL::Relocation<uintptr_t> vtbl{ a_vtable };
				func = vtbl.write_vfunc( a_vfIndex, thunk );
			}
		};

		struct RayHitCollectorAddRayHook
		{
			static RE::hkpCollidable* GetRootCollidable( const RE::hkpCdBody& a_body )
			{
				const RE::hkpCdBody* root = &a_body;
				while( root->parent )
				{
					root = root->parent;
				}

				return (RE::hkpCollidable*)root;
			}

			// This drops the havok hits when the target is friendly. Allowing the projectile to pass through allies.
			static void thunk( RE::hkpAllRayHitTempCollector* a_this, const RE::hkpCdBody& a_body, const RE::hkpShapeRayCastCollectorOutput& a_hitInfo )
			{
				if( projectilePassthrough && rayProjectile )
				{
					auto shooterPtr		= rayProjectile->shooter ? rayProjectile->shooter.get() : nullptr;
					auto shooterActor	= shooterPtr ? shooterPtr->As<RE::Actor>() : nullptr;
					auto rootCollidable	= GetRootCollidable( a_body );
					auto targetRef		= rootCollidable ? RE::TESHavokUtilities::FindCollidableRef( *rootCollidable ) : nullptr;
					if( shooterActor && targetRef )
					{
						if( !IsTargetVaild( shooterActor, *targetRef, rayProjectile->spell ) )
							return;
					}
				}

				func( a_this, a_body, a_hitInfo );
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static void Install()
			{
				REL::Relocation<uintptr_t> vtbl{ RE::hkpAllRayHitTempCollector::VTABLE[0] };
				func = vtbl.write_vfunc( 0, thunk );
			}
		};

		//
		// 1.6.1170 42436 Magic VATS evaluator +0x109
		/*
		skyrimse:$79FC2C  | 0F94C0                   | sete al                                           |
		skyrimse:$79FC2F  | 45:33C9                  | xor r9d,r9d                                       |
		skyrimse:$79FC32  | 45:33C0                  | xor r8d,r8d                                       |
		skyrimse:$79FC35  | 884424 20                | mov byte ptr ss:[rsp+20],al                       |
		skyrimse:$79FC39  | E8 C22DFCFF              | call skyrimse.7FF620D72A00                        | <--
		skyrimse:$79FC3E  | E9 BD000000              | jmp skyrimse.7FF620DAFD00                         |
		*/
		struct VATSMagicEvaluationHook
		{
			static void thunk( RE::Actor* a_this, RE::ActorMagicCaster* a_magicCaster, bool a_forceEvaluation, RE::TESObjectREFR* a_explicitTarget, bool a_isLeftHand )
			{
				// Capture VATS current spell
				MagicHitScope scope( a_magicCaster->currentSpell );

				func( a_this, a_magicCaster, a_forceEvaluation, a_explicitTarget, a_isLeftHand );
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static void Install()
			{
				//auto addr = REL::Relocation<uintptr_t>( RELOCATION_ID(42436,42436), 0x109 ).address(); //0x79B7DF
				auto addr = util::GetInjectionAddress( RELOCATION_ID( 41362, 42436 ), 
					"45 33 ?? 45 33 ?? 88 ?? 24 20 E8", 0xA, "E8" );

				if( !addr )
					REX::FAIL( "Cannot find target instruction for VATSMagicEvaluationHook" );

				stl::write_thunk_call<VATSMagicEvaluationHook>( addr );
			}
		};

		struct VATSAddCommandHook
		{
			static inline thread_local bool shouldCancelVATS = false;
			static void thunk( RE::VATS* a_VATS, RE::VATSCommand* a_cmd )
			{
				// Cancel VATS if the target is friendly
				if( projectileSpell )
				{
					auto targetRef = a_cmd->targetHandle.get().get();
					shouldCancelVATS = targetRef && !IsTargetVaild( RE::PlayerCharacter::GetSingleton(), *targetRef, projectileSpell );
				}

				// if VATS is cancelled, free the memory without sending it because VATSCommand is normally freed by the VATS singleton
				if( shouldCancelVATS )
				{
					shouldCancelVATS = false;
					RE::free( a_cmd );
				}
				else // Lets everything else through
				{
					func( a_VATS, a_cmd );
				}
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static void Install()
			{
				auto addr = (void*)REL::Relocation<uintptr_t>( RELOCATION_ID( 43091, 44286 ) ).address(); //0x7F1B70

				MH_CreateHook(
					addr,
					thunk,
					(void**)&func
				);

				MH_EnableHook( addr );
			}
		};

		struct PlayerUpdateCombatHook
		{
			static inline bool lastCombatState = false;
			static void thunk( RE::PlayerCharacter* a_this )
			{
				func( a_this );

				lastCombatState = a_this->IsInCombat();

				if( a_this->IsInCombat() )
				{
					playerLastInCombatMS = GetCurrentGameRuntimeMS();
				}
			}
			static inline REL::Relocation<decltype(thunk)> func;
			static void Install()
			{
				REL::Relocation<uintptr_t> vtbl{ RE::PlayerCharacter::VTABLE[0] };
				func = vtbl.write_vfunc( 0xE4, thunk );
			}
		};

		// For debugging only
		struct OnHitEventSink : public RE::BSTEventSink<RE::TESHitEvent>
		{
			// Inherited via BSTEventSink
			virtual RE::BSEventNotifyControl ProcessEvent( const RE::TESHitEvent* a_event, RE::BSTEventSource<RE::TESHitEvent>* a_eventSource ) override
			{
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		static void InstallOnHitEventSink()
		{
			static OnHitEventSink onHitSink;
			RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink( &onHitSink );
		}

		static void InstallInputSink();

		static inline std::uint32_t toggleKey;
		static inline bool		protectNeutralActor;
		static inline bool		disableOutsideCombat;
		static inline bool		aggressiveDamageHook;
		static inline bool		projectilePassthrough;
		static inline uint32_t	combatGraceTime;

		static inline uint32_t	playerLastInCombatMS = 0;

	private:
		// RCX = Aggressor, RDX = Victim, R8 = ???, R9 = ???, XMM0 = ???
		static void MeleeFunction(RE::Character* a_victim, RE::Actor* a_aggressor, std::int64_t a3, char a4, float a5);
		static void SweepFunction(RE::Character* a_victim, RE::Actor* a_aggressor, std::int64_t a3, char a4, float a5);
		static void ArrowFunction(RE::Character* a_victim, RE::Actor* a_aggressor, std::int64_t a3, char a4, float a5);

		static bool IsTargetVaildHook(RE::Actor* a_this, RE::TESObjectREFR& a_target );
		static bool IsTargetVaild(RE::Actor* a_this, RE::TESObjectREFR& a_target, RE::MagicItem* a_sourceSpell = nullptr );

		static bool ShouldProtectAlly();

		static inline REL::Relocation<decltype(MeleeFunction)> _MeleeFunction;
		static inline REL::Relocation<decltype(SweepFunction)> _SweepFunction;
		static inline REL::Relocation<decltype(ArrowFunction)> _ArrowFunction;

	};

}
