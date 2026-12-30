#pragma once
// Minimal stand-ins for the handful of Unreal Engine core types that
// BridgeFrameCodec.cpp and BridgeWebSocket.h use, so the real, unmodified
// codec source compiles outside the engine. Bounds are checked the way UE's
// TArray checks them in non-shipping builds (check() aborts).

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef int8_t   int8;
typedef int16_t  int16;
typedef int32_t  int32;
typedef int64_t  int64;
typedef char     TCHAR;
#define TEXT(x) x

#define MCP_SHIM_CHECK(c) do { if (!(c)) { std::fprintf(stderr, "check failed: %s\n", #c); std::abort(); } } while (0)

template <typename T>
class TArray
{
public:
	int32 Num() const { return (int32)Data.size(); }
	T* GetData() { return Data.data(); }
	const T* GetData() const { return Data.data(); }
	T& operator[](int32 i) { MCP_SHIM_CHECK(i >= 0 && i < Num()); return Data[(size_t)i]; }
	const T& operator[](int32 i) const { MCP_SHIM_CHECK(i >= 0 && i < Num()); return Data[(size_t)i]; }
	int32 Add(const T& v) { Data.push_back(v); return Num() - 1; }
	void Append(const T* Ptr, int32 Count)
	{
		MCP_SHIM_CHECK(Count >= 0);
		if (Count > 0) { MCP_SHIM_CHECK(Ptr != nullptr); Data.insert(Data.end(), Ptr, Ptr + Count); }
	}
	void Append(const TArray<T>& Other) { Data.insert(Data.end(), Other.Data.begin(), Other.Data.end()); }
	void Reset() { Data.clear(); }
	void RemoveAt(int32 Index, int32 Count)
	{
		MCP_SHIM_CHECK(Index >= 0 && Count >= 0 && Index + Count <= Num());
		Data.erase(Data.begin() + Index, Data.begin() + Index + Count);
	}
private:
	std::vector<T> Data;
};

class FString
{
public:
	FString() {}
	FString(const char* s) : S(s) {}
	FString& operator=(const char* s) { S = s; return *this; }
	const char* operator*() const { return S.c_str(); }
	static FString Printf(const char* Fmt, ...)
	{
		char Buf[512];
		va_list Ap; va_start(Ap, Fmt);
		std::vsnprintf(Buf, sizeof(Buf), Fmt, Ap);
		va_end(Ap);
		return FString(Buf);
	}
	std::string S;
};

class FTCHARToUTF8
{
public:
	explicit FTCHARToUTF8(const char* s) : S(s) {}
	int32 Length() const { return (int32)S.size(); }
	const char* Get() const { return S.c_str(); }
private:
	std::string S;
};

struct FMath
{
	template <typename T> static T Min(T a, T b) { return a < b ? a : b; }
};
