#ifndef SIMD_ALIGNED_ALLOCATOR_HPP_
#define SIMD_ALIGNED_ALLOCATOR_HPP_

#include <cstddef>
#include <cstdint>
#include <new>

template<class T, std::size_t Align>
struct AlignedAllocator
{
    using value_type      = T;
    using is_always_equal = std::true_type;

    AlignedAllocator() = default;
    template<class U> AlignedAllocator(const AlignedAllocator<U, Align>&) noexcept {}

    T* allocate(std::size_t n)
    {
        return static_cast<T*>(::operator new(n * sizeof(T), std::align_val_t(Align)));
    }
    void deallocate(T* p, std::size_t) noexcept
    {
        ::operator delete(p, std::align_val_t(Align));
    }

    template<class U> struct rebind { using other = AlignedAllocator<U, Align>; };

    bool operator==(const AlignedAllocator&) const noexcept { return true; }
    bool operator!=(const AlignedAllocator&) const noexcept { return false; }
};

template<class T, std::size_t Align>
using AlignedVec = std::vector<T, AlignedAllocator<T, Align>>;

#endif // SIMD_ALIGNED_ALLOCATOR_HPP_
