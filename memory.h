#ifndef MEMORY_H
#define MEMORY_H

#include <cstddef>
#include <vector>

struct MemoryBlock {
    std::size_t start;
    std::size_t size;
    bool free;
    int pid;
};

class MemoryManager {
public:
    explicit MemoryManager(std::size_t totalMemory = 1024);

    bool allocate(int pid, std::size_t requestedSize, std::size_t& startAddress);
    void freeByPid(int pid);
    void showMemoryMap() const;
    std::size_t getTotalMemory() const;

private:
    void mergeAdjacentFreeBlocks();

    std::size_t totalMemory_;
    std::vector<MemoryBlock> blocks_;
};

#endif
