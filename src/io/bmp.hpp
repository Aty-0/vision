#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <fstream>
#include <vector>
#include <optional>

namespace vision::io {    
    template <typename T>
    concept trivially_type = std::is_trivially_copyable_v<T>; 

    class bmp {
        public:
            #pragma pack(push, 1)
            struct header {
                std::uint16_t type;
                std::uint32_t size;
                std::uint16_t reserved1;
                std::uint16_t reserved2;
                std::uint32_t offset;
            };

            struct dip_header {
                std::uint32_t headerSize;
                std::int32_t  width;
                std::int32_t  height;
                std::uint16_t planes;
                std::uint16_t bitCount;
                std::uint32_t compression;
                std::uint32_t sizeImage;        
                std::int32_t  xPelsPerMeter;    
                std::int32_t  yPelsPerMeter;    
                std::uint32_t clrUsed;          
                std::uint32_t clrImportant;
            };
            #pragma pack(pop)

            static_assert(sizeof(header) == 14);
            static_assert(sizeof(dip_header) == 40);

            enum class load_status {
                ok,
                failed_to_load_file,
                bad_header,
                bad_dip_header,
                bad_pixel_data,
            };

            [[nodiscard]] bmp::load_status load(std::string_view path);

            [[nodiscard]] const bmp::header& get_header() const;
            [[nodiscard]] const bmp::dip_header& get_dip_header() const;
            [[nodiscard]] std::uint8_t* get_data() const;
 
        private:
            header m_header;
            dip_header m_dipHeader;
            mutable std::vector<std::uint8_t> m_data;

            template <trivially_type T>
            std::optional<T> read_from_file(std::ifstream& file);
            
            template <trivially_type T>
            std::vector<T> read_from_file(std::ifstream& file, std::size_t count);

    };

    inline const bmp::header& bmp::get_header() const {
        return m_header;
    }

    inline const bmp::dip_header& bmp::get_dip_header() const {
        return m_dipHeader;
    }

    inline std::uint8_t* bmp::get_data() const {
        return m_data.data();
    }

    template <trivially_type T>
    inline std::optional<T> bmp::read_from_file(std::ifstream& file) {
        auto value = T { };
        if (file.read(reinterpret_cast<char*>(&value), sizeof(T)) &&
            file.gcount() == static_cast<std::streamsize>(sizeof(T))) {
            return value;
        }
        return std::nullopt;
    }

    template <trivially_type T>
    inline std::vector<T> bmp::read_from_file(std::ifstream& file, std::size_t count) {
        auto out = std::vector<T>(count);
        file.read(reinterpret_cast<char*>(out.data()),
                static_cast<std::streamsize>(count * sizeof(T)));
        out.resize(static_cast<std::size_t>(file.gcount()) / sizeof(T));
        return out;
    }


    inline bmp::load_status bmp::load(std::string_view path) {
        auto file = std::ifstream { std::string{ path }, std::ios::binary };
        if (!file) {
            return bmp::load_status::failed_to_load_file;
        }

        auto header = read_from_file<bmp::header>(file);
        if (!header) {
            return bmp::load_status::bad_header;
        }
        m_header = *header;

        auto dib = read_from_file<bmp::dip_header>(file);
        if (!dib || dib->width <= 0 || dib->height <= 0 || dib->compression != 0 ||
            (dib->bitCount != 24 && dib->bitCount != 32)) {
            return bmp::load_status::bad_dip_header;
        }
        m_dipHeader = *dib;

        file.seekg(m_header.offset, std::ios::beg);
        if (!file) {
            return bmp::load_status::bad_pixel_data;
        }

        const auto stride = ((static_cast<std::size_t>(m_dipHeader.width) * m_dipHeader.bitCount + 31) / 32) * 4;
        const auto rows = static_cast<std::size_t>(std::abs(m_dipHeader.height));
        const auto size = stride * rows;

        auto data = read_from_file<std::uint8_t>(file, size);
        if (data.size() != size) {
            return bmp::load_status::bad_pixel_data;
        }
        
        const auto bytesPerPixel = static_cast<std::size_t>(m_dipHeader.bitCount / 8); // 24-bit -> 3, 32-bit -> 4
        for (std::size_t i = 0; i + bytesPerPixel <= data.size(); i += bytesPerPixel)
            std::swap(data[i], data[i + 2]);

        m_data = std::move(data);

        
        return bmp::load_status::ok;
    }
}