#pragma once

//////////////////////////////////////////////////////////////////////////

#include "FrontendDefs.h"

//////////////////////////////////////////////////////////////////////////

class FrontendPictures final: public cxx::noncopyable
{
public:
    // one time init/deinit
    bool Initialize();
    void Deinit();

    void PreloadPictures(const FrontendConfig& config);

    const FrontendPicture* GetPicture(const std::string& pictureName) const;
    const FrontendPicture* GetLogoFrame(int index) const;

    int GetLogoFrameCount() const;

    bool HasPicture(const std::string& pictureName) const;

private:
    FrontendPicture* LoadPicture(const std::string& id, const std::string& filename, const Point& dims, eFrontendPictureCategory category);

private:
    std::map<std::string, FrontendPicture> mPictures;
    std::vector<FrontendPicture*> mLogoFrames;
};

//////////////////////////////////////////////////////////////////////////

extern FrontendPictures gFrontendPictures;

//////////////////////////////////////////////////////////////////////////