#pragma once

#include "engine/Animation.h"

#include <cstddef>
#include <string>
#include <unordered_map>

// Animator advances a clip and reports one-shot completion once to its owner.
class Animator
{
public:
    void add_clip(std::string name, AnimationClip clip);
    void play(const std::string& name);
    [[nodiscard]] bool update(float delta_seconds);
    [[nodiscard]] int frame() const;
    [[nodiscard]] bool finished() const noexcept;

private:
    [[nodiscard]] const AnimationClip& current_clip() const;

    std::unordered_map<std::string, AnimationClip> clips_;
    std::string current_name_;
    std::size_t frame_index_{};
    float elapsed_{};
    bool finished_{};
};
