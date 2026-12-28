#pragma once

#include "GuiDefs.h"

// Drawable font instance
class Font final: public cxx::noncopyable
{
public:
    const std::string mFontName;

public:
    Font(const std::string& fontName);
    ~Font();

    // Loads or unloads font isntance
    bool LoadFromFile();
    void Unload();

    // Test whether font resource is loaded
    bool IsLoaded() const;

    // Set base character code
    void SetFontBaseCharCode(int charCode);
    inline int GetFontBaseCharCode() const { return mBaseCharCode; }

    // Simple draw text characters on screen
    // @param guiContext: Context
    // @param text: Source string
    // @param position: Screen position in pixels
    // @param maxSize: Max text size in pixels
    void DrawString(GuiDrawContext& guiContext, std::string_view text, const Point& position, int paletteIndex);
    void DrawString(GuiDrawContext& guiContext, std::string_view text, const Point& position, const Point& maxSize, int paletteIndex);

    // note: will use own palette
    void DrawString(GuiDrawContext& guiContext, std::string_view text, const Point& position);
    void DrawString(GuiDrawContext& guiContext, std::string_view text, const Point& position, const Point& maxSize);

    // Draw text that explodes into dots: with grow above 0, pixels move away from each other
    // @param centerPosition: Screen position of text center in pixels
    // @param grow: Extra size of each character in pixels
    void DrawExplodingString(GuiDrawContext& guiContext, std::string_view text, const Point& centerPosition, int grow, int paletteIndex);

    // Get font line height in pixels
    inline int GetLineHeight() const { return mLineHeight; }
    inline int GetMaxCharWidth() const { return mMaxCharWidth; }

    int GetNumCharacters() const;

    // Calculcate string dimensions, will process newlines and tabulations
    // @param text: Source string
    // @param maxSize: Text max size in pixels
    // @param outputSize: Text dimensions in pixels
    void MeasureString(std::string_view text, Point& outputSize) const;
    void MeasureString(std::string_view text, const Point& maxSize, Point& outputSize) const;

    // Break text into lines at spaces
    // @param maxWidth: Max line width in pixels
    std::string WrapText(std::string_view text, int maxWidth) const;

    // Dump font characters to specified folder, for debug purposes only
    void DumpCharacters(const std::string& outputPath);

private:
    bool CreateFontAtlas();
    // @returns below 0 if font has no such character
    int GetCharacterIndex(unsigned char charCode) const;
    int GetSpaceWidth() const;
    void EnsurePaletteTextureInited();

private:

    struct RawCharacter
    {
        unsigned char mCharWidth = 0;
        unsigned char* mCharData = nullptr;
    };

    struct RawFontData
    {
        Palette256 mPalette;
        std::vector<RawCharacter> mRawCharacters;
    };

    std::vector<TextureRegion> mCharacters;
    RawFontData mFontData;
    GpuTexture2D* mFontTexture = nullptr;
    GpuTexture2D* mFontPaletteTexture = nullptr; // optional

    int mBaseCharCode = 0;
    int mLineHeight = 0;
    int mMaxCharWidth = 0;
};