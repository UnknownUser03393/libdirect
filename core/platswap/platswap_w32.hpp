#pragma once
#ifdef _WIN32

#include <windows.h>

#else
#define HANDLE void*
#define DWORD unsigned
#define LPSECURITY_ATTRIBUTES void*
#define LPSTR const char*
HANDLE CreateFileA(const char* path, DWORD access, DWORD share,
				   LPSECURITY_ATTRIBUTES sa, DWORD create, DWORD attr, LPSTR name);
const int GENERIC_READ = 0x01;
const int GENERIC_WRITE = 0x10;
const int OPEN_ALWAYS = 0x00000004;
const int FILE_ATTRIBUTE_NORMAL = 0x00000000;
#define INVALID_HANDLE_VALUE (HANDLE)-1
typedef union {
	unsigned HighPart;
	unsigned LowPart;
	unsigned QuadPart;
} LARGE_INTEGER;
const int PAGE_READWRITE = 0x04;
const int FILE_MAP_ALL_ACCESS = 0x000F;
const int FILE_BEGIN = 0;
bool SetFilePointerEx(HANDLE hFile, LARGE_INTEGER li, DWORD* dwNewHigh, DWORD dwMoveMethod);
bool SetEndOfFile(HANDLE hFile);
void CloseHandle(HANDLE h);
HANDLE CreateFileMappingA(HANDLE hFile, LPSECURITY_ATTRIBUTES sa, DWORD prot, DWORD high, DWORD low, LPSTR name);
void* MapViewOfFile(HANDLE hMap, DWORD access, DWORD low, DWORD high, DWORD size);
void UnmapViewOfFile(void* baseAddress);
#endif

#include <stdexcept>
#include <utility>

namespace platswap {

	class mapped_file {
	public:
		mapped_file() noexcept
				: ptr_(nullptr), size_(0), file_(INVALID_HANDLE_VALUE), mapping_(nullptr) {}

		mapped_file(const char *path, size_t size)
				: ptr_(nullptr), size_(0), file_(INVALID_HANDLE_VALUE), mapping_(nullptr) {
			try {
				file_ = CreateFileA(
						path,
						GENERIC_READ | GENERIC_WRITE,
						0,
						NULL,
						OPEN_ALWAYS,
						FILE_ATTRIBUTE_NORMAL,
						NULL
				);
				if (file_ == INVALID_HANDLE_VALUE)
					throw std::runtime_error("CreateFile failed");

				LARGE_INTEGER li;
				li.QuadPart = size;

				if (!SetFilePointerEx(file_, li, NULL, FILE_BEGIN) ||
				    !SetEndOfFile(file_)) {
					throw std::runtime_error("resize failed");
				}

				mapping_ = CreateFileMappingA(
						file_,
						NULL,
						PAGE_READWRITE,
						li.HighPart,
						li.LowPart,
						NULL
				);
				if (!mapping_)
					throw std::runtime_error("CreateFileMapping failed");

				ptr_ = MapViewOfFile(
						mapping_,
						FILE_MAP_ALL_ACCESS,
						0,
						0,
						size
				);
				if (!ptr_)
					throw std::runtime_error("MapViewOfFile failed");

				size_ = size;
			} catch (...) {
				release();
				throw;
			}
		}

		~mapped_file() noexcept {
			release();
		}

		mapped_file(const mapped_file &) = delete;

		mapped_file &operator=(const mapped_file &) = delete;

		mapped_file(mapped_file &&other) noexcept
				: ptr_(other.ptr_), size_(other.size_),
				  file_(other.file_), mapping_(other.mapping_) {
			other.ptr_ = nullptr;
			other.size_ = 0;
			other.file_ = INVALID_HANDLE_VALUE;
			other.mapping_ = nullptr;
		}

		mapped_file &operator=(mapped_file &&other) noexcept {
			if (this != &other) {
				release();
				ptr_ = other.ptr_;
				size_ = other.size_;
				file_ = other.file_;
				mapping_ = other.mapping_;
				other.ptr_ = nullptr;
				other.size_ = 0;
				other.file_ = INVALID_HANDLE_VALUE;
				other.mapping_ = nullptr;
			}
			return *this;
		}

		void *data() const noexcept { return ptr_; }

		size_t size() const noexcept { return size_; }

		explicit operator bool() const noexcept { return ptr_ != nullptr; }

	private:
		void release() noexcept {
			if (ptr_) {
				UnmapViewOfFile(ptr_);
				ptr_ = nullptr;
			}
			if (mapping_) {
				CloseHandle(mapping_);
				mapping_ = nullptr;
			}
			if (file_ != INVALID_HANDLE_VALUE) {
				CloseHandle(file_);
				file_ = INVALID_HANDLE_VALUE;
			}
			size_ = 0;
		}

		void *ptr_;
		size_t size_;
		HANDLE file_;
		HANDLE mapping_;
	};

}
