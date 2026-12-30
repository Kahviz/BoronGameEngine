#pragma once

#include <format>
#include <string>
#include <source_location>

#ifdef BGE_VULKAN
#include <vulkan/vulkan.h>
#endif

#include "Logger/Logger.h"
#include "BoronPlatform.h"
#include "GraphicsAPI.h"

#ifdef BGE_WIN
	#include <comdef.h>
#endif


class BGE_ASSERTS {
public:
#ifdef _DEBUG
	template<typename T>
	static bool BGE_ASSERT_PTR_IMPL(
		const T& ptr,
		const std::string& message,
		const std::source_location& location = std::source_location::current())
	{
		if (ptr == nullptr) {
			std::string errorMsg = std::format(
				"BGE_ASSERT_PTR failed: pointer is nullptr!\n"
				"Message: {}\n"
				"File: {} (line: {})",
				message,
				location.file_name(),
				location.line()
			);

			CreateError(errorMsg);

			return false;
		}

		return true;
	}

	template<typename T>
	static bool BGE_ASSERT_CONDITION_IMPL(T&& condition, const std::string& message,
		const std::string& conditionStr,
		const std::source_location& location = std::source_location::current()) {
		if (!condition) {
			std::string errorMsg = std::format("BGE_ASSERT failed: {} is false!\nMessage: {}\nFile: {} (line: {})",
				conditionStr, message,
				location.file_name(), location.line());
			CreateError(errorMsg);

			return false;
		}

		return true;
	}

#ifdef BGE_VULKAN
	template<typename Result>
	static bool BGE_ASSERT_VKRESULT_IMPL(Result result, const std::string& message,
		const std::string& conditionStr = "",
		const std::source_location& location = std::source_location::current()) {

		if (result != VK_SUCCESS) {
			std::string errorName;
			switch (result) {
			case VK_ERROR_OUT_OF_HOST_MEMORY: errorName = "VK_ERROR_OUT_OF_HOST_MEMORY"; break;
			case VK_ERROR_OUT_OF_DEVICE_MEMORY: errorName = "VK_ERROR_OUT_OF_DEVICE_MEMORY"; break;
			case VK_ERROR_INITIALIZATION_FAILED: errorName = "VK_ERROR_INITIALIZATION_FAILED"; break;
			case VK_ERROR_DEVICE_LOST: errorName = "VK_ERROR_DEVICE_LOST"; break;
			case VK_ERROR_OUT_OF_DATE_KHR: errorName = "VK_ERROR_OUT_OF_DATE_KHR"; break;
			case VK_ERROR_SURFACE_LOST_KHR: errorName = "VK_ERROR_SURFACE_LOST_KHR"; break;
			default: errorName = std::format("VkResult code: {}", static_cast<int>(result)); break;
			}

			std::string errorMsg = std::format(
				"BGE_ASSERT_VKRESULT failed: {}\n"
				"Result: {}\n"
				"Message: {}\n"
				"Location: {} (line: {})",
				conditionStr.empty() ? errorName : conditionStr,
				errorName,
				message,
				location.file_name(),
				location.line()
			);

			CreateError(errorMsg);

			std::exit(-100);
		}

		return true;
	}
#endif

#ifdef BGE_WIN
	static bool BGE_ASSERT_HRESULT_IMPL(
		HRESULT result,
		const std::string& message,
		const std::string& conditionStr = "",
		const std::source_location& location = std::source_location::current())
	{
		if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
			if (FAILED(result)) {
				_com_error err(result);
				std::string errorName = err.ErrorMessage();

				std::string errorMsg = std::format(
					"BGE_ASSERT_HRESULT failed: {}\n"
					"Result: {}\n"
					"Message: {}\n"
					"Location: {} (line: {})",
					conditionStr.empty() ? errorName : conditionStr,
					errorName,
					message,
					location.file_name(),
					location.line()
				);

				CreateError(errorMsg);

				return false;
			}
		}

		return true;
	}
#endif

#ifdef BGE_VULKAN
	template<typename T>
	static bool BGE_ASSERT_VK_HANDLE_IMPL(T handle, const std::string& message,
		const std::source_location& location = std::source_location::current()) {

		if (handle == VK_NULL_HANDLE) {
			std::string errorMsg = std::format("BGE_ASSERT failed: Vulkan handle is VK_NULL_HANDLE!\nMessage: {}\nFile: {} (line: {})",
				message,
				location.file_name(), location.line());

			CreateError(errorMsg);

			return false;
		}
		return true;
	}
#endif

	#ifdef BGE_VULKAN
	#define BGE_VK_ASSERT(handle, message) \
			BGE_ASSERTS::BGE_ASSERT_VK_HANDLE_IMPL(handle, message)
	#else
	#define BGE_VK_ASSERT(handle, message) ((void)(handle), true )
	#endif

	#define BGE_ASSERT(condition, message) \
			BGE_ASSERTS::BGE_ASSERT_CONDITION_IMPL(condition, message, #condition)

	#define BGE_ASSERT_PTR(ptr, message) \
			BGE_ASSERTS::BGE_ASSERT_PTR_IMPL(ptr, message)

	#ifdef BGE_VULKAN
	#define BGE_ASSERT_VKRESULT(VkResult, message) \
			BGE_ASSERTS::BGE_ASSERT_VKRESULT_IMPL(VkResult, message, #VkResult)
	#else
	#define BGE_ASSERT_VKRESULT(expr, message) ((void)(expr), true )
	#endif

	#ifdef BGE_WIN
	#define BGE_ASSERT_HRESULT(HResult, message) \
			BGE_ASSERTS::BGE_ASSERT_HRESULT_IMPL(HResult, message, #HResult)
	#else
	#define BGE_ASSERT_HRESULT(expr, message) ((void)(expr), true )
	#endif

	#else
	#define BGE_ASSERT_VKRESULT(expr, message) ((void)(expr), true )
	#define BGE_VK_ASSERT(handle, message) ((void)(handle), true )
	#define BGE_ASSERT(condition, message) ((void)(condition), true )
	#define BGE_ASSERT_HRESULT(expr, message) ((void)(expr), true )
	#define BGE_ASSERT_PTR(ptr, message) ((void)(ptr), true )
	#endif
};