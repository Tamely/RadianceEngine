#pragma once

#include <utility>

namespace gfx
{
    template<typename T>
    class Dirty
    {
    public:
        Dirty() = default;
        explicit Dirty(T value) : mValue(std::move(value)), mIsDirty(true) {}

        Dirty(const Dirty&) = default;
        Dirty(Dirty&&) = default;

        // Replacing a value invalidates the destination even when the source is clean.
        Dirty& operator=(Dirty other)
        {
            edit() = std::move(other.mValue);
            return *this;
        }

        const T& data() const { return mValue; }
        bool isDirty() const { return mIsDirty; }

        // Request a fresh reference for each edit after rendering.
        T& edit()
        {
            mIsDirty = true;
            return mValue;
        }

    private:
        friend class Renderer;

        void markClean() { mIsDirty = false; }

        T mValue{};
        bool mIsDirty = false;
    };
}
