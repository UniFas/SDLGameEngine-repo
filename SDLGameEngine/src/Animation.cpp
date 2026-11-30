#include "engine/Animation.h"

#include <stdexcept>
#include <utility>

AnimationClip::AnimationClip(std::vector<int> frames, float frame_duration, bool looping)
    : frames_{std::move(frames)}, frame_duration_{frame_duration}, looping_{looping}
{
    if (frames_.empty())
    {
        throw std::invalid_argument{"An animation clip needs at least one frame"};
    }
    if (frame_duration_ <= 0.0F)
    {
        throw std::invalid_argument{"Animation frame duration must be positive"};
    }
}

const std::vector<int>& AnimationClip::frames() const noexcept
{
    return frames_;
}

float AnimationClip::frame_duration() const noexcept
{
    return frame_duration_;
}

bool AnimationClip::looping() const noexcept
{
    return looping_;
}
