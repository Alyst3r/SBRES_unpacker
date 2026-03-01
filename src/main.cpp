#include <../bzlib.h>
#include <zlib.h>

#include <algorithm>
#include <cctype>
#include <codecvt>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

typedef unsigned long ulong_t;

struct Color24bit
{
    uint8_t m_blue = 0;
    uint8_t m_green = 0;
    uint8_t m_red = 0;
};

#pragma pack(push, 2)
struct BMPHeader
{
    char m_signature[2] = { 'B', 'M' };
    ulong_t m_size = 0;
    uint32_t m_reserved = 0;
    uint32_t m_dataOffset = 0x36;

    ulong_t m_infoHeaderSize = 0x28;
    uint32_t m_width = 0;
    uint32_t m_height = 0;
    uint16_t m_planes = 1;
    uint16_t m_bitCount = 24;
    uint32_t m_compression = 0;
    uint32_t m_imageSize = 0;
    uint32_t m_xPixelsPerM = 0;
    uint32_t m_yPixelsPerM = 0;
    uint32_t m_usedColors = 0;
    uint32_t m_importantColors = 0;
};
#pragma pack(pop)

struct ImageData
{
    uint16_t m_width = 0;
    uint16_t m_height = 0;
    uint32_t m_packing = 0;
    uint32_t m_packedSize = 0;
    std::vector<uint16_t> m_data;
};

struct CursorFile
{
    char m_signature[4] = {'C', 'U', 'R', 0};
    uint32_t m_ID = 0;
    uint32_t m_flags = 0;
    uint16_t m_cursorFlags = 0;
    uint16_t m_hotSpotX = 0;
    uint16_t m_hotSpotY = 0;
    uint16_t m_frameLength = 0;
    uint32_t m_pictureCount = 0;
    std::vector<ImageData> m_cursorImages;
};

struct ImageFile
{
    //char m_signature[4] = { 'B', 'T', 'T', 'N' };
    //char m_signature[4] = { 'P', 'I', 'C', 'C' };
    //char m_signature[4] = { 'R', 'D', 'O', 0 };
    uint32_t m_ID = 0;
    uint32_t m_flags = 0;
    uint32_t m_imageCount = 0;
    std::vector<ImageData> m_images;
};

struct TextFile
{
    //char m_signature[4] = { 'T', 'E', 'X', 'T' };
    //char m_signature[4] = { 'W', 'A', 'V', 'E'};
    uint32_t m_ID = 0;
    uint32_t m_flags = 0;
    uint16_t m_count = 0;
};

Color24bit ConvertColor(uint16_t rgb565);
void ProcessButtonResource(std::istream& file, std::string& resPath);
void ProcessCursorResource(std::istream& file, std::string& resPath);
void ProcessInputFieldResource(std::istream& file, std::string& resPath);
void ProcessPictureResource(std::istream& file, std::string& resPath, bool isPacked = true);
void ProcessPictureCollectionResource(std::istream& file, std::string& resPath);
void ProcessRadioButtonResource(std::istream& file, std::string& resPath);
void ProcessSliderResource(std::istream& file, std::string& resPath);
void ProcessTextResource(std::ifstream& file, std::string& resPath);
void ProcessToggleButtonResource(std::ifstream& file, std::string& resPath);
void ProcessWaveTableResource(std::ifstream& file, std::string& resPath);
void WriteBMPFile(std::istream& file, ImageData& data, std::string& path);

