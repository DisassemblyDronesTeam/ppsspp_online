// Copyright (c) 2025- PPSSPP Project.

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 2.0 or later versions.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License 2.0 for more details.

// A copy of the GPL 2.0 should have been included with the program.
// If not, see http://www.gnu.org/licenses/

// Official git repository and contact information can be found at
// https://github.com/hrydgard/ppsspp and http://www.ppsspp.org/.


#include "Core/HLE/sceNet_lib.h"

#include "Core/HLE/FunctionWrappers.h"
#include "Core/HLE/HLE.h"
#include "Core/Core.h"

#include <cstring>
#include <string>


// This is one of the firmware modules (pspnet.prx), the official PSP games can't call these funcs
// Fortunately, because this is badly implemented currently. Need to go through all this and make
// it safe.

// Ugh, this is ugly.
u32 sceNetStrtoul(const char *str, u32 strEndAddrPtr, int base) {
	// Redirect that to libc
	char* str_end = nullptr;
	u32 res = std::strtoul(str, &str_end, base);

	// Remap the pointer
	u32 psp_str_end = Memory::GetAddressFromHostPointer(str_end);
	if (Memory::IsValid4AlignedAddress(psp_str_end)) {
		Memory::WriteUnchecked_U32(psp_str_end, strEndAddrPtr);
	}
	return hleLogDebug(Log::sceNet, res);
}

u32 sceNetMemmove(void* dest, u32 srcPtr, u32 count) {
	if (!Memory::IsValidAddress(srcPtr)) {
		return hleLogError(Log::sceNet, -1, "sceNetMemmove: Invalid source pointer 0x%08X", srcPtr);
	}
	// Redirect that to libc
	void* host_ptr = std::memmove(
		dest, Memory::GetPointerUnchecked(srcPtr), count
	);

	// Remap the pointer
	u32 res = Memory::GetAddressFromHostPointer(host_ptr);
	return hleLogDebug(Log::sceNet, res);
}

u32 sceNetStrcpy(void* dest, const char *src) {
	// Redirect that to libc
	char* host_ptr = std::strcpy(static_cast<char*>(dest), src);

	// Remap the pointer
	u32 res = Memory::GetAddressFromHostPointer(host_ptr);
	return hleLogDebug(Log::sceNet, res);
}

s32 sceNetStrncmp(const char *lhs, const char *rhs, u32 count) {
	// Redirect that to libc
	s32 res = std::strncmp(lhs, rhs, count);

	return hleLogDebug(Log::sceNet, res);
}

s32 sceNetStrcasecmp(const char *lhs, const char *rhs) {
	// Redirect that to eh... what is this, a libc extension?
	s32 res = strcasecmp(lhs, rhs);

	return hleLogDebug(Log::sceNet, res);
}

s32 sceNetStrcmp(const char *lhs, const char *rhs) {
	// Redirect that to libc
	s32 res = std::strcmp(lhs, rhs);

	return hleLogDebug(Log::sceNet, res);
}

u32 sceNetStrncpy(void *dest, const char *src, u32 count) {
	// Redirect that to libc
	char* host_ptr = std::strncpy(static_cast<char*>(dest), src, count);

	// Remap the pointer
	u32 res = Memory::GetAddressFromHostPointer(host_ptr);
	return hleLogDebug(Log::sceNet, res);
}

u32 sceNetStrchr(void *str, int ch) {
	// For some reason it doesn't build for me if I make 'str' a const char *
	// At the same time I can't make it char *, because then WrapU_CI won't work

	// Redirect that to libc
	char* host_ptr = std::strchr(static_cast<char*>(str), ch);

	// Remap the pointer
	u32 res = Memory::GetAddressFromHostPointer(host_ptr);
	return hleLogDebug(Log::sceNet, res);
}

u32 sceNetStrlen(const char* str) {
	// Redirect that to libc
	u32 res = (u32)std::strlen(str);

	return hleLogDebug(Log::sceNet, res);
}

s32 sceNetMemcmp(u32 lhsPtr, u32 rhsPtr, u32 count) {
	// Redirect that to libc
	s32 res = std::memcmp(Memory::GetPointerOrException(lhsPtr), Memory::GetPointerOrException(rhsPtr), count);

	return hleLogDebug(Log::sceNet, res);
}

static int sceNetSprintf(MIPSState *mips, u32 dst, u32 fmt) {
	std::string result;
	if (!HLEFormatPrintf(mips, fmt, 2, &result)) {
		return hleLogError(Log::sceNet, -1, "invalid format or arguments");
	}
	const size_t size = result.size() + 1;
	if (size > Memory::MaxSizeAtAddress(dst)) {
		return hleLogError(Log::sceNet, -1, "invalid output buffer");
	}
	memcpy(Memory::GetPointerWriteUnchecked(dst), result.c_str(), size);
	return hleLogDebug(Log::sceNet, (int)result.size());
}

static int sceNetTolower(int ch) {
	ch = (s8)ch;
	return ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch;
}

