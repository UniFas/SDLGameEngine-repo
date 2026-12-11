#pragma once // Note: only read this file once, even if several files include it

// turns on when arrives and turns off when it leaves
class SdlContext
{
public:
    SdlContext(); // constructor: runs when the object is created
    ~SdlContext(); // destructor: runs when the object is destroyed

    // Forbidding copies guarantees there is only ever one owner
    SdlContext(const SdlContext&) = delete;  //Don't create a copy 
    SdlContext& operator=(const SdlContext&) = delete; //Don't assign one to another 
};