// Paula's Revenge - (PW-WP3, R03) ZIP files written and read as streams: a file of any size goes through a small buffer, STOP works inside
// a file, sizes over 4 GB use ZIP64 (miniz, third_party). What is read is checked: names, links, duplicates, sizes, each file's CRC.
#pragma once

#include "FileSafe.h"
#include <vector>

namespace prv
{
class ZipWriter
{
public:
    ZipWriter();
    ~ZipWriter();                       // (not finished: the file is closed and removed)
    bool open (const juce::File&, juce::String& why);
    // one file: exactly `size` bytes from `in`, hashed as they go. `done` counts bytes read, for progress
    bool add (const juce::String& path, juce::InputStream& in, juce::int64 size, bool compress, juce::String& sha, juce::String& why,
              const StopFn& stop = {}, const std::function<void (juce::int64)>& done = {});
    bool add (const juce::String& path, const void* data, size_t n, bool compress, juce::String& sha, juce::String& why);
    bool finish (juce::String& why);    // the directory written, everything flushed
    void abandon();
private:
    struct Impl; std::unique_ptr<Impl> d;
};

class ZipReader
{
public:
    static constexpr int kMaxEntries = 20000;
    struct Entry { juce::String path; juce::int64 size = 0, packed = 0; bool folder = false; int index = 0; };
    ZipReader();
    ~ZipReader();
    // refuses, by name, an archive that isn't whole or holds an unsafe, duplicate or linked name, more entries than the limit, or a file
    // that claims to unpack to more than its packed size can hold
    bool open (const juce::File&, juce::String& why);
    const std::vector<Entry>& entries() const;
    const Entry* find (const juce::String& path) const;
    // one file through `sink` (false: stop). Never more than its stated size; its CRC is checked at the end
    bool read (const Entry&, const std::function<bool (const void*, size_t)>& sink, juce::String& why, const StopFn& stop = {}) const;
    bool readAll (const Entry&, juce::MemoryBlock&, size_t most, juce::String& why) const;
private:
    struct Impl; std::unique_ptr<Impl> d;
};
} // namespace prv
