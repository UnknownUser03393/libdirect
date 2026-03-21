#pragma once

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include "platswap/platswap.h" // 仅依赖抽象层

#define overflow(why) do { throw std::out_of_range(why); } while (0)

struct memsize {
	size_t bytes;

	constexpr explicit memsize(size_t b) : bytes(b) {}
};

constexpr memsize B(size_t x) { return memsize(x); }

constexpr memsize KB(size_t x) { return memsize(x * 1024ULL); }

constexpr memsize MB(size_t x) { return memsize(x * 1024ULL * 1024ULL); }

constexpr memsize GB(size_t x) { return memsize(x * 1024ULL * 1024ULL * 1024ULL); }

template<typename T>
class direct {
	static_assert(std::is_trivially_copyable<T>::value, "T must be trivially copyable for mmap");

private:
	T *ptr = nullptr;
	size_t cnt = 0;
	bool owner = true;
	bool is_mmap = false;
	platswap::mapped_file m_info{}; // 存储映射信息

	direct(T *p, size_t c, bool own, bool mmaped)
			: ptr(p), cnt(c), owner(own), is_mmap(mmaped) {}

public:
	// --- Rule of 5 -----------------------------------------------------------
	// Non-copyable: a direct buffer has unique ownership of its memory.
	direct(const direct &) = delete;

	direct &operator=(const direct &) = delete;

	direct(direct &&o) noexcept
			: ptr(o.ptr), cnt(o.cnt), owner(o.owner), is_mmap(o.is_mmap),
			  m_info(std::move(o.m_info)) {
		o.ptr = nullptr;
		o.cnt = 0;
		o.owner = false;
	}

	direct &operator=(direct &&o) noexcept {
		if (this != &o) {
			release();
			ptr = o.ptr;
			cnt = o.cnt;
			owner = o.owner;
			is_mmap = o.is_mmap;
			m_info = std::move(o.m_info);
			o.ptr = nullptr;
			o.cnt = 0;
			o.owner = false;
		}
		return *this;
	}

	~direct() { release(); }

	// --- Construction --------------------------------------------------------
	direct() = delete;

	static direct alloc(memsize s) {
		size_t count = s.bytes / sizeof(T);
		if (count == 0) throw std::invalid_argument("alloc: zero size");
		void *mem = std::malloc(count * sizeof(T));
		if (!mem) throw std::bad_alloc();
		return direct(static_cast<T *>(mem), count, true, false);
	}

	static direct map_file(const char *path, memsize s) {
		platswap::mapped_file m(path, s.bytes);
		direct d(static_cast<T *>(m.data()), s.bytes / sizeof(T), true, true);
		d.m_info = std::move(m);
		return d;
	}

	// --- Lifetime ------------------------------------------------------------
	void release() {
		if (!ptr) return;
		if (is_mmap) {
			m_info = platswap::mapped_file{};
		} else if (owner) {
			std::free(ptr);
		}
		ptr = nullptr;
		cnt = 0;
	}

	// --- Element access ------------------------------------------------------
	T &operator[](size_t i) { return ptr[i]; }

	const T &operator[](size_t i) const { return ptr[i]; }

	T &at(size_t i) {
		if (i >= cnt) overflow("direct::at");
		return ptr[i];
	}

	const T &at(size_t i) const {
		if (i >= cnt) overflow("direct::at");
		return ptr[i];
	}

	// --- Observers -----------------------------------------------------------
	size_t size() const { return cnt; }

	bool empty() const { return cnt == 0; }

	T *data() { return ptr; }

	const T *data() const { return ptr; }

	explicit operator bool() const { return ptr != nullptr; }
};