static int sceNetToupper(int ch) {
	ch = (s8)ch;
	return ch >= 'a' && ch <= 'z' ? ch - ('a' - 'A') : ch;
}

// pspnet.prx 6.61 exposes the ASCII classification bits used by libhttp.prx.
static int sceNetCtype(int ch) {
	if (ch == ' ') {
		return 0x18;
	}
	if (ch >= '\t' && ch <= '\r') {
		return 0x08;
	}
	if (ch >= '0' && ch <= '9') {
		return 0x04;
	}
	if (ch >= 'A' && ch <= 'Z') {
		return ch <= 'F' ? 0x41 : 0x01;
	}
	if (ch >= 'a' && ch <= 'z') {
		return ch <= 'f' ? 0x42 : 0x02;
	}
	if (ch >= '!' && ch <= '~') {
		return 0x10;
	}
	return ch >= 0 && ch <= 0x7F ? 0x20 : 0;
}

static int sceNetStrncasecmp(const char *lhs, const char *rhs, u32 count) {
	return hleLogDebug(Log::sceNet, strncasecmp(lhs, rhs, count));
}

static u32 sceNetStrrchr(u32 str, int ch) {
	if (!Memory::IsValidNullTerminatedString(str)) {
		return hleLogError(Log::sceNet, 0, "invalid string");
	}
	const char *start = Memory::GetCharPointerUnchecked(str);
	const char *match = std::strrchr(start, ch);
	return hleLogDebug(Log::sceNet, match ? str + (u32)(match - start) : 0);
}

static u32 sceNetStrcat(u32 dst, u32 src) {
	if (!Memory::IsValidNullTerminatedString(dst) || !Memory::IsValidNullTerminatedString(src)) {
		return hleLogError(Log::sceNet, 0, "invalid string");
	}
	const char *source = Memory::GetCharPointerUnchecked(src);
	const size_t dstLen = strlen(Memory::GetCharPointerUnchecked(dst));
	const size_t srcSize = strlen(source) + 1;
	if (dstLen + srcSize > Memory::MaxSizeAtAddress(dst)) {
		return hleLogError(Log::sceNet, 0, "invalid output buffer");
	}
	memmove(Memory::GetPointerWriteUnchecked(dst) + dstLen, source, srcSize);
	return hleLogDebug(Log::sceNet, dst);
}


const HLEFunction sceNet_lib[] = {
	{0X1858883D, nullptr,                        "sceNetRand",                  'i', ""       },
	{0X2A73ADDC, &WrapU_CUI<sceNetStrtoul>,      "sceNetStrtoul",               'i', "sxi"    },
	{0X4753D878, &WrapU_VUU<sceNetMemmove>,      "sceNetMemmove",               'i', "xxx"    },
	{0X80C9F02A, &WrapU_VC<sceNetStrcpy>,        "sceNetStrcpy",                'i', "xs"     },
	{0X94DCA9F0, &WrapI_CCU<sceNetStrncmp>,      "sceNetStrncmp",               'i', "ssx"    },
	{0X9CFBC7E3, &WrapI_CC<sceNetStrcasecmp>,    "sceNetStrcasecmp",            'i', "ss"     },
	{0XA0F16ABD, &WrapI_CC<sceNetStrcmp>,        "sceNetStrcmp",                'i', "ss"     },
	{0XB5CE388A, &WrapU_VCU<sceNetStrncpy>,      "sceNetStrncpy",               'i', "xsx"    },
	{0XBCBE14CF, &WrapU_VI<sceNetStrchr>,        "sceNetStrchr",                'i', "si"     },
	{0XCF705E46, &WrapI_UU<sceNetSprintf>,       "sceNetSprintf",               'i', "xx"     },
	{0XD8722983, &WrapU_C<sceNetStrlen>,         "sceNetStrlen",                'i', "s"      },
	{0XE0A81C7C, &WrapI_UUU<sceNetMemcmp>,       "sceNetMemcmp",                'i', "xxx"    },
	{0X5705F6F9, &WrapU_UU<sceNetStrcat>,        "sceNetStrcat",                'x', "xs"     },
	{0X750F705D, &WrapI_I<sceNetCtype>,         "sceNet_lib_750F705D",         'i', "i"      },
	{0X96EF9DA1, &WrapI_I<sceNetTolower>,       "sceNetTolower",               'i', "i"      },
	{0XB9085A96, &WrapI_CCU<sceNetStrncasecmp>, "sceNetStrncasecmp",           'i', "ssx"    },
	{0XC13C9307, &WrapI_I<sceNetToupper>,       "sceNetToupper",               'i', "i"      },
	{0XF48963C6, &WrapU_UI<sceNetStrrchr>,      "sceNetStrrchr",               'x', "xi"     },
};


void Register_sceNet_lib() {
	RegisterHLEModule("sceNet_lib", ARRAY_SIZE(sceNet_lib), sceNet_lib);
}
