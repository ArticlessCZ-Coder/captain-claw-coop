#ifndef PALLOADER_H_
#define PALLOADER_H_

#include <libwap.h>
#include <tinyxml.h>
#include "../ResourceCache.h"

class PalResourceExtraData : public IResourceExtraData
{
public:
    virtual ~PalResourceExtraData();

    virtual std::string VToString() { return "PalResourceExtraData"; }
    void LoadPal(char* rawBuffer, uint32 size);
    WapPal* GetPalette() { return _palette; }

private:
    WapPal* _palette;
};

class PalResourceLoader : public IResourceLoader
{
public:
    virtual std::string VGetPattern() { return "*.pal"; }
    virtual bool VUseRawFile() { return false; }
    virtual bool VDiscardRawBufferAfterLoad() { return true; }
    virtual uint32 VGetLoadedResourceSize(char* rawBuffer, uint32 rawSize) { return rawSize; }
    virtual bool VLoadResource(char* rawBuffer, uint32 rawSize, std::shared_ptr<ResourceHandle> handle);

    // The returned WapPal* is owned by the cache entry it came from, so a
    // caller that keeps it (the current level palette does, for the entire
    // level) must keep the handle too - otherwise the entry is evictable and
    // the palette can be freed out from under it. Pass pOutHandle to get it.
    static WapPal* LoadAndReturnPal(const char* resourceString,
        std::shared_ptr<ResourceHandle>* pOutHandle = NULL);
    static std::shared_ptr<PalResourceLoader> Create();
};

#endif