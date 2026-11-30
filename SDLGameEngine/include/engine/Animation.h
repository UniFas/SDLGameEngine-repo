#pragma once

#include <vector>

// AnimationClip describes which sheet frames play and how they repeat.
class AnimationClip
{
public:
    AnimationClip(std::vector<int> frames, float frame_duration, bool looping);

    [[nodiscard]] const std::vector<int>& frames() const noexcept;
    [[nodiscard]] float frame_duration() const noexcept;
    [[nodiscard]] bool looping() const noexcept;

private:
    std::vector<int> frames_;
    float frame_duration_{};
    bool looping_{};
};