int32_t main(int32_t argc, char** argv)
{
    std::string path(argv[1]);

    std::filesystem::path filepath(path);

    if (!std::filesystem::exists("temp"))
        std::filesystem::create_directory("temp");

    if (!std::filesystem::exists(filepath))
    {
        std::cout << "Filepath: \"" << filepath << "\" does not exist." << "\n";

        return -1;
    }

    std::ifstream file(filepath, std::ios::in | std::ios::binary);

    if (!file)
    {
        std::cout << "Could not open \"" << filepath << "\"" << "\n";

        return -1;
    }

    std::string extension = filepath.extension().string();

    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return std::tolower(c); });

    if (extension == ".res")
    {
        char buffer[5] = { 0 };
        std::string strBuffer;
        uint32_t uintBuffer = 0;
        size_t resCount = 0;

        file.read(buffer, 4);
        strBuffer = buffer;

        if (strBuffer != "SRES")
        {
            std::cout << "\"" << filepath << "\" is not a valid file." << "\n";

            return -1;
        }

        file.read(reinterpret_cast<char*>(&uintBuffer), 4);

        if (uintBuffer != 0x0100)
        {
            std::cout << "Unknown version of resource file.";

            return -1;
        }

        file.read(reinterpret_cast<char*>(&resCount), 4);

        std::cout << "Unpacking " << filepath << "\n";

        std::string name = filepath.string().substr(0, filepath.string().find_last_of("."));

        for (size_t i = 0; i < resCount; i++)
        {
            file.read(buffer, 4);
            strBuffer = buffer;
            strBuffer = strBuffer.substr(0, strBuffer.find_last_of(" "));
            std::string resPath = "temp/" + name + "/" + std::to_string(i) + "_" + strBuffer + "/";

            if (!std::filesystem::exists(resPath))
                std::filesystem::create_directories(resPath);

            std::cout << "Type: " << strBuffer << ", index: " << i << "\n";

            if (strBuffer == "BTTN")
                ProcessButtonResource(file, resPath);
            else if (strBuffer == "CUR")
                ProcessCursorResource(file, resPath);
            else if (strBuffer == "NPTF")
                ProcessInputFieldResource(file, resPath);
            else if (strBuffer == "PIC")
                ProcessPictureResource(file, resPath);
            else if (strBuffer == "PICC")
                ProcessPictureCollectionResource(file, resPath);
            else if (strBuffer == "RDO")
                ProcessRadioButtonResource(file, resPath);
            else if (strBuffer == "SLID")
                ProcessSliderResource(file, resPath);
            else if (strBuffer == "TEXT")
                ProcessTextResource(file, resPath);
            else if (strBuffer == "TOGL")
                ProcessToggleButtonResource(file, resPath);
            else if (strBuffer == "WAVE")
                ProcessWaveTableResource(file, resPath);
            else
            {
                std::cout << "Unknown resource type.\n";

                return -1;
            }
        }
    }
    else if (extension == ".map" || extension == ".min")
    {
        std::string name = filepath.string().substr(0, filepath.string().find_last_of("."));
        std::string resPath = "temp/" + name + filepath.string().substr(filepath.string().find_last_of(".") + 1, 3);

        ProcessPictureResource(file, resPath, false);
    }

    return 0;
}

Color24bit ConvertColor(uint16_t rgb565)
{
    uint32_t red = ((rgb565 & 0xF800) >> 11) * 8;
    uint32_t green = ((rgb565 & 0x7E0) >> 5) * 4;
    uint32_t blue = (rgb565 & 0x1F) * 8;

    Color24bit temp{static_cast<uint8_t>(blue), static_cast<uint8_t>(green), static_cast<uint8_t>(red)};

    return temp;
}

void ProcessButtonResource(std::istream& file, std::string& resPath)
{
    size_t count = 0;
    ImageFile button;

    file.read(reinterpret_cast<char*>(&button.m_ID), 4);
    file.read(reinterpret_cast<char*>(&button.m_flags), 4);
    file.read(reinterpret_cast<char*>(&button.m_imageCount), 4);

    for (int32_t i = 0; i < 4; i++)
        if (button.m_imageCount & (1 << i))
            count++;

    button.m_images.resize(count);

    for (size_t j = 0; j < count; j++)
    {
        file.read(reinterpret_cast<char*>(&button.m_images[j].m_width), 2);
        file.read(reinterpret_cast<char*>(&button.m_images[j].m_height), 2);
        file.read(reinterpret_cast<char*>(&button.m_images[j].m_packing), 4);
        file.read(reinterpret_cast<char*>(&button.m_images[j].m_packedSize), 4);

        std::string fname = resPath + std::to_string(j) + ".bmp";

        std::cout << "Frame index: " << j << ", ";
        WriteBMPFile(file, button.m_images[j], fname);
    }
}

