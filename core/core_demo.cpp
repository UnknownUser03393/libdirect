#include <iostream>
#include "direct.hpp"

int main() {
	// 1. heap
	auto mem = direct<int>::alloc(MB(4));
	mem[0] = 114;
	mem[1] = 514;
	std::cout << "heap: " << mem[0] << ", " << mem[1] << "\n";

	// 2. file
	auto mapped = direct<int>::map_file("demo.bin", MB(4));
	mapped[0] = 42;
	mapped[1] = 99;
	std::cout << "mmap: " << mapped[0] << ", " << mapped[1] << "\n";

	// 3. ownership transfer
	auto moved = std::move(mapped);
	std::cout << "moved: " << moved[0] << ", " << moved[1] << "\n";
	std::cout << "old valid? " << (mapped ? "yes" : "no") << "\n";

	// 4. (optional) implicit release
	moved.release();
	std::cout << "released? " << (moved ? "no" : "yes") << "\n";
	return 0;
}
