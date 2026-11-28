#include "object.hpp"
#include <zlib.h>
#include <stdexcept>
#include <string>
#include <openssl/evp.h>

std::string GitBlob::serialize() const
{
    return blob_data;
}

void GitBlob::deserialize(std::string_view data)
{
    blob_data = std::string(data);
}

namespace
{
    std::string to_hex(const unsigned char* bytes, unsigned int len)
    {
        static const char digits[] = "0123456789abcdef";
        std::string hex;
        hex.reserve(len * 2);
        for (unsigned int i = 0; i < len; ++i)
        {
            hex.push_back(digits[bytes[i] >> 4]);
            hex.push_back(digits[bytes[i] & 0x0F]);
        }
        return hex;
    }

    std::string zlib_compress(const std::string& raw)
    {
        uLongf n = compressBound(raw.size());
        std::string out(n, '\0');
        int rc = compress2(reinterpret_cast<Bytef*>(out.data()), &n,
                           reinterpret_cast<const Bytef*>(raw.data()), raw.size(),
                           Z_DEFAULT_COMPRESSION);
        if (rc != Z_OK)
            throw std::runtime_error("zlib compression failed");
        out.resize(n);
        return out;
    }
    std::string zlib_decompress(const std::string& compressed)
    {
        z_stream zs{};
        if (inflateInit(&zs) != Z_OK)
        {
            throw std::runtime_error("zlib could not start decompression");
        }
        char* input_start { const_cast<char*>(compressed.data()) };
        zs.next_in = reinterpret_cast<Bytef*>(input_start);
        zs.avail_in = static_cast<uInt>(compressed.size());

        std::string result;
        std::size_t bucket_size { 16384 };
        char bucket[bucket_size];
        bool finished = false;
        while (!finished)
        {
            zs.next_out = reinterpret_cast<Bytef*>(bucket);
            zs.avail_out = bucket_size;

            int status = inflate(&zs, Z_NO_FLUSH);
            if (status == Z_STREAM_END)
            {
                finished = true;
            }else if (status != Z_OK)
            {
                inflateEnd(&zs);
                throw std::runtime_error("zlib data is truncated or corrupt");
            }
            std::size_t room_left = zs.avail_out;
            std::size_t used = bucket_size - room_left;
            result.append(bucket, used);
        }
        inflateEnd(&zs);
        return result;
    }
}
std::pair<std::string, std::string> object_hash(const GitObject& obj)
{
    std::string data = obj.serialize();
    std::string raw {};
    raw += obj.fmt();
    raw += ' ';
    raw += std::to_string(data.size());
    raw.push_back('\0');
    raw += data;
    unsigned char out_buff[EVP_MAX_MD_SIZE];
    unsigned int len {};
    if (EVP_Digest(
        raw.data(),
        raw.size(),
        out_buff,
        &len,
        EVP_sha1(),
        nullptr
    ) != 1)
    {
        throw std::runtime_error("failed to hash!");
    }
    return std::pair<std::string, std::string> { raw, to_hex(out_buff, len)};
}