void ProcessCursorResource(std::istream& file, std::string& resPath)
{
    CursorFile cursor;

    file.read(reinterpret_cast<char*>(&cursor.m_ID), 4);
    file.read(reinterpret_cast<char*>(&cursor.m_flags), 4);
    file.read(reinterpret_cast<char*>(&cursor.m_cursorFlags), 2);
    file.read(reinterpret_cast<char*>(&cursor.m_hotSpotX), 2);
    file.read(reinterpret_cast<char*>(&cursor.m_hotSpotY), 2);
    file.read(reinterpret_cast<char*>(&cursor.m_frameLength), 2);
    file.read(reinterpret_cast<char*>(&cursor.m_pictureCount), 4);

    cursor.m_cursorImages.resize(cursor.m_pictureCount);

    for (uint32_t i = 0; i < cursor.m_pictureCount; i++)
    {
        file.read(reinterpret_cast<char*>(&cursor.m_cursorImages[i].m_width), 2);
        file.read(reinterpret_cast<char*>(&cursor.m_cursorImages[i].m_height), 2);
        file.read(reinterpret_cast<char*>(&cursor.m_cursorImages[i].m_packing), 4);
        file.read(reinterpret_cast<char*>(&cursor.m_cursorImages[i].m_packedSize), 4);

        std::string fname = resPath + std::to_string(i) + ".bmp";

        std::cout << "Frame index: " << i << ", ";
        WriteBMPFile(file, cursor.m_cursorImages[i], fname);
    }
}

void ProcessInputFieldResource(std::istream& file, std::string& resPath)
{
    size_t count = 0;
    ImageFile input;

    file.read(reinterpret_cast<char*>(&input.m_ID), 4);
    file.read(reinterpret_cast<char*>(&input.m_flags), 4);
    file.read(reinterpret_cast<char*>(&input.m_imageCount), 4);

    for (int32_t i = 0; i < 6; i++)
        if (input.m_imageCount & (1 << i))
            count++;

    input.m_images.resize(count);

    for (size_t j = 0; j < count; j++)
    {
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_width), 2);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_height), 2);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_packing), 4);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_packedSize), 4);

        std::string fname = resPath + std::to_string(j) + ".bmp";

        std::cout << "Frame index: " << j << ", ";
        WriteBMPFile(file, input.m_images[j], fname);
    }
}

void ProcessPictureResource(std::istream& file, std::string& resPath, bool isPacked)
{
    ImageData data;

    if (isPacked)
    {
        uint32_t id = 0;
        uint32_t flags = 0;

        file.read(reinterpret_cast<char*>(&id), 4);
        file.read(reinterpret_cast<char*>(&flags), 4);
    }

    file.read(reinterpret_cast<char*>(&data.m_width), 2);
    file.read(reinterpret_cast<char*>(&data.m_height), 2);
    file.read(reinterpret_cast<char*>(&data.m_packing), 4);
    file.read(reinterpret_cast<char*>(&data.m_packedSize), 4);

    std::string fname;

    if (isPacked)
    {
        fname = resPath + std::to_string(0) + ".bmp";

        std::cout << "Frame index: " << 0 << ", ";
    }
    else
        fname = resPath + ".bmp";
    
    WriteBMPFile(file, data, fname);
}

