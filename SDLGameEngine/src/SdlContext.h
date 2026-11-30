#pragma once

// Starts SDL once and shuts it down after the window and GL context are gone.
class SdlContext
{
public:
    SdlContext();
    ~SdlContext();
    SdlContext(const SdlContext&) = delete;
    SdlContext& operator=(const SdlContext&) = delete;
};
