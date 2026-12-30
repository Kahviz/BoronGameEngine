#pragma once

#if defined(_WIN32)
	#define BGE_WIN
#elif defined(__linux__)
	#define BGE_LINUX
#elif defined(__APPLE__)
	#include <TargetConditionals.h>
#if defined(TARGET_OS_MAC)
	#define BGE_MACOS
#endif
#else
	#error "Unsupported platform!"
#endif

#ifdef BGE_WIN
#define platform_slash '\\'
#else
#define platform_slash '/'
#endif