void ProcessPictureCollectionResource(std::istream& file, std::string& resPath)
{
    ImageFile collection;

    file.read(reinterpret_cast<char*>(&collection.m_ID), 4);
    file.read(reinterpret_cast<char*>(&collection.m_flags), 4);
    file.read(reinterpret_cast<char*>(&collection.m_imageCount), 4);

    collection.m_images.resize(collection.m_imageCount);

    for (uint32_t i = 0; i < collection.m_imageCount; i++)
    {
        file.read(reinterpret_cast<char*>(&collection.m_images[i].m_width), 2);
        file.read(reinterpret_cast<char*>(&collection.m_images[i].m_height), 2);
        file.read(reinterpret_cast<char*>(&collection.m_images[i].m_packing), 4);
        file.read(reinterpret_cast<char*>(&collection.m_images[i].m_packedSize), 4);

        std::string fname = resPath + std::to_string(i) + ".bmp";

        std::cout << "Frame index: " << i <<", ";
        WriteBMPFile(file, collection.m_images[i], fname);
    }
}

void ProcessRadioButtonResource(std::istream& file, std::string& resPath)
{
    size_t count = 0;
    ImageFile radio;

    file.read(reinterpret_cast<char*>(&radio.m_ID), 4);
    file.read(reinterpret_cast<char*>(&radio.m_flags), 4);
    file.read(reinterpret_cast<char*>(&radio.m_imageCount), 4);

    for (int32_t i = 0; i < 7; i++)
        if (radio.m_imageCount & (1 << i))
            count++;

    radio.m_images.resize(count);

    for (size_t j = 0; j < count; j++)
    {
        file.read(reinterpret_cast<char*>(&radio.m_images[j].m_width), 2);
        file.read(reinterpret_cast<char*>(&radio.m_images[j].m_height), 2);
        file.read(reinterpret_cast<char*>(&radio.m_images[j].m_packing), 4);
        file.read(reinterpret_cast<char*>(&radio.m_images[j].m_packedSize), 4);

        std::string fname = resPath + std::to_string(j) + ".bmp";

        std::cout << "Frame index: " << j << ", ";
        WriteBMPFile(file, radio.m_images[j], fname);
    }
}
void ProcessSliderResource(std::istream& file, std::string& resPath)
{
    size_t count = 0;
    ImageFile input;

    file.read(reinterpret_cast<char*>(&input.m_ID), 4);
    file.read(reinterpret_cast<char*>(&input.m_flags), 4);
    file.read(reinterpret_cast<char*>(&input.m_imageCount), 4);

    for (int32_t i = 0; i < 6; i++)
        if (input.m_imageCount & (1 << i))
            count++;

    input.m_images.resize(count);

    for (size_t j = 0; j < count; j++)
    {
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_width), 2);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_height), 2);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_packing), 4);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_packedSize), 4);

        std::string fname = resPath + std::to_string(j) + ".bmp";

        std::cout << "Frame index: " << j << ", ";
        WriteBMPFile(file, input.m_images[j], fname);
    }
}

void ProcessTextResource(std::ifstream& file, std::string& resPath)
{
    TextFile header;

    file.read(reinterpret_cast<char*>(&header.m_ID), 4);
    file.read(reinterpret_cast<char*>(&header.m_flags), 4);
    file.read(reinterpret_cast<char*>(&header.m_count), 2);

    std::string path = resPath + std::to_string(0) + ".txt";

    std::ofstream out(path, std::ios::out | std::ios::trunc);

    for (uint16_t i = 0; i < header.m_count; i++)
    {
        uint16_t stringSize = 0;

        file.read(reinterpret_cast<char*>(&stringSize), 2);

        std::u16string strBuffer;
        strBuffer.resize(stringSize);

        file.read(reinterpret_cast<char*>(strBuffer.data()), stringSize * sizeof(char16_t));

        std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> conv;

        std::string converted = conv.to_bytes(strBuffer) + "\n";

        out << converted;
    }
}

void ProcessToggleButtonResource(std::ifstream& file, std::string& resPath)
{
    size_t count = 0;
    ImageFile input;

    file.read(reinterpret_cast<char*>(&input.m_ID), 4);
    file.read(reinterpret_cast<char*>(&input.m_flags), 4);
    file.read(reinterpret_cast<char*>(&input.m_imageCount), 4);

    for (int32_t i = 0; i < 5; i++)
        if (input.m_imageCount & (1 << i))
            count++;

    input.m_images.resize(count);

    for (size_t j = 0; j < count; j++)
    {
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_width), 2);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_height), 2);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_packing), 4);
        file.read(reinterpret_cast<char*>(&input.m_images[j].m_packedSize), 4);

        std::string fname = resPath + std::to_string(j) + ".bmp";

        std::cout << "Frame index: " << j << ", ";
        WriteBMPFile(file, input.m_images[j], fname);
    }
}

