#include "engine/Animator.h"

#include <stdexcept>
#include <utility>

void Animator::add_clip(std::string name, AnimationClip clip)
{
    if (name.empty())
    {
        throw std::invalid_argument{"Animation clip name cannot be empty"};
    }
    clips_.insert_or_assign(std::move(name), std::move(clip));
}

void Animator::play(const std::string& name)
{
    const auto found = clips_.find(name);
    if (found == clips_.end())
    {
        throw std::invalid_argument{"Animation clip not found: " + name};
    }
    if (current_name_ == name && !finished_)
    {
        return;
    }

    current_name_ = name;
    frame_index_ = 0U;
    elapsed_ = 0.0F;
    finished_ = false;
}

bool Animator::update(float delta_seconds)
{
    if (current_name_.empty() || finished_ || delta_seconds <= 0.0F)
    {
        return false;
    }

    const AnimationClip& clip = current_clip();
    elapsed_ += delta_seconds;
    while (elapsed_ >= clip.frame_duration())
    {
        elapsed_ -= clip.frame_duration();
        if (frame_index_ + 1U < clip.frames().size())
        {
            ++frame_index_;
        }
        else if (clip.looping())
        {
            frame_index_ = 0U;
        }
        else
        {
            frame_index_ = clip.frames().size() - 1U;
            elapsed_ = 0.0F;
            finished_ = true;
            return true;
        }
    }
    return false;
}

int Animator::frame() const
{
    if (current_name_.empty())
    {
        throw std::logic_error{"No animation is playing"};
    }
    const AnimationClip& clip = current_clip();
    return clip.frames()[frame_index_];
}

bool Animator::finished() const noexcept
{
    return finished_;
}

const AnimationClip& Animator::current_clip() const
{
    const auto found = clips_.find(current_name_);
    if (found == clips_.end())
    {
        throw std::logic_error{"The current animation clip is missing"};
    }
    return found->second;
}
