// Paula's Revenge - the built-in instruments' event queue (PR-AUD-004/006/010): fixed capacity, never allocates.
//
// Events (note on/off, all notes off, bend, controllers) are queued by sample offset into the next render(). The old
// queues were std::vectors with reserve(256), a 1024 cap and std::stable_sort - which allocates a temporary buffer
// every block, and a full queue silently dropped note-offs (stuck notes). This one:
//   - is a fixed array inside the synth (no heap at all);
//   - keeps the order events were queued in for equal offsets (a stable insertion sort: queues arrive almost sorted);
//   - when full, still takes a release (note off / all notes off) by dropping the newest non-release event, so a full
//     queue can lose a note but never leave one hanging; anything dropped is counted.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace prv
{
// a release: something that must not be lost (note off, all notes off). The synths' event records say which in their
// own field: `type` (0 on, 1 off, 2 all off, ...), `kind` (the same numbering), or raw MIDI bytes (`data`).
template <class T> constexpr bool isReleaseEvent (const T& e)
{
    if constexpr (requires { e.type; }) return e.type == 1 || e.type == 2;
    else if constexpr (requires { e.kind; }) return e.kind == 1 || e.kind == 2;
    else if constexpr (requires { e.panic; }) return (bool) e.panic;
    else if constexpr (requires { e.data[0]; })
    {
        const int st = e.data[0] & 0xF0;
        return st == 0x80 || (st == 0x90 && e.data[2] == 0) || (st == 0xB0 && (e.data[1] == 120 || e.data[1] == 123));
    }
    else return false;
}

template <class T, int Capacity = 1024>
class EventQueue
{
public:
    static constexpr int kCapacity = Capacity;

    // queue an event (returns false if it had to be dropped)
    bool push_back (const T& e) noexcept
    {
        if (n < Capacity) { items[(size_t) n++] = e; return true; }
        if (isReleaseEvent (e))
            for (int i = n - 1; i >= 0; --i)
                if (! isReleaseEvent (items[(size_t) i]))
                {
                    for (int k = i; k + 1 < n; ++k) items[(size_t) k] = items[(size_t) (k + 1)];
                    items[(size_t) (n - 1)] = e;
                    ++lost;
                    return true;
                }
        ++lost;
        return false;
    }

    // in offset order, equal offsets kept in the order they were queued
    void sortByOffset() noexcept
    {
        for (int i = 1; i < n; ++i)
        {
            if (! (items[(size_t) (i - 1)].offset > items[(size_t) i].offset)) continue;
            const T x = items[(size_t) i];
            int j = i;
            while (j > 0 && items[(size_t) (j - 1)].offset > x.offset) { items[(size_t) j] = items[(size_t) (j - 1)]; --j; }
            items[(size_t) j] = x;
        }
    }

    // remove [first, last) (the events handled this block), keeping the rest in order
    void erase (T* first, T* last) noexcept
    {
        const int a = (int) (first - items.data()), b = (int) (last - items.data());
        if (a < 0 || b <= a || b > n) return;
        for (int k = b; k < n; ++k) items[(size_t) (k - (b - a))] = items[(size_t) k];
        n -= b - a;
    }

    void clear() noexcept { n = 0; }
    size_t size() const noexcept { return (size_t) n; }
    bool empty() const noexcept { return n == 0; }
    T& operator[] (size_t i) noexcept { return items[i]; }
    const T& operator[] (size_t i) const noexcept { return items[i]; }
    T* data() noexcept { return items.data(); }
    T* begin() noexcept { return items.data(); }
    T* end() noexcept { return items.data() + n; }
    const T* begin() const noexcept { return items.data(); }
    const T* end() const noexcept { return items.data() + n; }
    uint32_t dropped() const noexcept { return lost; }   // events lost to a full queue, ever (diagnostics, tests)

private:
    std::array<T, (size_t) Capacity> items {};
    int n = 0;
    uint32_t lost = 0;
};
// (PR-AUD-005) the keys held down, oldest first, at most one entry per MIDI note: a fixed array (never allocates)
class NoteStack
{
public:
    void push_back (int note) noexcept { if (n < 128) notes[(size_t) n++] = note; }
    void remove (int note) noexcept
    {
        int w = 0;
        for (int r = 0; r < n; ++r) if (notes[(size_t) r] != note) notes[(size_t) w++] = notes[(size_t) r];
        n = w;
    }
    int back() const noexcept { return notes[(size_t) (n - 1)]; }
    bool contains (int note) const noexcept { for (int i = 0; i < n; ++i) if (notes[(size_t) i] == note) return true; return false; }
    bool empty() const noexcept { return n == 0; }
    void clear() noexcept { n = 0; }
    size_t size() const noexcept { return (size_t) n; }
    int operator[] (size_t i) const noexcept { return notes[i]; }
    const int* begin() const noexcept { return notes.data(); }
    const int* end() const noexcept { return notes.data() + n; }

private:
    std::array<int, 128> notes {};
    int n = 0;
};
} // namespace prv
