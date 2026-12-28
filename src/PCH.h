#pragma once

#define NOMMNOSOUND
#define NOMINMAX

#include <RE/Skyrim.h>
#include <REX/REX.h>
#include <SKSE/SKSE.h>

#ifdef NDEBUG
#	include <spdlog/sinks/basic_file_sink.h>
#else
#	include <spdlog/sinks/msvc_sink.h>
#endif

#include <xbyak\xbyak.h>
#include <SimpleIni.h>
#include <MinHook.h>

namespace stl
{
	[[noreturn]]
	inline void report_and_fail( std::string_view msg )
	{
		REX::CRITICAL( "{}", msg );
		std::terminate();
	}

	inline void trim(std::string& s)
	{
		const auto first = s.find_first_not_of(" \t\n\r\f\v");

		if (first == std::string::npos) {
			s.clear();
			return;
		}

		const auto last = s.find_last_not_of(" \t\n\r\f\v");

		s.erase(last + 1);
		s.erase(0, first);
	}
}

using namespace std::literals;

namespace logger = SKSE::log;

namespace stl
{
	template <class T, std::size_t N = 5>
	void write_thunk_call(std::uintptr_t a_src)
	{
		auto& trampoline = REL::GetTrampoline();

		T::func = trampoline.write_call<N>(a_src, T::thunk);
	}

	template <class T>
	void write_patch_call( std::uintptr_t a_src, Xbyak::CodeGenerator& a_code )
	{
		auto& trampoline = REL::GetTrampoline();
		auto target = trampoline.allocate( a_code );

		T::func = trampoline.write_call<5>( a_src, target );
	}

	template <class T>
	void write_patch_branch( std::uintptr_t a_src, Xbyak::CodeGenerator& a_code )
	{
		auto& trampoline = REL::GetTrampoline();
		auto target = trampoline.allocate( a_code );

		T::func = trampoline.write_jmp<5>( a_src, target );
	}

	template <class F, size_t index, class T>
	void write_vfunc()
	{
		REL::Relocation<std::uintptr_t> vtbl{ F::VTABLE[index] };
		T::func = vtbl.write_vfunc(T::size, T::thunk);
	}

	template <class F, class T>
	void write_vfunc()
	{
		write_vfunc<F, 0, T>();
	}
}

namespace Runtime
{
	inline constexpr REL::Version SSE_1_7_99(1, 7, 99, 0);
	inline constexpr REL::Version MIN_ADDRESS_LIBRARY_V5 = SSE_1_7_99;

	inline REL::Version version{};

	[[nodiscard]] inline bool IsAtLeast1_7_99() noexcept
	{
		return version >= Runtime::SSE_1_7_99;
	}
}

namespace util
{
	struct PatternToken
	{
		bool wildcard;
		uint8_t value;
	};

	inline std::vector<PatternToken> ParsePattern( std::string_view a_pattern )
	{
		std::vector<PatternToken> result;

		for( size_t i = 0; i < a_pattern.size(); )
		{
			while( i < a_pattern.size() && isspace( (unsigned char)a_pattern[ i ] ) )
			{
				++i;
			}

			if( i >= a_pattern.size() )
			{
				break;
			}

			if( a_pattern[ i ] == '?' )
			{
				result.push_back( { true, 0 } );

				if( i + 1 < a_pattern.size() && a_pattern[ i + 1 ] == '?' )
				{
					++i;
				}

				++i;
				continue;
			}

			unsigned int value = 0;

			std::from_chars(
				a_pattern.data() + i,
				a_pattern.data() + i + 2,
				value,
				16 );

			result.push_back(
				{
					false,
					(uint8_t)value
				} );

			i += 2;
		}

		return result;
	}

	inline uintptr_t FindPatternInFunction( uintptr_t a_function, std::string_view a_pattern, size_t a_maxScan = 0x4000, bool a_stopAtPadding = true )
	{
		auto pattern = ParsePattern( a_pattern );

		if( pattern.empty() )
		{
			return 0;
		}

		auto ptr = (uint8_t*)a_function;

		while( (uintptr_t)ptr < a_function + a_maxScan )
		{
			if( a_stopAtPadding && *(uint32_t*)ptr == 0xCCCCCCC3 )
			{
				return 0;
			}

			bool match = true;

			for( size_t i = 0; i < pattern.size(); ++i )
			{
				if( !pattern[ i ].wildcard && ptr[ i ] != pattern[ i ].value )
				{
					match = false;
					break;
				}
			}

			if( match )
			{
				return (uintptr_t)ptr;
			}

			++ptr;
		}

		return 0;
	}

	inline uintptr_t ResolveCallTarget( uintptr_t a_call )
	{
		auto offset = *(int32_t*)( a_call + 1 );

		return a_call + 5 + offset;
	}

	static uintptr_t GetInjectionAddress( uint64_t a_relocID, const char* a_pattern, uint64_t a_offset = 0, const char* a_targetInstruction = NULL )
	{
		auto addr = FindPatternInFunction( REL::Relocation<uintptr_t>( REL::ID(a_relocID) ).address(), a_pattern );
		if( addr )
		{
			addr += a_offset;
			if( a_targetInstruction )
			{
				auto targetCheck = FindPatternInFunction( addr, a_targetInstruction, 6 );
				if( targetCheck != addr )
					return NULL;
			}

			return addr;
		}

		return NULL;
	}

	static uintptr_t GetInjectionAddress( REL::ID a_relocation, const char* a_pattern, uint64_t a_offset = 0, const char* a_targetInstruction = NULL )
	{
		auto addr = FindPatternInFunction( a_relocation.address(), a_pattern );
		if( addr )
		{
			addr += a_offset;
			if( a_targetInstruction )
			{
				auto targetCheck = FindPatternInFunction( addr, a_targetInstruction, 6 );
				if( targetCheck != addr )
					return NULL;
			}

			return addr;
		}

		return NULL;
	}
}


#define DLLEXPORT __declspec(dllexport)

#include "Version.h"

#define min(a,b) ((a) > (b) ? (b) : (a))
#define max(a,b) ((a) < (b) ? (b) : (a))
#define RELOCATION_AUTO(SE,AE) (Runtime::version <= SKSE::RUNTIME_SSE_1_5_97 ? REL::ID(SE) : REL::ID(AE))
