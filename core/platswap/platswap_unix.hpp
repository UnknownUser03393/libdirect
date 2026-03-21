#pragma once
#ifdef __linux__
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#else

#include <stdint.h>

const int PROT_READ = 0x01;
const int PROT_WRITE = 0x02;
const int MAP_SHARED = 0x01;
#define MAP_FAILED ((void*)-1)

const int O_RDWR = 0x02;
const int O_CREAT = 0x40;

extern "C" {
int open(const char *path, int flags, ...);
int close(int fd);
int ftruncate(int fd, long length);
void *mmap(void *addr, size_t len, int prot, int flags, int fd, long offset);
int munmap(void *addr, size_t len);
}
#endif

#include <stdexcept>
#include <utility>

namespace platswap {

	class mapped_file {
	public:
		mapped_file() noexcept
				: ptr_(nullptr), size_(0), fd_(-1) {}

		mapped_file(const char *path, size_t size)
				: ptr_(nullptr), size_(0), fd_(-1) {
			try {
				fd_ = open(path, O_RDWR | O_CREAT, 0666);
				if (fd_ < 0)
					throw std::runtime_error("open failed");

				if (ftruncate(fd_, (long) size) != 0)
					throw std::runtime_error("ftruncate failed");

				void *mem = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
				if (mem == MAP_FAILED)
					throw std::runtime_error("mmap failed");

				ptr_ = mem;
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
				: ptr_(other.ptr_), size_(other.size_), fd_(other.fd_) {
			other.ptr_ = nullptr;
			other.size_ = 0;
			other.fd_ = -1;
		}

		mapped_file &operator=(mapped_file &&other) noexcept {
			if (this != &other) {
				release();
				ptr_ = other.ptr_;
				size_ = other.size_;
				fd_ = other.fd_;
				other.ptr_ = nullptr;
				other.size_ = 0;
				other.fd_ = -1;
			}
			return *this;
		}

		void *data() const noexcept { return ptr_; }

		size_t size() const noexcept { return size_; }

		explicit operator bool() const noexcept { return ptr_ != nullptr; }

	private:
		void release() noexcept {
			if (ptr_) {
				munmap(ptr_, size_);
				ptr_ = nullptr;
			}
			if (fd_ >= 0) {
				close(fd_);
				fd_ = -1;
			}
			size_ = 0;
		}

		void *ptr_;
		size_t size_;
		int fd_;
	};

}