void ProcessWaveTableResource(std::ifstream& file, std::string& resPath)
{
    TextFile header;

    file.read(reinterpret_cast<char*>(&header.m_ID), 4);
    file.read(reinterpret_cast<char*>(&header.m_flags), 4);
    file.read(reinterpret_cast<char*>(&header.m_count), 2);

    std::string path = resPath + std::to_string(0) + ".txt";

    std::ofstream out(path, std::ios::out | std::ios::trunc);

    for (uint16_t i = 0; i < header.m_count; i++)
    {
        uint16_t stringSize = 0;

        file.read(reinterpret_cast<char*>(&stringSize), 2);

        std::string strBuffer;
        strBuffer.resize(stringSize);

        file.read(reinterpret_cast<char*>(strBuffer.data()), stringSize);

        out << strBuffer + "\n";
    }
}

void WriteBMPFile(std::istream& file, ImageData& data, std::string& path)
{
    uint32_t width = data.m_width;
    uint32_t height = data.m_height;
    uint32_t rowSize = width * 3;
    uint32_t padding = (4 - (rowSize % 4)) % 4;

    // Aleist3r: those two are defined just to prevent `a sub expression may overflow` message in MSVC
    size_t width_s = width;
    size_t height_s = height;

    switch (data.m_packing)
    {
        case 0:
        {
            std::cout << "Compression: none\n";

            data.m_data.resize(data.m_packedSize);
            file.read(reinterpret_cast<char*>(data.m_data.data()), data.m_packedSize);

            break;
        }
        case 1:
        {
            std::cout << "Compression: zlib (deflate)\n";

            ulong_t size = width * height * 2;
            std::vector<char> compressedData(data.m_packedSize, 0);

            file.read(compressedData.data(), data.m_packedSize);
            data.m_data.resize(size);
            uncompress(reinterpret_cast<unsigned char*>(data.m_data.data()), &size, reinterpret_cast<unsigned char*>(compressedData.data()), data.m_packedSize);

            break;
        }
        case 2:
        {
            std::cout << "Compression: BZip2\n";

            uint32_t size = width * height * 2;
            std::vector<char> compressedData(data.m_packedSize, 0);

            file.read(compressedData.data(), data.m_packedSize);
            data.m_data.resize(size);
            BZ2_bzBuffToBuffDecompress(reinterpret_cast<char*>(data.m_data.data()), &size, compressedData.data(), data.m_packedSize, 0, 0);

            break;
        }
    }

    BMPHeader imageHeader;

    imageHeader.m_imageSize = (width + padding) * height;
    imageHeader.m_size = sizeof(BMPHeader) + imageHeader.m_imageSize;
    imageHeader.m_width = width;
    imageHeader.m_height = height;

    std::vector<Color24bit> pixels;
    pixels.resize(width_s * height_s);

    uint32_t px = 0;

    for (size_t k = 0; k < pixels.size(); k++)
    {
        pixels[k] = ConvertColor(data.m_data[px]);

        px++;
    }

    std::ofstream out(path, std::ios::out | std::ios::trunc | std::ios::binary);

    out.write(reinterpret_cast<char*>(&imageHeader), sizeof(BMPHeader));

    std::vector<char> pad;

    if (padding)
        pad.resize(padding, 0);

    for (uint32_t l = 0; l < height; l++)
    {
        char* row = reinterpret_cast<char*>(pixels.data()) + (height - l - 1) * rowSize;

        out.write(reinterpret_cast<char*>(row), rowSize);

        if (padding)
            out.write(pad.data(), padding);
    }
}
