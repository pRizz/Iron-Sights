/* PNG decoding for the font images (FORK-051, FORK-052). See png_decode.h. */
#include "png_decode.h"

#include <cstdlib>
#include <cstring>

extern "C" {
#include "third_party/puff/puff.h"
}

namespace png_decode {
namespace {

uint32_t read_be32(const uint8_t *p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

int paeth(int a, int b, int c) {
    const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    return pb <= pc ? b : c;
}

/* Undo the PNG row filters of raw ((stride + 1) bytes per row) into pixels. */
bool unfilter(const std::vector<uint8_t> &raw, size_t stride, int height, int bpp, std::vector<uint8_t> &pixels) {
    pixels.assign(stride * size_t(height), 0);
    for (int y = 0; y < height; y++) {
        const uint8_t filter = raw[y * (stride + 1)];
        const uint8_t *src = &raw[y * (stride + 1) + 1];
        uint8_t *dst = &pixels[y * stride];
        const uint8_t *up = y ? &pixels[(y - 1) * stride] : nullptr;
        for (size_t x = 0; x < stride; x++) {
            const size_t back = size_t(bpp);
            const int a = x >= back ? dst[x - back] : 0, b = up ? up[x] : 0, c = (up && x >= back) ? up[x - back] : 0;
            int v = src[x];
            switch (filter) {
                case 0: break;
                case 1: v += a; break;
                case 2: v += b; break;
                case 3: v += (a + b) / 2; break;
                case 4: v += paeth(a, b, c); break;
                default: return false;
            }
            dst[x] = uint8_t(v);
        }
    }
    return true;
}

/* One pixel of a grey or palette row as RGBA. */
void expand_pixel(const uint8_t *row, size_t x, int type, int depth, const std::vector<uint8_t> &palette,
                  const std::vector<uint8_t> &alpha, uint8_t *out) {
    if (type == 3) {
        const size_t bit = x * size_t(depth);
        const unsigned index = depth == 8 ? row[x] : (row[bit / 8] >> (8 - depth - bit % 8)) & ((1u << depth) - 1u);
        const bool known = size_t(index) * 3 + 2 < palette.size();
        out[0] = known ? palette[index * 3] : 0;
        out[1] = known ? palette[index * 3 + 1] : 0;
        out[2] = known ? palette[index * 3 + 2] : 0;
        out[3] = index < alpha.size() ? alpha[index] : 255;
        return;
    }
    const uint8_t *p = row + x * (type == 4 ? 2 : 1);
    out[0] = out[1] = out[2] = p[0];
    out[3] = type == 4 ? p[1] : 255;
}

bool decode(const uint8_t *data, size_t size, std::vector<uint8_t> &out, int &width, int &height, bool any);

}  // namespace

bool rgba(const uint8_t *data, size_t size, std::vector<uint8_t> &out, int &width, int &height) {
    return decode(data, size, out, width, height, false);
}

bool rgba_any(const uint8_t *data, size_t size, std::vector<uint8_t> &out, int &width, int &height) {
    return decode(data, size, out, width, height, true);
}

namespace {

bool decode(const uint8_t *data, size_t size, std::vector<uint8_t> &out, int &width, int &height, bool any) {
    static const uint8_t signature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    if (data == nullptr || size < 8 || std::memcmp(data, signature, 8) != 0) return false;
    std::vector<uint8_t> idat, palette, alpha;
    size_t pos = 8;
    int bpp = 0, type = 2, depth = 8;
    width = height = 0;
    while (pos + 12 <= size) {
        const uint32_t length = read_be32(data + pos);
        const uint8_t *type_name = data + pos + 4, *body = data + pos + 8;
        if (length > size - pos - 12) return false;
        if (std::memcmp(type_name, "IHDR", 4) == 0) {
            if (length < 13) return false;
            width = int(read_be32(body));
            height = int(read_be32(body + 4));
            depth = body[8];
            type = body[9];
            if (body[12] != 0) return false;  /* no interlace */
            if (depth == 8 && (type == 2 || type == 6)) {
                bpp = type == 6 ? 4 : 3;  /* 8-bit RGB(A) */
            } else if (any && ((depth == 8 && (type == 0 || type == 3 || type == 4)) ||
                               (type == 3 && (depth == 1 || depth == 2 || depth == 4)))) {
                bpp = type == 4 ? 2 : 1;
            } else {
                return false;
            }
        } else if (std::memcmp(type_name, "PLTE", 4) == 0) {
            palette.assign(body, body + length);
        } else if (std::memcmp(type_name, "tRNS", 4) == 0) {
            alpha.assign(body, body + length);
        } else if (std::memcmp(type_name, "IDAT", 4) == 0) {
            idat.insert(idat.end(), body, body + length);
        } else if (std::memcmp(type_name, "IEND", 4) == 0) {
            break;
        }
        pos += 12 + length;
    }
    if (bpp == 0 || width <= 0 || height <= 0 || width > 16384 || height > 16384 || idat.size() < 6) return false;
    const size_t stride = (type == 3 && depth < 8) ? (size_t(width) * depth + 7) / 8 : size_t(width) * bpp;
    std::vector<uint8_t> raw((stride + 1) * size_t(height));
    unsigned long out_len = raw.size(), in_len = idat.size() - 6;  /* skip the zlib header and Adler-32 */
    if (puff(raw.data(), &out_len, idat.data() + 2, &in_len) != 0 || out_len != raw.size()) return false;
    std::vector<uint8_t> pixels;
    if (!unfilter(raw, stride, height, bpp, pixels)) return false;
    if (bpp == 4) {
        out.swap(pixels);
        return true;
    }
    out.resize(size_t(width) * height * 4);
    if (type != 2) {  /* grey or a palette */
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                expand_pixel(pixels.data() + size_t(y) * stride, size_t(x), type, depth, palette, alpha,
                             out.data() + (size_t(y) * width + x) * 4);
            }
        }
        return true;
    }
    for (size_t i = 0, n = size_t(width) * height; i < n; i++) {
        out[i * 4] = pixels[i * 3];
        out[i * 4 + 1] = pixels[i * 3 + 1];
        out[i * 4 + 2] = pixels[i * 3 + 2];
        out[i * 4 + 3] = 255;
    }
    return true;
}

}  // namespace

}  // namespace png_decode
