module;

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

export module Texture;

import std;

import Error;
import NumericCasts;

export namespace ikk
{
    class [[nodiscard]] Texture final
    {
    public:
        [[nodiscard]] static std::expected<Texture, Error> createFromFile(const std::filesystem::path& path) noexcept;
        [[nodiscard]] static std::expected<Texture, Error> createFromMemory(std::span<const std::uint8_t> encodedPixels) noexcept;
        [[nodiscard]] static std::expected<Texture, Error> createFromPixels(
            std::span<const std::uint8_t> pixels, std::uint32_t width, std::uint32_t height, std::uint8_t channels) noexcept;

        [[nodiscard]] Texture() noexcept = default;

        Texture(const Texture&) noexcept = default;
        Texture(Texture&&) noexcept = default;

        Texture& operator=(const Texture&) noexcept = default;
        Texture& operator=(Texture&&) noexcept = default;

        ~Texture() noexcept = default;

        [[nodiscard]] std::span<const std::uint8_t> pixels() const noexcept;
        [[nodiscard]] bool empty() const noexcept;

        [[nodiscard]] std::uint32_t width() const noexcept;
        [[nodiscard]] std::uint32_t height() const noexcept;
        [[nodiscard]] std::uint8_t channels() const noexcept;
    private:
        std::uint32_t m_width{};
        std::uint32_t m_height{};
        std::uint8_t m_channels{};
        std::vector<std::uint8_t> m_pixels{};
    };
}

namespace ikk
{
    std::expected<Texture, Error> Texture::createFromFile(const std::filesystem::path& path) noexcept
    {
        try
        {
            const std::string filePath = path.string();

            std::int32_t width{};
            std::int32_t height{};
            std::int32_t channels{};

            stbi_set_flip_vertically_on_load(1);

            const std::unique_ptr<std::uint8_t, decltype(&stbi_image_free)> image
                {
                    stbi_load(filePath.c_str(), &width, &height, &channels, 0),
                    &stbi_image_free
                };

            if (image == nullptr)
                return std::unexpected{Error{"Error while loading texture."}};

            if (width <= 0 || height <= 0 || channels <= 0 || channels > 4 ||
                std::in_range<std::uint32_t>(width) == false || std::in_range<std::uint32_t>(height) == false)
                return std::unexpected{Error{"Loaded texture has invalid dimensions or channel count."}};

            const std::size_t widthSize = SIZE(width);
            const std::size_t heightSize = SIZE(height);
            const std::size_t channelCount = SIZE(channels);

            if (widthSize > std::numeric_limits<std::size_t>::max() / heightSize ||
                widthSize * heightSize > std::numeric_limits<std::size_t>::max() / channelCount)
                return std::unexpected{Error{"Texture dimensions are too big."}};

            const std::size_t byteCount = widthSize * heightSize * channelCount;
            return createFromPixels(std::span<const std::uint8_t>{image.get(), byteCount}, U32(width), U32(height), U8(channels));
        }
        catch (...)
        {
            return std::unexpected{Error{"Error while loading texture."}};
        }
    }

    std::expected<Texture, Error> Texture::createFromMemory(std::span<const std::uint8_t> encodedPixels) noexcept
    {
        try
        {
            if (encodedPixels.empty() || std::in_range<std::int32_t>(encodedPixels.size()) == false)
                return std::unexpected{Error{"Encoded texture data is empty or too large."}};

            std::int32_t width{};
            std::int32_t height{};
            std::int32_t channels{};
            const std::uint8_t* encodedData = encodedPixels.data();

            const std::unique_ptr<std::uint8_t, decltype(&stbi_image_free)> image
                {
                    stbi_load_from_memory(encodedData, static_cast<std::int32_t>(encodedPixels.size()), &width, &height, &channels, 0),
                    &stbi_image_free
                };

            if (image == nullptr || width <= 0 || height <= 0 || channels <= 0 || channels > 4 ||
                std::in_range<std::uint32_t>(width) == false || std::in_range<std::uint32_t>(height) == false)
                return std::unexpected{Error{"Error while decoding embedded texture."}};

            const std::size_t widthSize = SIZE(width);
            const std::size_t heightSize = SIZE(height);
            const std::size_t channelCount = SIZE(channels);

            if (widthSize > std::numeric_limits<std::size_t>::max() / heightSize ||
                widthSize * heightSize > std::numeric_limits<std::size_t>::max() / channelCount)
                return std::unexpected{Error{"Texture dimensions are too big."}};

            const std::size_t byteCount = widthSize * heightSize * channelCount;
            return createFromPixels(std::span<const std::uint8_t>{image.get(), byteCount}, U32(width), U32(height), U8(channels));
        }
        catch (...)
        {
            return std::unexpected{Error{"Error while decoding embedded texture."}};
        }
    }

    std::expected<Texture, Error> Texture::createFromPixels(std::span<const std::uint8_t> pixels, std::uint32_t width, std::uint32_t height, std::uint8_t channels) noexcept
    {
        try
        {
            if (width == 0 || height == 0 || channels == 0 || channels > 4)
                return std::unexpected{Error{"Texture has invalid dimensions or channel count."}};

            const std::size_t widthSize = SIZE(width);
            const std::size_t heightSize = SIZE(height);
            const std::size_t channelCount = SIZE(channels);

            if (widthSize > std::numeric_limits<std::size_t>::max() / heightSize)
                return std::unexpected{Error{"Texture dimensions are too big."}};

            const std::size_t pixelCount = widthSize * heightSize;

            if (pixelCount > std::numeric_limits<std::size_t>::max() / channelCount)
                return std::unexpected{Error{"Texture pixel count is too big."}};

            const std::size_t byteCount = pixelCount * channelCount;

            if (pixels.size() < byteCount)
                return std::unexpected{Error{"Texture pixel data is too small."}};

            Texture texture{};

            if (byteCount > texture.m_pixels.max_size())
                return std::unexpected{Error{"Texture pixel count exceeds the supported size."}};

            texture.m_width = width;
            texture.m_height = height;
            texture.m_channels = channels;
            texture.m_pixels.assign_range(pixels.first(byteCount));
            return texture;
        }
        catch (...)
        {
            return std::unexpected{Error{"Error while creating texture."}};
        }
    }

    std::span<const std::uint8_t> Texture::pixels() const noexcept
    {
        return this->m_pixels;
    }

    bool Texture::empty() const noexcept
    {
        return this->m_pixels.empty();
    }

    std::uint32_t Texture::width() const noexcept
    {
        return this->m_width;
    }

    std::uint32_t Texture::height() const noexcept
    {
        return this->m_height;
    }

    std::uint8_t Texture::channels() const noexcept
    {
        return this->m_channels;
    }
}