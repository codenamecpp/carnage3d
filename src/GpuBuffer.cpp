#include "stdafx.h"
#include "GpuBuffer.h"
#include "GraphicsContext.h"
#include "OpenGLDefs.h"

//////////////////////////////////////////////////////////////////////////

class ScopedBufferBinder
{
public:
    ScopedBufferBinder(GraphicsContext& renderContext, GpuBuffer* gpuBuffer)
        : mPreviousBuffer(renderContext.mCurrentBuffers[gpuBuffer->mContent])
        , mBuffer(gpuBuffer)
        , mRenderContext(renderContext)
    {
        debug_assert(mBuffer);
        if (mBuffer != mPreviousBuffer)
        {
            GLenum bufferTargetGL = EnumToGL(mBuffer->mContent);

            ::glBindBuffer(bufferTargetGL, mBuffer->mResourceHandle);
            glCheckError();
        }
    }
    ~ScopedBufferBinder()
    {
        if (mBuffer != mPreviousBuffer)
        {
            GLenum bufferTargetGL = EnumToGL(mBuffer->mContent);

            ::glBindBuffer(bufferTargetGL, mPreviousBuffer ? mPreviousBuffer->mResourceHandle : 0);
            glCheckError();
        }
    }
private:
    GraphicsContext& mRenderContext;
    GpuBuffer* mPreviousBuffer;
    GpuBuffer* mBuffer;
};

//////////////////////////////////////////////////////////////////////////

GpuBuffer::GpuBuffer(GraphicsContext& graphicsContext, eBufferContent bufferContent)
    : mGraphicsContext(graphicsContext)
    , mResourceHandle()
    , mContent(bufferContent)
    , mUsageHint()
    , mBufferLength()
    , mBufferCapacity()
{
    ::glGenBuffers(1, &mResourceHandle);
    glCheckError();
}

GpuBuffer::~GpuBuffer()
{
    SetUnbound();

    ::glDeleteBuffers(1, &mResourceHandle);
    glCheckError();
}

void GpuBuffer::SetUnbound()
{    
    if (mGraphicsContext.mCurrentBuffers[mContent] == this)
    {
        mGraphicsContext.mCurrentBuffers[mContent] = nullptr;
    }
}

bool GpuBuffer::Setup(eBufferUsage bufferUsage, unsigned int bufferLength, const void* dataBuffer)
{
    unsigned int paddedContentLength = (bufferLength + 15U) & (~15U);

    mBufferLength = bufferLength;
    mBufferCapacity = paddedContentLength;
    mUsageHint = bufferUsage;
    debug_assert(mUsageHint < eBufferUsage_COUNT);

    ScopedBufferBinder scopedBind (mGraphicsContext, this);
    GLenum bufferTargetGL = EnumToGL(mContent);
    GLenum bufferUsageGL = EnumToGL(mUsageHint);
    ::glBufferData(bufferTargetGL, mBufferCapacity, nullptr, bufferUsageGL);
    glCheckError();

    if (dataBuffer)
    {
        void* pMappedData = nullptr;

#ifdef __EMSCRIPTEN__
        pMappedData = ::glMapBufferRange(bufferTargetGL, 0, mBufferCapacity, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT);
#else
        pMappedData = ::glMapBufferRange(bufferTargetGL, 0, mBufferCapacity, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT | GL_MAP_UNSYNCHRONIZED_BIT);
#endif
        glCheckError();
        if (pMappedData == nullptr)
        {
            debug_assert(false);
        }
        else
        {
            ::memcpy(pMappedData, dataBuffer, bufferLength);
        }

        GLboolean unmapResult = ::glUnmapBuffer(bufferTargetGL);
        glCheckError();
        debug_assert(unmapResult == GL_TRUE);
    }
    return true;
}

bool GpuBuffer::SubData(unsigned int dataOffset, unsigned int dataLength, const void* dataSource)
{
    if (!IsBufferInited())
    {
        debug_assert(false);
        return false;
    }

    debug_assert(dataLength && dataSource);
    debug_assert(dataOffset + dataLength < mBufferCapacity);

    ScopedBufferBinder scopedBind (mGraphicsContext, this);
    GLenum bufferTargetGL = EnumToGL(mContent);
    ::glBufferSubData(bufferTargetGL, dataOffset, dataLength, dataSource);
    glCheckError();

    return true;
}

void* GpuBuffer::Lock(BufferAccessBits accessBits)
{
    if (!IsBufferInited())
    {
        debug_assert(false);
        return nullptr;
    }

    ScopedBufferBinder scopedBind (mGraphicsContext, this);
    GLenum bufferTargetGL = EnumToGL(mContent);

    void* pMappedData = nullptr;
#ifdef __EMSCRIPTEN__
    if ((accessBits & BufferAccess_Read) > 0)
    {
        debug_assert(false); // reading is not supported
        return nullptr;
    }
    pMappedData = ::glMapBufferRange(bufferTargetGL, 0, mBufferLength, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT);

#else
    GLbitfield accessBitsGL = ((accessBits & BufferAccess_Read) > 0 ? GL_MAP_READ_BIT : 0) |
        ((accessBits & BufferAccess_Write) > 0 ? GL_MAP_WRITE_BIT : 0) |
        ((accessBits & BufferAccess_Unsynchronized) > 0 ? GL_MAP_UNSYNCHRONIZED_BIT : 0) |
        ((accessBits & BufferAccess_InvalidateRange) > 0 ? GL_MAP_INVALIDATE_RANGE_BIT : 0) |
        ((accessBits & BufferAccess_InvalidateBuffer) > 0 ? GL_MAP_INVALIDATE_BUFFER_BIT : 0);

    debug_assert(accessBitsGL > 0);
    pMappedData = ::glMapBufferRange(bufferTargetGL, 0, mBufferLength, accessBitsGL);

#endif
    glCheckError();
    return pMappedData;
}

bool GpuBuffer::Unlock()
{
    if (!IsBufferInited())
    {
        debug_assert(false);
        return false;
    }

    ScopedBufferBinder scopedBind (mGraphicsContext, this);
    GLenum bufferTargetGL = EnumToGL(mContent);
    GLboolean unmapResult = ::glUnmapBuffer(bufferTargetGL);
    glCheckError();
    return unmapResult == GL_TRUE;
}

bool GpuBuffer::IsBufferInited() const
{
    return mBufferCapacity > 0;
}
