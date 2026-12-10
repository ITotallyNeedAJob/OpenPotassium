#pragma once
// Payload descriptors, as they reach the loader.
//
// The blobs live in the stub's own image, so the loader is handed RVAs. main()
// derives those from the blob addresses at run time rather than from a constant
// baked into the build -- a constant went stale the moment the linker moved the
// section, which is exactly what the empty kDescriptorCountRva was.
#include <cstddef>
#include <cstdint>

namespace potassium::payloads {

struct Blob {
    const unsigned char* name;      // ciphertext file name, NUL encrypted too
    std::size_t          nameLength;
    const unsigned char* image;     // ciphertext PE image
    std::size_t          imageSize;
    std::uint32_t        key;       // per-payload stream seed
};

extern const Blob kBlobs[];
extern const std::size_t kBlobCount;

}  // namespace potassium::payloads
