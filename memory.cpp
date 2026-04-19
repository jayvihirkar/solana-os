#include "memory.h"

#include "utils.h"

#include <iostream>

MemoryManager::MemoryManager(std::size_t totalMemory) : totalMemory_(totalMemory) {
    blocks_.push_back({0, totalMemory_, true, -1});
}

bool MemoryManager::allocate(int pid, std::size_t requestedSize, std::size_t& startAddress) {
    // First Fit allocation: use the first free block large enough for the process.
    for (std::size_t index = 0; index < blocks_.size(); ++index) {
        MemoryBlock& block = blocks_[index];
        if (!block.free || block.size < requestedSize) {
            continue;
        }

        startAddress = block.start;

        if (block.size == requestedSize) {
            block.free = false;
            block.pid = pid;
            return true;
        }

        MemoryBlock remainingBlock{block.start + requestedSize, block.size - requestedSize, true, -1};
        block.size = requestedSize;
        block.free = false;
        block.pid = pid;
        blocks_.insert(blocks_.begin() + static_cast<long long>(index + 1), remainingBlock);
        return true;
    }

    return false;
}

void MemoryManager::freeByPid(int pid) {
    for (auto& block : blocks_) {
        if (block.pid == pid) {
            block.free = true;
            block.pid = -1;
        }
    }

    mergeAdjacentFreeBlocks();
}

void MemoryManager::showMemoryMap() const {
    std::cout << "\nMemory Map:\n";
    for (const auto& block : blocks_) {
        std::cout << "[start=" << block.start
                  << ", size=" << block.size
                  << ", status=" << (block.free ? "FREE" : "USED")
                  << ", pid=" << block.pid
                  << "]\n";
    }
}

std::size_t MemoryManager::getTotalMemory() const {
    return totalMemory_;
}

void MemoryManager::mergeAdjacentFreeBlocks() {
    if (blocks_.empty()) {
        return;
    }

    // Merge neighboring free blocks to simulate compaction of free space.
    std::vector<MemoryBlock> merged;
    merged.push_back(blocks_.front());

    for (std::size_t index = 1; index < blocks_.size(); ++index) {
        MemoryBlock& current = blocks_[index];
        MemoryBlock& last = merged.back();

        if (last.free && current.free) {
            last.size += current.size;
            continue;
        }

        merged.push_back(current);
    }

    blocks_ = merged;
}
