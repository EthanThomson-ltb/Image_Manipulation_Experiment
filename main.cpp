#include <algorithm>
#include <cstdint>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

#pragma pack(push, 1) // no padding
struct BMPFileHeader {
    char signature[2]; // 'B','M'
    uint32_t fileSize; // total file size
    uint16_t reserved1; // 0
    uint16_t reserved2; // 0
    uint32_t dataOffset; // byte offset to pixel data
};


struct BMPInfoHeader {
    uint32_t headerSize; // 40 for BITMAPINFOHEADER
    int32_t width; // image width in pixels
    int32_t height; // image height (negative = top-down)
    uint16_t planes; // 1
    uint16_t bitsPerPixel; // 24 for RGB
    uint32_t compression; // 0 = none
    uint32_t imageSize; // raw pixel data size
    int32_t xPixelsPerMeter;
    int32_t yPixelsPerMeter;
    uint32_t colorsUsed;
    uint32_t colorsImportant;
};
#pragma pack(pop)

struct RGB { uint8_t r, g, b; }; // 3 bytes per pixel, 24-bit BMP
// Read all pixels from a 24-bit BMP into a 1D vector (row-major order)
// BMP rows are padded to 4-byte boundaries: rowPadding = (4 - (width*3)%4) % 4

vector<RGB> readPixels(ifstream& file, int width, int height, uint32_t dataOffset);
// Write all pixels back to a binary file at dataOffset
void writePixels(ofstream& file, const vector<RGB>& pixels, int width, int height, uint32_t dataOffset);

bool readBMPHeaders(const string& filename, BMPFileHeader& fh, BMPInfoHeader& ih);

void greyscale(vector<RGB>& pixels);

void invertColours(vector<RGB>& pixels);

void brighten(vector<RGB>& pixels, int amount);

const string FILENAME = "snail.bmp";

int main() {

    BMPFileHeader fh{};
    BMPInfoHeader ih{};
    readBMPHeaders(FILENAME, fh, ih);
    cout << "Width:" << ih.width << endl;
    cout << "Height:" << ih.height << endl;
    cout << "Bits per Pixel:" << ih.bitsPerPixel << endl;
    cout << "ImageSize:" << ih.imageSize << endl;
    if (ih.imageSize == ih.width * ih.height * (ih.bitsPerPixel / 8)) {
        cout << "Image size verified!" << endl;
    } else if  (ih.imageSize == 0) {
        cout << "Image size equals zero" << endl;
    } else { cerr <<"Unable to verify image size" <<endl; return -1;}
    ifstream fileIN(FILENAME, ios::binary);
    vector<RGB> pixels = readPixels(fileIN, ih.width, ih.height, fh.dataOffset);
    fileIN.close();
    invertColours(pixels);
    ofstream fileOUT(FILENAME, ios::binary | ios::in);
    writePixels(fileOUT, pixels, ih.width, ih.height, fh.dataOffset);
    fileOUT.close();

    return 0;
}

bool readBMPHeaders(const string& filename, BMPFileHeader& fh, BMPInfoHeader& ih) {
    ifstream file(filename, ios::binary);
    if (!file) { cerr << "Cannot open file" << endl; return false; }
    file.read(reinterpret_cast<char*>(&fh), sizeof(BMPFileHeader));
    if (fh.signature[0] != 'B' || fh.signature[1] != 'M') {
        cerr << "Invalid BMP file" << endl; return false;
    }
    file.seekg(sizeof(BMPFileHeader));
    file.read(reinterpret_cast<char*>(&ih), sizeof(BMPInfoHeader));
    file.close();
    return true;
}

vector<RGB> readPixels(ifstream& file, int width, int height, uint32_t dataOffset) {
    vector<RGB> pixels(width * height);
    int rowSize = width * 3;
    int padding = (4 - (rowSize % 4)) % 4;
    file.seekg(dataOffset);
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++)
            file.read(reinterpret_cast<char*>(&pixels[row*width+col]), 3);
        file.seekg(padding, ios::cur); // skip row padding
    }
    return pixels;
}
// Write all pixels back to a binary file at dataOffset
void writePixels(ofstream& file, const vector<RGB>& pixels, int width, int height, uint32_t dataOffset) {
    int padding = (4 - ((width*3) % 4)) % 4;
    char pad[3] = {0,0,0};
    file.seekp(dataOffset);
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++)
            file.write(reinterpret_cast<const char*>(&pixels[row*width+col]), 3);
        file.write(pad, padding);
    }
}

void greyscale(vector<RGB>& pixels) {
    for (auto & pixel : pixels) {
        auto gray = (0.299*pixel.r + 0.587*pixel.g + 0.114*pixel.b);
        pixel.r=pixel.g=pixel.b=gray;
    }
}

void invertColours(vector<RGB>& pixels) {
    for (auto & pixel : pixels) {
        pixel.r = 255 - pixel.r;
        pixel.g = 255 - pixel.g;
        pixel.b = 255 - pixel.b;
    }
}

void brighten(vector<RGB>& pixels, int amount) {
    for (auto & pixel : pixels) {
        pixel.r = min(255, max(0, pixel.r+amount));
        pixel.g = min(255, max(0, pixel.g+amount));
        pixel.b = min(255, max(0, pixel.b+amount));
    }

}